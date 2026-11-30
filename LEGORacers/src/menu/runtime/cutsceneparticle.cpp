#include "menu/runtime/cutsceneparticle.h"

#include "core/gol.h"
#include "golconstants.h"
#include "mabmaterialanimation.h"

DECOMP_SIZE_ASSERT(CutsceneParticle, 0x18c)

extern LegoU16 g_randomTable[1024];
extern LegoU32 g_randomTableIndex;

// FUNCTION: LEGORACERS 0x004513d0 FOLDED
void CutsceneParticle::Draw(GolD3DRenderDevice*)
{
}

// FUNCTION: LEGORACERS 0x004893f0
CutsceneParticle::CutsceneParticle()
{
	Reset();
}

// FUNCTION: LEGORACERS 0x00489440
CutsceneParticle::~CutsceneParticle()
{
	Destroy();
}

// FUNCTION: LEGORACERS 0x00489490
void CutsceneParticle::Destroy()
{
	Reset();
}

// FUNCTION: LEGORACERS 0x004894a0
void CutsceneParticle::Reset()
{
	m_emitter = 0;
	m_ref = 0;
	m_emitTimerMs = 0;
	m_ageMs = 0;
	m_basis.m_m[0][0] = 1.0f;
	m_basis.m_m[0][1] = 0.0f;
	m_basis.m_m[0][2] = 0.0f;
	m_basis.m_m[1][0] = 0.0f;
	m_basis.m_m[1][1] = 1.0f;
	m_basis.m_m[1][2] = 0.0f;
	m_basis.m_m[2][0] = 0.0f;
	m_basis.m_m[2][1] = 0.0f;
	m_basis.m_m[2][2] = 1.0f;
	m_position.m_x = 0.0f;
	m_position.m_y = 0.0f;
	m_position.m_z = 0.0f;
	m_velocity.m_z = 0.0f;
	m_velocity.m_y = 0.0f;
	m_velocity.m_x = 0.0f;
}

// FUNCTION: LEGORACERS 0x00489520
void CutsceneParticle::Initialize(GolExport* p_golExport, GolD3DRenderDevice* p_renderer)
{
	m_particleSystem.Initialize(p_golExport, p_renderer, 0xc, 0x10);
}

// FUNCTION: LEGORACERS 0x00489540
void CutsceneParticle::SetOrientation(GolVec3* p_param1, GolVec3* p_param2)
{
	GolVec3 forward;
	GolVec3 direction;
	GolVec3 up;
	GolVec3 projection;

	GolMath::NormalizeVector3(*p_param1, &forward);
	GolMath::NormalizeVector3(*p_param1, &direction);
	LegoFloat dot = p_param2->m_y;
	dot = (((((((((((dot * direction.m_y)))))))))));
	dot += ((direction.m_z * p_param2->m_z));
	dot += direction.m_x * p_param2->m_x;

	projection = dot * direction;

	up.m_x = p_param2->m_x - projection.m_x;
	up.m_y = p_param2->m_y - projection.m_y;
	up.m_z = p_param2->m_z - projection.m_z;

	GolMath::NormalizeVector3(up, &up);

	GolVec3 cross;
	cross.m_x = up.m_y;
	cross.m_x *= forward.m_z;
	LegoFloat term = up.m_z;
	term *= forward.m_y;
	cross.m_x -= term;

	cross.m_y = up.m_z;
	cross.m_y *= forward.m_x;
	cross.m_y -= up.m_x * forward.m_z;

	term = up.m_y;
	term *= forward.m_x;
	cross.m_z = forward.m_y;
	cross.m_z *= up.m_x;
	cross.m_z -= term;

	m_basis.m_m[1][0] = cross.m_x;
	m_basis.m_m[0][0] = forward.m_x;
	m_basis.m_m[0][1] = forward.m_y;
	m_basis.m_m[0][2] = forward.m_z;
	m_basis.m_m[1][1] = cross.m_y;
	m_basis.m_m[1][2] = cross.m_z;
	m_basis.m_m[2][0] = up.m_x;
	m_basis.m_m[2][1] = up.m_y;
	m_basis.m_m[2][2] = up.m_z;
}

// FUNCTION: LEGORACERS 0x00489660
void CutsceneParticle::SetPosition(GolVec3* p_vec)
{
	m_position.m_x = p_vec->m_x;
	m_position.m_y = p_vec->m_y;
	m_position.m_z = p_vec->m_z;
}

// FUNCTION: LEGORACERS 0x00489690
void CutsceneParticle::SetVelocity(GolVec3* p_vec)
{
	LegoFloat x = p_vec->m_x;
	x *= 1000.0f;
	m_velocity.m_x = x;

	LegoFloat y = p_vec->m_y;
	y *= 1000.0f;
	m_velocity.m_y = y;

	LegoFloat z = p_vec->m_z;
	z *= 1000.0f;
	m_velocity.m_z = z;
}

