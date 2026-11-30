#include "race/racetrailmanager.h"

#include "core/gol.h"
#include "decomp.h"
#include "gdbmodelindexarray.h"
#include "golerror.h"
#include "mesh/golmodel.h"
#include "render/gold3drenderdevice.h"

// GLOBAL: LEGORACERS 0x004b4798
const LegoChar g_streakName[] = "streak";

DECOMP_SIZE_ASSERT(RaceTrailManager, 0x0c)

// FUNCTION: LEGORACERS 0x004937b0
RaceTrailManager::RaceTrailManager()
{
	m_trails = NULL;
	m_trailCount = 0;
}

// FUNCTION: LEGORACERS 0x004937f0
RaceTrailManager::~RaceTrailManager()
{
	Destroy();
}

// FUNCTION: LEGORACERS 0x00493800
void RaceTrailManager::Destroy()
{
	if (m_trails) {
		for (LegoU32 i = 0; i < m_trailCount; i++) {
			m_trails[i].Destroy();
		}

		Trail* trails = m_trails;
		delete[] trails;

		m_trails = NULL;
	}

	m_trailCount = 0;
}

// FUNCTION: LEGORACERS 0x00493850
void RaceTrailManager::Initialize(GolD3DRenderDevice* p_renderer, GolExport* p_golExport, LegoU32 p_trailCount)
{
	if (m_trails) {
		Destroy();
	}

	m_trails = new Trail[p_trailCount];
	if (m_trails == NULL) {
		GOL_FATALERROR(c_golErrorOutOfMemory);
	}

	m_trailCount = p_trailCount;
	GolMaterial* material = p_renderer->FindMaterialByName(g_streakName);

	LegoU32 i;
	for (i = 0; i < m_trailCount; i++) {
		m_trails[i].Initialize(p_renderer, p_golExport);
		m_trails[i].SetMaterial(p_renderer, material);
	}
}

// FUNCTION: LEGORACERS 0x004939b0
RaceTrailManager::Trail* RaceTrailManager::AcquireTrail(Trail::Params* p_params)
{
	LegoU32 count = m_trailCount;
	LegoU32 i;

	for (i = 0; i < count; i++) {
		if (!(m_trails[i].m_flags & Trail::c_active)) {
			break;
		}
	}

	if (i == count) {
		return NULL;
	}

	m_trails[i].Start(p_params);
	return &m_trails[i];
}

// FUNCTION: LEGORACERS 0x00493a10
void RaceTrailManager::ReleaseTrail(Trail* p_trail)
{
	p_trail->Release();
}

// FUNCTION: LEGORACERS 0x00493a20
LegoU32 RaceTrailManager::Update(LegoU32 p_elapsedMs)
{
	LegoU32 i;
	LegoU32 result = m_trailCount;

	for (i = 0; i < result; i++) {
		if (m_trails[i].IsActive()) {
			m_trails[i].Update(p_elapsedMs);
		}

		result = m_trailCount;
	}

	return result;
}

// FUNCTION: LEGORACERS 0x00493a60
LegoU32 RaceTrailManager::DrawOpaque(GolD3DRenderDevice* p_renderer)
{
	LegoU32 i;
	LegoU32 result = m_trailCount;

	for (i = 0; i < result; i++) {
		if (m_trails[i].IsActive()) {
			m_trails[i].FUN_004513d0(p_renderer);
		}

		result = m_trailCount;
	}

	return result;
}

// FUNCTION: LEGORACERS 0x00493aa0
LegoU32 RaceTrailManager::DrawTransparent(GolD3DRenderDevice* p_renderer)
{
	LegoU32 i;
	LegoU32 result = m_trailCount;

	for (i = 0; i < result; i++) {
		if (m_trails[i].IsActive()) {
			m_trails[i].DrawTransparent(p_renderer);
		}

		result = m_trailCount;
	}

	return result;
}
