#include "audio/soundgroup.h"
#include "audio/soundinstance.h"
#include "audio/soundmanager.h"
#include "audio/spatialsoundinstance.h"
#include "audio/streamingsoundinstance.h"
#include "camera/golcamera.h"
#include "core/gol.h"
#include "font/golfont.h"
#include "font/golfonttable.h"
#include "golanimatedentity.h"
#include "golbinparser.h"
#include "golconstants.h"
#include "golerror.h"
#include "golfileparser.h"
#include "golmodelbase.h"
#include "golname.h"
#include "golscenenode.h"
#include "golstream.h"
#include "goltxtparser.h"
#include "golworldentity.h"
#include "image/golimage.h"
#include "mabmaterialanimation.h"
#include "mabmaterialtrack.h"
#include "material/golimagedefinitionlist.h"
#include "menu/menuanimationlist.h"
#include "menu/runtime/cutscenedefinition.h"
#include "menu/runtime/cutsceneparticle.h"
#include "menu/runtime/cutsceneplayer.h"
#include "render/gold3drenderdevice.h"
#include "render/golrenderdevice.h"
#include "render/rectangle.h"

#include <string.h>

DECOMP_SIZE_ASSERT(CutsceneAnimation::EmbTxtParser, 0x1fc)
DECOMP_SIZE_ASSERT(CutsceneAnimation::Entry, 0x08)
DECOMP_SIZE_ASSERT(CutsceneAnimation, 0x33c)

// FUNCTION: LEGORACERS 0x00489970
CutsceneAnimation::Entry::Entry()
{
	m_particle = 0;
	m_flags = 0;
}

// FUNCTION: LEGORACERS 0x00489980
CutsceneAnimation::Entry::~Entry()
{
	m_particle = 0;
	m_flags = 0;
}

// FUNCTION: LEGORACERS 0x00489990
CutsceneAnimation::CutsceneAnimation()
{
	m_particles = NULL;
	m_emitters = NULL;
	m_emitterCount = 0;
	m_numParticles = 0;
}

// FUNCTION: LEGORACERS 0x00489a00
CutsceneAnimation::~CutsceneAnimation()
{
	Clear();
}

// FUNCTION: LEGORACERS 0x00489a70
void CutsceneAnimation::Clear()
{
	if (m_nameEntries != NULL) {
		GolNameTable::Clear();
	}

	if (m_emitters != NULL) {
		delete[] m_emitters;
		m_emitters = NULL;
	}

	if (m_particles != NULL) {
		delete[] m_particles;
		m_particles = NULL;
	}

	m_emitterCount = 0;
	m_numParticles = 0;
}

// FUNCTION: LEGORACERS 0x00489af0
void CutsceneAnimation::Load(
	LegoU32 p_numParticles,
	GolExport* p_golExport,
	GolD3DRenderDevice* p_renderer,
	MabMaterialAnimation* p_materialAnimation,
	const LegoChar* p_fileName,
	LegoBool32 p_binary
)
{
	LegoU32 i;
	GolFileParser* parser;

	if (m_emitters) {
		Clear();
	}

	m_numParticles = p_numParticles;
	m_particles = new CutsceneParticle[p_numParticles];
	if (!m_particles) {
		GolFatalError(c_golErrorOutOfMemory, NULL, 0);
	}

	if (p_binary) {
		parser = new GolBinParser();
		if (!parser) {
			GolFatalError(c_golErrorOutOfMemory, NULL, 0);
		}
		parser->SetSuffix(".emb");
	}
	else {
		parser = new EmbTxtParser();
		if (!parser) {
			GolFatalError(c_golErrorOutOfMemory, NULL, 0);
		}
	}

	parser->OpenFileForRead(p_fileName);
	parser->AssertNextTokenIs(static_cast<GolFileParser::ParserTokenType>(EmbTxtParser::e_emitters));

	m_emitterCount = parser->ReadBracketedCountAndLeftCurly();

	if (m_emitterCount) {
		m_emitters = new Emitter[m_emitterCount];

		if (!m_emitters) {
			GolFatalError(c_golErrorOutOfMemory, NULL, 0);
		}

		GolNameTable::Allocate(m_emitterCount);

		for (i = 0; i < m_emitterCount; i++) {
			m_emitters[i].Parse(p_materialAnimation, p_renderer, parser, this);
		}

		parser->ReadRightCurly();
	}

	parser->Dispose();
	delete parser;

	for (i = 0; i < m_numParticles; i++) {
		m_particles[i].Initialize(p_golExport, p_renderer);
	}
}

// FUNCTION: LEGORACERS 0x00489d50
LegoBool32 CutsceneAnimation::HasEmitter(const LegoChar* p_param)
{
	return GetName(p_param) != NULL;
}