// FUNCTION: LEGORACERS 0x004896d0
void CutsceneParticle::ActivateEmitter(CutsceneAnimation::Emitter* p_runtime)
{
	m_emitter = p_runtime;

	GolVec3 origin;
	m_emitter->GetOrigin(&origin);
	if (m_emitter->GetMaterialAnimationItem() != NULL) {
		m_particleSystem.ConfigureMaterialAnimation(
			m_emitter->GetMaterialAnimationItem(),
			m_emitter->GetMaterialAnimation()->GetFrames(),
			m_emitter->GetMaterialAnimation()->GetFrameCount(),
			m_emitter->GetStartSizeUp(),
			m_emitter->GetStartSizeForward(),
			m_emitter->GetSizeGrowthUp(),
			m_emitter->GetSizeGrowthForward(),
			m_emitter->GetRadius(),
			&origin
		);
	}
	else {
		m_particleSystem.ConfigureMaterial(
			m_emitter->GetMaterial(),
			m_emitter->GetStartSizeUp(),
			m_emitter->GetStartSizeForward(),
			m_emitter->GetSizeGrowthUp(),
			m_emitter->GetSizeGrowthForward(),
			m_emitter->GetRadius(),
			&origin
		);
	}

	m_velocity.m_x = 0.0f;
	m_velocity.m_y = 0.0f;
	m_velocity.m_z = 0.0f;
	m_emitTimerMs = m_emitter->GetEmitIntervalMs();
	m_ageMs = 0;
}

// FUNCTION: LEGORACERS 0x004897a0
void CutsceneParticle::Deactivate()
{
	m_emitter = 0;
	m_particleSystem.Deactivate();
	m_ref = 0;
}

// FUNCTION: LEGORACERS 0x004897c0
void CutsceneParticle::Finish()
{
	m_emitter = 0;
	m_particleSystem.RequestDeactivate();
	m_ref = 0;
}

// FUNCTION: LEGORACERS 0x004897e0
void CutsceneParticle::Update(LegoU32 p_elapsedMs)
{
	GolVec3 local18;
	GolVec3 localc;
	m_emitTimerMs += p_elapsedMs;
	m_ageMs += p_elapsedMs;

	CutsceneAnimation::Emitter* emitter = m_emitter;
	if (!emitter) {
		m_particleSystem.Update(p_elapsedMs);
		return;
	}

	// LINE: LEGORACERS 0x00489816
	if (0 <= emitter->GetDurationMs() && m_ageMs >= static_cast<LegoU32>(emitter->GetDurationMs())) {
		Finish();
		return;
	}

	if (m_emitTimerMs >= static_cast<LegoU32>(emitter->GetEmitIntervalMs())) {
		g_randomTableIndex = (g_randomTableIndex + 1) & 0x3ff;

		LegoU16 randomValue = g_randomTable[g_randomTableIndex] & 0xff;
		LegoU16 emitChance = emitter->GetEmitChance();
		if (randomValue >= emitChance) {
			g_randomTableIndex = (g_randomTableIndex + 1) & 0x3ff;

			m_emitter->GetVectorAt(&local18, g_randomTable[g_randomTableIndex] % m_emitter->GetPointCount());

			localc.m_x = GOL_MUL(m_basis.m_m[0][0], local18.m_x) + GOL_MUL(m_basis.m_m[1][0], local18.m_y) +
						 GOL_MUL(m_basis.m_m[2][0], local18.m_z);
			localc.m_y = GOL_MUL(m_basis.m_m[0][1], local18.m_x) + GOL_MUL(m_basis.m_m[1][1], local18.m_y) +
						 GOL_MUL(m_basis.m_m[2][1], local18.m_z);
			localc.m_z = GOL_MUL(m_basis.m_m[0][2], local18.m_x) + GOL_MUL(m_basis.m_m[1][2], local18.m_y) +
						 GOL_MUL(m_basis.m_m[2][2], local18.m_z);

			localc.m_x += m_velocity.m_x;
			localc.m_y += m_velocity.m_y;
			localc.m_z += m_velocity.m_z;

			m_particleSystem.SpawnParticle(&m_position, &localc, m_emitter->GetParticleLifeMs());
		}

		m_emitTimerMs = 0;
	}

	m_particleSystem.Update(p_elapsedMs);
}

// FUNCTION: LEGORACERS 0x00489960
void CutsceneParticle::DrawTransparent(GolD3DRenderDevice* p_renderer)
{
	m_particleSystem.Draw(p_renderer);
}
