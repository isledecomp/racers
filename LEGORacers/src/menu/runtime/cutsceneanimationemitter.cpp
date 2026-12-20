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

DECOMP_SIZE_ASSERT(CutsceneAnimation::Emitter, 0x44)

// GLOBAL: LEGORACERS 0x004b40c0
const LegoFloat g_floatConst256 = 256.0f;

// FUNCTION: LEGORACERS 0x0048a090
CutsceneAnimation::Emitter::Emitter()
{
	Reset();
}

// FUNCTION: LEGORACERS 0x0048a0a0
CutsceneAnimation::Emitter::~Emitter()
{
	Clear();
}

// FUNCTION: LEGORACERS 0x0048a0b0
void CutsceneAnimation::Emitter::Clear()
{
	if (m_points) {
		delete[] m_points;
		m_points = NULL;
	}

	Reset();
}

// FUNCTION: LEGORACERS 0x0048a0e0
void CutsceneAnimation::Emitter::Reset()
{
	m_points = NULL;
	m_pointCount = 0;
	m_materialAnimationItem = 0;
	m_materialAnimation = NULL;
	m_material = NULL;
	m_emitIntervalMs = 0;
	m_emitChance = 0;
	m_startSizeUp = 1.0f;
	m_startSizeForward = 1.0f;
	m_sizeGrowthUp = 0.0f;
	m_sizeGrowthForward = 0.0f;
	m_originX = 0.0f;
	m_originY = 0.0f;
	m_originZ = 0.0f;
	m_radius = 0.0f;
	m_particleLifeMs = 0;
	m_priority = 0;
	m_durationMs = -1;
}

// FUNCTION: LEGORACERS 0x0048a130
void CutsceneAnimation::Emitter::Parse(
	MabMaterialAnimation* p_materialAnimation,
	GolD3DRenderDevice* p_renderer,
	GolFileParser* p_parser,
	CutsceneAnimation* p_animation
)
{
	if (m_points) {
		Clear();
	}

	LegoU32 i;

	m_materialAnimationItem = 0;
	m_material = 0;
	m_materialAnimation = p_materialAnimation;

	p_parser->AssertNextTokenIs(
		static_cast<GolFileParser::ParserTokenType>(CutscenePlayer::CebTxtParser::e_animations)
	);

	LegoChar name[8];
	strncpy(name, p_parser->ReadStringWithMaxLength(8), 8);

	p_animation->AddName(name, this);
	p_parser->ReadLeftCurly();

	GolFileParser::ParserTokenType token;

	while ((token = p_parser->GetNextToken()) != GolFileParser::e_rightCurly) {
		switch (token) {
		case CutsceneAnimation::EmbTxtParser::e_emitInterval:
			m_emitIntervalMs = static_cast<LegoS32>(1000.0f / p_parser->ReadFloat());
			break;
		case CutsceneAnimation::EmbTxtParser::e_emitChance:
			m_emitChance = static_cast<LegoS32>(p_parser->ReadFloat() * g_floatConst256);
			break;
		case CutsceneAnimation::EmbTxtParser::e_priority:
			m_priority = static_cast<LegoU8>(p_parser->ReadInteger());
			break;
		case CutsceneAnimation::EmbTxtParser::e_startSizeUp:
			m_startSizeUp = p_parser->ReadFloat();
			break;
		case CutsceneAnimation::EmbTxtParser::e_startSizeForward:
			m_startSizeForward = p_parser->ReadFloat();
			break;
		case CutsceneAnimation::EmbTxtParser::e_sizeGrowthUp:
			m_sizeGrowthUp = p_parser->ReadFloat();
			break;
		case CutsceneAnimation::EmbTxtParser::e_sizeGrowthForward:
			m_sizeGrowthForward = p_parser->ReadFloat();
			break;
		case CutsceneAnimation::EmbTxtParser::e_radius:
			m_radius = p_parser->ReadFloat();
			break;
		case CutsceneAnimation::EmbTxtParser::e_particleLifeMs:
			m_particleLifeMs = p_parser->ReadInteger();
			break;
		case CutsceneAnimation::EmbTxtParser::e_durationMs:
			m_durationMs = p_parser->ReadInteger();
			break;
		case CutsceneAnimation::EmbTxtParser::e_origin:
			m_originX = p_parser->ReadFloat();
			m_originY = p_parser->ReadFloat();
			m_originZ = p_parser->ReadFloat();
			break;
		case CutsceneAnimation::EmbTxtParser::e_materialAnimationItem:
			i = p_parser->ReadInteger();
			m_materialAnimationItem = &p_materialAnimation->GetTracks()[i];
			break;
		case CutsceneAnimation::EmbTxtParser::e_material: {
			LegoChar materialName[8];
			strncpy(materialName, p_parser->ReadStringWithMaxLength(8), 8);
			m_material = p_renderer->FindMaterialByName(materialName);
			break;
		}
		case CutsceneAnimation::EmbTxtParser::e_points:
			p_parser->ReadLeftBracket();
			m_pointCount = p_parser->ReadInteger();
			p_parser->ReadRightBracket();

			m_points = new GolVec3[m_pointCount];

			if (!m_points) {
				GolFatalError(c_golErrorOutOfMemory, NULL, 0);
			}
			p_parser->ReadLeftCurly();

			for (i = 0; i < m_pointCount; i++) {
				m_points[i].m_x = p_parser->ReadFloat();
				m_points[i].m_y = p_parser->ReadFloat();
				m_points[i].m_z = p_parser->ReadFloat();
			}

			p_parser->ReadRightCurly();
			break;
		default:
			p_parser->HandleUnexpectedToken(GolFileParser::e_syntaxerror);
		}
	}
}

// FUNCTION: LEGORACERS 0x0048a3b0
void CutsceneAnimation::Emitter::GetVectorAt(GolVec3* p_vec, int p_index)
{
	p_vec->m_x = m_points[p_index].m_x;
	p_vec->m_y = m_points[p_index].m_y;
	p_vec->m_z = m_points[p_index].m_z;
}

// FUNCTION: LEGORACERS 0x0048a3e0
void CutsceneAnimation::Emitter::GetOrigin(GolVec3* p_vec) const
{
	p_vec->m_x = m_originX;
	p_vec->m_y = m_originY;
	p_vec->m_z = m_originZ;
}