// FUNCTION: LEGORACERS 0x00489d70
CutsceneParticleRef* CutsceneAnimation::SpawnParticle(
	const LegoChar* p_param1,
	GolVec3* p_param2,
	GolVec3* p_param3,
	GolVec3* p_param4
)
{
	CutsceneParticle* particle = NULL;
	LegoU8 lowestPriority = 0xff;
	Emitter* runtime = static_cast<Emitter*>(GetName(p_param1));

	LegoU32 refIndex = 0;
	while (refIndex < sizeOfArray(m_refs) && (m_refs[refIndex].m_flags & CutsceneParticleRef::c_flagInUse)) {
		refIndex++;
	}

	if (refIndex == sizeOfArray(m_refs)) {
		return NULL;
	}

	LegoU32 particleIndex;

	for (particleIndex = 0; particleIndex < m_numParticles; particleIndex++) {
		CutsceneParticle* currentParticle = &m_particles[particleIndex];
		if (!m_particles[particleIndex].IsActive()) {
			m_particles[particleIndex].ActivateEmitter(runtime);
			if (p_param3 != NULL && p_param4 != NULL) {
				m_particles[particleIndex].SetOrientation(p_param3, p_param4);
			}
			if (p_param2 != NULL) {
				m_particles[particleIndex].SetPosition(p_param2);
			}

			if (runtime->IsPersistent()) {
				CutsceneParticleRef* ref = &m_refs[refIndex];
				ref->m_flags |= CutsceneParticleRef::c_flagInUse;
				ref->m_particle = &m_particles[particleIndex];
				m_particles[particleIndex].SetRef(ref);
				return ref;
			}

			return NULL;
		}

		Emitter* activeRuntime = currentParticle->GetEmitter();
		if (activeRuntime != NULL) {
			if (activeRuntime->GetPriority() <= lowestPriority) {
				lowestPriority = activeRuntime->GetPriority();
				particle = currentParticle;
			}
		}
		else {
			lowestPriority = 0;
			particle = currentParticle;
		}
	}

	if (runtime->GetPriority() <= lowestPriority) {
		return NULL;
	}

	CutsceneParticleRef* oldRef = particle->GetRef();
	if (oldRef != NULL) {
		oldRef->m_particle = NULL;
	}

	particle->Deactivate();

	particle->ActivateEmitter(runtime);
	if (p_param3 != NULL && p_param4 != NULL) {
		particle->SetOrientation(p_param3, p_param4);
	}
	if (p_param2 != NULL) {
		particle->SetPosition(p_param2);
	}

	if (runtime->IsPersistent()) {
		CutsceneParticleRef* ref = &m_refs[refIndex];
		LegoU8& refFlags = ref->m_flags;
		refFlags |= CutsceneParticleRef::c_flagInUse;
		ref->m_particle = particle;
		particle->SetRef(ref);
		return ref;
	}

	return NULL;
}

// FUNCTION: LEGORACERS 0x00489f00
void CutsceneAnimation::ReleaseRef(CutsceneParticleRef* p_param)
{
	if (p_param->m_particle) {
		p_param->m_particle->Deactivate();
	}

	p_param->m_particle = NULL;
	p_param->m_flags &= ~CutsceneParticleRef::c_flagInUse;
}

// FUNCTION: LEGORACERS 0x00489f30
void CutsceneAnimation::FinishRef(CutsceneParticleRef* p_param)
{
	if (p_param->m_particle) {
		p_param->m_particle->Finish();
	}

	p_param->m_particle = NULL;
	p_param->m_flags &= ~CutsceneParticleRef::c_flagInUse;
}

// FUNCTION: LEGORACERS 0x00489f60
LegoU32 CutsceneAnimation::StopAllParticles()
{
	LegoU32 result = m_numParticles;

	for (LegoU32 i = 0; i < result; i++) {
		if (m_particles[i].IsActive()) {
			m_particles[i].Deactivate();
		}

		result = m_numParticles;
	}

	return result;
}

// FUNCTION: LEGORACERS 0x00489fa0
void CutsceneAnimation::Update(LegoU32 p_elapsedMs)
{
	for (LegoU32 i = 0; i < m_numParticles; i++) {
		if (m_particles[i].IsActive()) {
			m_particles[i].Update(p_elapsedMs);
		}
	}
}

// FUNCTION: LEGORACERS 0x00489ff0
void CutsceneAnimation::Draw(GolD3DRenderDevice* p_renderer)
{
	for (LegoU32 i = 0; i < m_numParticles; i++) {
		if (m_particles[i].IsActive()) {
			m_particles[i].Draw(p_renderer);
		}
	}
}

// FUNCTION: LEGORACERS 0x0048a040
void CutsceneAnimation::DrawTransparent(GolD3DRenderDevice* p_renderer)
{
	for (LegoU32 i = 0; i < m_numParticles; i++) {
		if (m_particles[i].IsActive()) {
			m_particles[i].DrawTransparent(p_renderer);
		}
	}
}
