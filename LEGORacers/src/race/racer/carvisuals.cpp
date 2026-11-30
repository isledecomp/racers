#include "audio/soundnode.h"
#include "audio/spatialsoundinstance.h"
#include "camera/golcamera.h"
#include "carshadowrenderstate.h"
#include "cmbmodelpart.h"
#include "golbinparser.h"
#include "golerror.h"
#include "golmaterial.h"
#include "golmateriallibrary.h"
#include "material/goltexturelist.h"
#include "menu/runtime/cutsceneparticle.h"
#include "menu/runtime/cutsceneplayer.h"
#include "race/racecameracontroller.h"
#include "race/raceconstants.h"
#include "race/raceeventtable.h"
#include "race/raceforcefeedback.h"
#include "race/racehud.h"
#include "race/racesession.h"
#include "race/timeracemanager.h"
#include "render/gold3drenderdevice.h"
#include "silhouettemasks.h"
#include "surface/gold3dtexture.h"

#include <float.h>
#include <math.h>
#include <string.h>

// This object's copies of the silhouettemasks.h flags.
// GLOBAL: LEGORACERS 0x004bef68
// g_silhouetteClearMask

// GLOBAL: LEGORACERS 0x004bef6c
// g_silhouetteFlattenMask

extern LegoFloat g_cosineTable[1024];
// GLOBAL: LEGORACERS 0x004b0ae8
extern const LegoFloat g_landingSoundMinDistance = 30.0f;

// GLOBAL: LEGORACERS 0x004b0aec
extern const LegoFloat g_landingSoundMaxDistance = 300.0f;

// GLOBAL: LEGORACERS 0x004b0af0
extern const LegoFloat g_unk0x004b0af0 = 15.0f;

// GLOBAL: LEGORACERS 0x004b0af4
extern const LegoFloat g_shadowProbeHeight = 6.0f;

// GLOBAL: LEGORACERS 0x004b0af8
const LegoChar g_skidName[] = "skid";

// GLOBAL: LEGORACERS 0x004b0b00
const LegoChar g_trbskidName[] = "trbskid";

// GLOBAL: LEGORACERS 0x004b0b08
extern const LegoFloat g_wheelParticleVelocityScale = 0.60000002f;

// GLOBAL: LEGORACERS 0x004b0b0c
extern const LegoFloat g_curseChaseMinSpeed = 0.1f;

// GLOBAL: LEGORACERS 0x004b0b10
extern const LegoFloat g_curseOrbitRadius = 6.0f;

// GLOBAL: LEGORACERS 0x004b0b14
extern const LegoFloat g_curseHoverHeight = 9.0f;

// GLOBAL: LEGORACERS 0x004b0b18
extern const LegoFloat g_unk0x004b0b18 = 0.0099999998f;

// GLOBAL: LEGORACERS 0x004b0b1c
extern const LegoFloat g_curseShrinkRate = 0.065999999f;

// GLOBAL: LEGORACERS 0x004b0b20
extern const LegoFloat g_curseMinScale = 0.66600001f;

// GLOBAL: LEGORACERS 0x004b0b24
extern const LegoFloat g_lookTargetRangeSquared = 40000.0f;

// GLOBAL: LEGORACERS 0x004b0b28
extern const LegoFloat g_pitchLeanRate = 30.0f;

// GLOBAL: LEGORACERS 0x004b0b2c
extern const LegoFloat g_rollLeanRate = 100.0f;

// GLOBAL: LEGORACERS 0x004b0b30
extern const LegoFloat g_pitchLeanDamping = 0.0099999998f;

// GLOBAL: LEGORACERS 0x004b0b34
extern const LegoFloat g_rollLeanDamping = 0.029999999f;

// GLOBAL: LEGORACERS 0x004b0b38
extern const LegoFloat g_shadowFadeNearSquared = 2500.0f;

// GLOBAL: LEGORACERS 0x004b0b3c
extern const LegoFloat g_shadowFadeFarSquared = 10000.0f;

// GLOBAL: LEGORACERS 0x004b0b40
extern const LegoFloat g_lookAtDotBehind = -0.60000002f;

// GLOBAL: LEGORACERS 0x004b0b44
extern const LegoFloat g_lookAtDotBeside = -0.2f;

extern LegoU16 g_randomTable[1024];
extern LegoU32 g_randomTableIndex;

// Original object: these statics open the carvisuals object (initializers at LEGORACERS 0x43d540-0x43d590).

// GLOBAL: LEGORACERS 0x004c67f8
CarShadowRenderState g_carShadowRenderState;

// GLOBAL: LEGORACERS 0x004bef70
LegoU32 g_raceLapCount = 3;

// Angular rate in radians per millisecond for a frequency in cycles per second.
inline LegoFloat RadiansPerMillisecond(LegoFloat p_frequency)
{
	return p_frequency * 6.2831855f / 1000.0f;
}

// GLOBAL: LEGORACERS 0x004c6b34
LegoFloat g_cursePhaseRate = RadiansPerMillisecond(1.0f);

// FUNCTION: LEGORACERS 0x0043d5a0
CarVisuals::CarVisuals()
{
	Reset();
}

// FUNCTION: LEGORACERS 0x0043d620
CarVisuals::~CarVisuals()
{
	Reset();
}

// FUNCTION: LEGORACERS 0x0043d6a0
void CarVisuals::Reset()
{
	m_bodyModelEntity = NULL;
	m_secondaryEntity = NULL;
	m_carEntity = NULL;
	m_driverEntity = NULL;
	m_racer = NULL;
	m_shadowDirection.m_x = 0.0f;
	m_shadowDirection.m_y = 0.0f;
	m_shadowDirection.m_z = -1.0f;
	m_trackCollidable = NULL;
	m_racerPhysics = NULL;
	m_flags = 0;
	m_driverMountOffset.m_x = 0.0f;
	m_driverMountOffset.m_y = 0.0f;
	m_driverMountOffset.m_z = 0.0f;

	for (LegoU32 i = 0; i < sizeOfArray(m_skidMarks); i++) {
		m_wheelSkidFlags[i] = 0;
		m_wheelAirTimers[i] = 0;
		m_skidFadeTimers[i] = 0;
		m_wheelOffsets[i].m_x = 0.0f;
		m_wheelOffsets[i].m_y = 0.0f;
		m_wheelOffsets[i].m_z = 0.0f;
		m_skidMarks[i] = NULL;
		m_wheelParticles[i] = NULL;
		m_wheelParticleFromRace[i] = 0;
		m_wheelParticleNames[i][0] = 0;
	}

	m_dustParticle = NULL;
	m_carSmokeParticle = NULL;
	m_tireSmokeParticle = NULL;
	m_particleAnimation = NULL;
	m_sharedParticleAnimation = NULL;
	m_skidMarkManager = NULL;
	m_cursePhaseMs = 0;
	m_curseBlendMs = 0;
	m_nearbyRacer = NULL;
	m_unk0x390 = 0;
	m_unk0x394 = 0;
	m_pitchLean = 0;
	m_rollLean = 0;
	m_lastSpeed = 0;
	m_reactionFlags = 0;
	m_lookCooldownMs = 0;
	m_hasColorTransform = 0;
	m_isFlashing = 0;
	m_flashTimerMs = 0;
	m_lastGroundedWheelCount = 4;
}

// FUNCTION: LEGORACERS 0x0043d7a0
void CarVisuals::Initialize(InitParams* p_params, RacerContext* p_context)
{
	if (m_flags & c_alphaOverrideFlag) {
		Destroy();
	}

	m_bodyModelEntity = p_params->m_bodyModel;
	m_secondaryEntity = p_params->m_secondaryModel;
	m_carEntity = p_params->m_carEntity;
	m_driverEntity = p_params->m_driverEntity;
	m_driverMountOffset = p_params->m_driverMountOffset;
	m_trackCollidable = p_context->m_trackCollidable;
	Racer* racer = p_params->m_racer;
	m_racer = racer;
	m_racerPhysics = &racer->m_physics;
	m_particleAnimation = p_context->m_particleAnimation;
	m_sharedParticleAnimation = p_context->m_sharedParticleAnimation;
	m_skidMarkManager = p_context->m_decalManager;
	m_flags = c_alphaOverrideFlag | c_flagVisible;
	if (p_context->m_shadowsEnabled) {
		m_flags = c_alphaOverrideFlag | c_flagVisible | c_flagShadowEnabled;
	}

	m_shadowWidth = p_params->m_shadowWidth;
	m_shadowLength = p_params->m_shadowLength;
	m_frontSkidWidth = p_params->m_frontSkidWidth;
	m_rearSkidWidth = p_params->m_rearSkidWidth;
	::strncpy(m_shadowTextureName, p_params->m_materialName, sizeof(m_shadowTextureName));

	m_shadowMaterialTable.Initialize(p_context->m_renderer, 1);
	m_shadowMaterialTable.AssignEntryByName(0, m_shadowTextureName);
	m_skidMaterialTable.Initialize(p_context->m_renderer, 1);
	m_skidMaterialTable.AssignEntryByName(0, g_skidName);

	g_randomTableIndex = (g_randomTableIndex + 1) & c_randomTableMask;
	m_lookCooldownMs = g_randomTable[g_randomTableIndex] % 2000;

	for (LegoU32 i = 0; i < sizeOfArray(m_wheelOffsets); i++) {
		m_wheelOffsets[i] = p_params->m_wheelOffsets[i];
	}

	m_carEntity->PlayPart(0);
	m_carEntity->SetFlags(m_carEntity->GetFlags() | GolAnimatedEntity::c_flagPartAnimation);

	if (m_secondaryEntity) {
		m_secondaryEntity->PlayPart(0);
		m_secondaryEntity->SetFlags(m_secondaryEntity->GetFlags() | GolAnimatedEntity::c_flagPartAnimation);
	}

	m_driverEntity->PlayPart(9);
	m_driverEntity->SetFlags(m_driverEntity->GetFlags() | GolAnimatedEntity::c_flagPartAnimation);

	if (p_context->m_cheatFlags & 0x200) {
		m_flags |= c_flagVisible0;
	}
	if (p_context->m_cheatFlags & 0x400) {
		m_flags |= c_flagVisible1;
	}
	if (p_context->m_cheatFlags & 0x800) {
		m_flags |= c_flagVisible2;
	}

	RebuildEntityGroup();
}

// FUNCTION: LEGORACERS 0x0043d990
void CarVisuals::InitializeVisuals(GolD3DRenderDevice* p_renderer, GolExport* p_golExport)
{
	for (LegoU32 i = 0; i < sizeOfArray(m_modelDistances); i++) {
		m_modelDistances[i] = m_bodyModelEntity->GetModelDistance(i);
	}

	SnapVisuals();
	RenderShadowSilhouette(p_renderer);
	m_shadowDecal.Initialize(p_golExport, p_renderer, 0x10);
	m_shadowDecal.GetEntity().EnableFlagBit1();
}

// FUNCTION: LEGORACERS 0x0043d9f0
void CarVisuals::RefreshCarMaterial()
{
	m_shadowMaterialTable.AssignEntryByName(0, m_shadowTextureName);
}

// FUNCTION: LEGORACERS 0x0043da10
void CarVisuals::UseTurboSkidMaterial()
{
	m_skidMaterialTable.AssignEntryByName(0, g_trbskidName);
}

// FUNCTION: LEGORACERS 0x0043da30
void CarVisuals::UseNormalSkidMaterial()
{
	m_skidMaterialTable.AssignEntryByName(0, g_skidName);
}

// FUNCTION: LEGORACERS 0x0043da50
void CarVisuals::Destroy()
{
	m_curseEntity.ResetModelState();
	m_shadowDecal.Destroy();
	m_skidMaterialTable.Clear();
	m_shadowMaterialTable.Clear();

	if (m_tireSmokeParticle) {
		m_particleAnimation->ReleaseRef(m_tireSmokeParticle);
		m_tireSmokeParticle = NULL;
	}

	if (m_carSmokeParticle) {
		m_particleAnimation->ReleaseRef(m_carSmokeParticle);
		m_carSmokeParticle = NULL;
	}

	if (m_dustParticle) {
		m_particleAnimation->ReleaseRef(m_dustParticle);
		m_dustParticle = NULL;
	}

	for (LegoU32 i = 0; i < sizeOfArray(m_wheelParticles); i++) {
		CutsceneParticleRef* particleRef = m_wheelParticles[i];
		if (particleRef) {
			if (m_wheelParticleFromRace[i]) {
				m_particleAnimation->ReleaseRef(particleRef);
			}
			else {
				m_sharedParticleAnimation->ReleaseRef(particleRef);
			}

			m_wheelParticles[i] = NULL;
			m_wheelParticleNames[i][0] = 0;
		}
	}

	m_particleAnimation = NULL;
	m_shadowDecal.Destroy();
	m_skidMaterialTable.Clear();
	m_shadowMaterialTable.Clear();
	Reset();
}

// FUNCTION: LEGORACERS 0x0043db60
void CarVisuals::ShowModels()
{
	m_flags |= c_flagVisible;

	for (LegoU32 i = 0; i < sizeOfArray(m_modelDistances); i++) {
		m_bodyModelEntity->SetModelDistance(i, m_modelDistances[i]);
		m_carEntity->SetModelDistance(i, m_modelDistances[i]);
		m_driverEntity->SetModelDistance(i, m_modelDistances[i]);

		if (m_secondaryEntity) {
			m_secondaryEntity->SetModelDistance(i, m_modelDistances[i]);
		}
	}
}

// FUNCTION: LEGORACERS 0x0043dbb0
void CarVisuals::HideModels()
{
	m_flags &= ~c_flagVisible;

	for (LegoU32 i = 0; i < sizeOfArray(m_modelDistances); i++) {
		m_bodyModelEntity->SetModelDistance(i, g_hiddenModelDistance);
		m_carEntity->SetModelDistance(i, g_hiddenModelDistance);
		m_driverEntity->SetModelDistance(i, g_hiddenModelDistance);

		if (m_secondaryEntity) {
			m_secondaryEntity->SetModelDistance(i, g_hiddenModelDistance);
		}
	}
}

// FUNCTION: LEGORACERS 0x0043dc00
void CarVisuals::StartSkidEffects()
{
	if (!(m_racer->m_flags & Racer::c_flagHalted)) {
		for (LegoU32 i = 0; i < sizeOfArray(m_wheelSkidFlags); i++) {
			if ((m_racerPhysics->m_flags & RacerPhysics::c_flagSpinning) || i >= 2) {
				m_wheelSkidFlags[i] = TRUE;
			}
			else {
				m_wheelSkidFlags[i] &= ~(c_wheelSkidActive | c_wheelSkidGrounded);
			}
		}

		if (!m_tireSmokeParticle) {
			m_tireSmokeParticle = m_particleAnimation->SpawnParticle(g_tiresmkName, NULL, NULL, NULL);

			if (m_tireSmokeParticle) {
				GolVec3 position = m_racerPhysics->m_wheelProbes[3].m_wheelPosition;
				CutsceneParticle* particle = m_tireSmokeParticle->m_particle;
				GolAnimatedEntity* entity = m_carEntity;
				if (particle) {
					entity->CopyOrientation(particle->GetBasis());
				}

				CutsceneParticleRef* ref = m_tireSmokeParticle;
				if (ref->m_particle) {
					ref->m_particle->SetPosition(&position);
				}
			}
		}

		m_flags |= c_flagSkidding;
	}
}

// FUNCTION: LEGORACERS 0x0043dcd0
void CarVisuals::StopSkidEffects()
{
	for (LegoU32 i = 0; i < sizeOfArray(m_skidMarks); i++) {
		if (m_skidMarks[i]) {
			m_skidMarkManager->ReleaseTrail(m_skidMarks[i], 1000);
			m_skidMarks[i] = NULL;
		}

		LegoU8 flags = m_wheelSkidFlags[i];
		if (flags & c_wheelSkidGrounded) {
			flags &= ~c_wheelSkidGrounded;
			flags |= c_wheelSkidFading;
			m_wheelSkidFlags[i] = flags;
		}
		else {
			m_wheelSkidFlags[i] = 0;
		}
	}

	if (m_tireSmokeParticle) {
		m_particleAnimation->FinishRef(m_tireSmokeParticle);
		m_tireSmokeParticle = NULL;
	}

	m_flags &= ~c_flagSkidding;
}

// FUNCTION: LEGORACERS 0x0043dd50
void CarVisuals::SetWheelParticle(LegoU32 p_wheelIndex, const LegoChar* p_name)
{
	if (m_wheelParticles[p_wheelIndex]) {
		if (::strncmp(m_wheelParticleNames[p_wheelIndex], p_name, sizeof(GolName)) == 0) {
			return;
		}

		m_particleAnimation->ReleaseRef(m_wheelParticles[p_wheelIndex]);
		m_wheelParticles[p_wheelIndex] = NULL;
	}

	::memcpy(m_wheelParticleNames[p_wheelIndex], p_name, sizeof(GolName));
	if (m_particleAnimation->HasEmitter(p_name)) {
		m_wheelParticles[p_wheelIndex] = m_particleAnimation->SpawnParticle(p_name, NULL, NULL, NULL);
		m_wheelParticleFromRace[p_wheelIndex] = TRUE;
	}
	else if (m_sharedParticleAnimation->HasEmitter(p_name)) {
		m_wheelParticles[p_wheelIndex] = m_sharedParticleAnimation->SpawnParticle(p_name, NULL, NULL, NULL);
		m_wheelParticleFromRace[p_wheelIndex] = FALSE;
	}

	CutsceneParticleRef* ref = m_wheelParticles[p_wheelIndex];
	if (!ref) {
		return;
	}

	GolVec3 position = m_racerPhysics->m_wheelProbes[p_wheelIndex].m_wheelPosition;
	CutsceneParticle* particle = ref->m_particle;
	GolWorldEntity* entity = m_carEntity;

	if (particle) {
		entity->CopyOrientation(particle->GetBasis());
	}

	ref = m_wheelParticles[p_wheelIndex];
	if (ref->m_particle) {
		ref->m_particle->SetPosition(&position);
	}
}

// FUNCTION: LEGORACERS 0x0043de90
void CarVisuals::ClearWheelParticle(LegoU32 p_wheelIndex)
{
	if (m_wheelParticles[p_wheelIndex]) {
		m_wheelParticleNames[p_wheelIndex][0] = 0;
		if (m_wheelParticleFromRace[p_wheelIndex]) {
			m_particleAnimation->ReleaseRef(m_wheelParticles[p_wheelIndex]);
		}
		else {
			m_sharedParticleAnimation->ReleaseRef(m_wheelParticles[p_wheelIndex]);
		}
		m_wheelParticles[p_wheelIndex] = NULL;
	}
}

// FUNCTION: LEGORACERS 0x0043def0
void CarVisuals::StartDust()
{
	CutsceneParticleRef* ref = m_dustParticle;
	if (ref) {
		return;
	}
	if (m_wheelParticles[3]) {
		return;
	}
	if (m_wheelParticles[2]) {
		return;
	}

	ref = m_particleAnimation->SpawnParticle(g_dustName, NULL, NULL, NULL);
	m_dustParticle = ref;
	if (!ref) {
		return;
	}

	GolVec3 position = m_racerPhysics->m_wheelProbes[3].m_wheelPosition;
	CutsceneParticle* particle = ref->m_particle;
	GolWorldEntity* entity = m_carEntity;

	if (particle) {
		entity->CopyOrientation(particle->GetBasis());
	}

	ref = m_dustParticle;
	if (ref->m_particle) {
		ref->m_particle->SetPosition(&position);
	}
}

// FUNCTION: LEGORACERS 0x0043df90
void CarVisuals::StartCarSmoke()
{
	CutsceneParticleRef* ref = m_carSmokeParticle;
	if (ref) {
		return;
	}

	ref = m_particleAnimation->SpawnParticle(g_carsmkeName, NULL, NULL, NULL);
	m_carSmokeParticle = ref;
	if (!ref) {
		return;
	}

	GolVec3 position = m_racerPhysics->m_wheelProbes[3].m_wheelPosition;
	GolVec3 other = m_racerPhysics->m_wheelProbes[2].m_wheelPosition;
	GolWorldEntity* entity = m_carEntity;

	position.m_x = (position.m_x + other.m_x) * 0.5f;
	position.m_y = (position.m_y + other.m_y) * 0.5f;
	position.m_z = (position.m_z + other.m_z) * 0.5f + 2.0f;

	CutsceneParticle* particle = ref->m_particle;
	if (particle) {
		entity->CopyOrientation(particle->GetBasis());
	}

	CutsceneParticleRef* smokeRef = m_carSmokeParticle;
	if (smokeRef->m_particle) {
		smokeRef->m_particle->SetPosition(&position);
	}
}

inline void CopyParticleOrientation(GolWorldEntity* p_entity, CutsceneParticleRef* p_ref)
{
	if (p_ref->m_particle) {
		p_entity->CopyOrientation(p_ref->m_particle->GetBasis());
	}
}

// FUNCTION: LEGORACERS 0x0043e070
void CarVisuals::Update(LegoU32 p_elapsedMs)
{
	UpdateBodyLean(p_elapsedMs);
	UpdateDriver(p_elapsedMs);
	m_entityGroup.UpdateBounds();

	if (m_isFlashing) {
		if (p_elapsedMs >= m_flashTimerMs) {
			EndFlash();
		}
		else {
			m_flashTimerMs -= p_elapsedMs;
		}
	}

	if (!(m_racer->m_flags & Racer::c_flagGhost)) {
		if ((m_racerPhysics->m_flags & RacerPhysics::c_flagSpinning) && !(m_flags & c_flagSliding)) {
			StartSlideSkid();
		}
		else if (!(m_racerPhysics->m_flags & RacerPhysics::c_flagSpinning) && (m_flags & c_flagSliding)) {
			StopSlideSkid();
		}

		for (LegoU32 i = 0; i < sizeOfArray(m_wheelSkidFlags); i++) {
			if (m_wheelSkidFlags[i] & c_wheelSkidFading) {
				m_skidFadeTimers[i] += p_elapsedMs;
				if (m_skidFadeTimers[i] > 1000) {
					m_wheelSkidFlags[i] &= ~c_wheelSkidFading;
					m_skidFadeTimers[i] = 0;
				}
			}
		}

		if ((m_racer->m_flags & Racer::c_flagHalted) && (m_flags & c_flagSkidding)) {
			StopSkidEffects();
		}

		UpdateSkidMarks(p_elapsedMs);

		if (m_racer->m_flags & Racer::c_flagCursed) {
			UpdateCurseEntity(p_elapsedMs);
		}
		else {
			m_curseBlendMs = 1000;
		}

		SoundVector position;
		GolVec3 velocity = m_racerPhysics->m_velocity;
		velocity.m_x *= g_wheelParticleVelocityScale;
		LegoFloat y = velocity.m_y;
		y *= g_wheelParticleVelocityScale;
		velocity.m_y = y;
		LegoFloat z = velocity.m_z;
		z *= g_wheelParticleVelocityScale;
		velocity.m_z = z;

		for (LegoS32 particleIndex = 0; particleIndex < 4; particleIndex++) {
			if (m_wheelParticles[particleIndex]) {
				static_cast<GolVec3&>(position) = m_racerPhysics->m_wheelProbes[particleIndex].m_wheelPosition;
				CopyParticleOrientation(m_carEntity, m_wheelParticles[particleIndex]);

				m_wheelParticles[particleIndex]->SetPosition(&position);

				m_wheelParticles[particleIndex]->SetVelocity(&velocity);
			}
		}

		if (m_racer->m_physics.m_airborneMs > 400) {
			m_flags |= c_flagAirborne;
		}

		if (m_flags & c_flagAirborne) {
			LegoU32 state = m_racer->m_physics.m_contactCount;
			LegoU32 previousGroundedWheelCount = m_lastGroundedWheelCount;
			if (previousGroundedWheelCount < state) {
				LegoU32 wheelContactDelta = state - previousGroundedWheelCount;
				if (wheelContactDelta == 0) {
				}
				m_flags &= ~c_flagAirborne;
				m_carEntity->GetPosition(&position);

				switch (wheelContactDelta) {
				case 1:
					m_racer->m_soundSource->PlaySpatialSoundById(
						0x3f,
						&position,
						g_landingSoundMinDistance,
						g_landingSoundMaxDistance,
						1.0f,
						1.0f
					);
					break;
				case 2:
				case 3:
					m_racer->m_soundSource->PlaySpatialSoundById(
						0x40,
						&position,
						g_landingSoundMinDistance,
						g_landingSoundMaxDistance,
						1.0f,
						1.0f
					);
					break;
				case 4:
					m_racer->m_soundSource->PlaySpatialSoundById(
						4,
						&position,
						g_landingSoundMinDistance,
						g_landingSoundMaxDistance,
						1.0f,
						1.0f
					);
					break;
				}

				m_particleAnimation->SpawnParticle(g_carlandName, &position, NULL, NULL);
			}
		}
		m_lastGroundedWheelCount = m_racer->m_physics.m_contactCount;

		if (m_dustParticle) {
			LegoBool32 finished = !m_dustParticle->m_particle || m_dustParticle->m_particle->GetSpawnedCount() >= 10;
			if (finished) {
				m_particleAnimation->FinishRef(m_dustParticle);
				m_dustParticle = NULL;
			}
			else {
				g_randomTableIndex = (g_randomTableIndex + 1) & c_randomTableMask;
				if (g_randomTable[g_randomTableIndex] & 2) {
					static_cast<GolVec3&>(position) = m_racerPhysics->m_wheelProbes[3].m_wheelPosition;
				}
				else {
					static_cast<GolVec3&>(position) = m_racerPhysics->m_wheelProbes[2].m_wheelPosition;
				}

				CopyParticleOrientation(m_carEntity, m_dustParticle);

				m_dustParticle->SetPosition(&position);

				m_dustParticle->SetVelocity(&velocity);
			}
		}

		if (m_carSmokeParticle) {
			LegoBool32 finished =
				!m_carSmokeParticle->m_particle || m_carSmokeParticle->m_particle->GetSpawnedCount() >= 4;
			if (finished) {
				m_particleAnimation->FinishRef(m_carSmokeParticle);
				m_carSmokeParticle = NULL;
			}
			else {
				static_cast<GolVec3&>(position) = m_racerPhysics->m_wheelProbes[3].m_wheelPosition;
				GolVec3 other = m_racerPhysics->m_wheelProbes[2].m_wheelPosition;
				position.m_x = (position.m_x + other.m_x) * 0.5f;
				position.m_y = (position.m_y + other.m_y) * 0.5f;
				position.m_z = (position.m_z + other.m_z) * 0.5f + 2.0f;

				CopyParticleOrientation(m_carEntity, m_carSmokeParticle);

				m_carSmokeParticle->SetPosition(&position);

				m_carSmokeParticle->SetVelocity(&velocity);
			}
		}

		if (m_tireSmokeParticle) {
			position.Clear();

			g_randomTableIndex = (g_randomTableIndex + 1) & c_randomTableMask;
			LegoBool32 found = FALSE;
			LegoU32 randomByte = static_cast<LegoU8>(g_randomTable[g_randomTableIndex]);

			for (LegoS32 tireIndex = 0; tireIndex < 4; tireIndex++) {
				LegoBool32 chooseSecond = (randomByte >> 1) & 1;
				if (m_wheelSkidFlags[tireIndex] & c_wheelSkidActive) {
					if ((chooseSecond && !found) || (!chooseSecond && found)) {
						static_cast<GolVec3&>(position) = m_racerPhysics->m_wheelProbes[tireIndex].m_wheelPosition;
					}
					found = TRUE;
				}
			}

			CopyParticleOrientation(m_carEntity, m_tireSmokeParticle);

			m_tireSmokeParticle->SetPosition(&position);

			m_tireSmokeParticle->SetVelocity(&velocity);
		}
		m_flags &= ~c_flagShadowVisible;
	}
}

// FUNCTION: LEGORACERS 0x0043e620
void CarVisuals::SnapVisuals()
{
	m_carEntity->CopyOrientationAndPositionTo(m_bodyModelEntity);

	GolVec3 position;
	m_bodyModelEntity->LocalToWorld(m_driverMountOffset, &position);
	m_driverEntity->SetPosition(position);
	m_driverEntity->CopyOrientationFrom(*m_bodyModelEntity);

	if (m_secondaryEntity != NULL) {
		m_carEntity->CopyOrientationAndPositionTo(m_secondaryEntity);
	}
}

// FUNCTION: LEGORACERS 0x0043e740
void CarVisuals::UpdateBodyLean(LegoS32 p_elapsedMs)
{
	GolVec3 position;
	m_carEntity->GetPosition(&position);

	const GolMatrix3& oldOrientation = m_carEntity->GetOrientation();
	GolVec3 oldRow0;
	GolVec3 oldRow1;
	GolVec3 oldRow2;
	oldRow0.m_x = oldOrientation.m_m[0][0];
	oldRow0.m_y = oldOrientation.m_m[0][1];
	oldRow0.m_z = oldOrientation.m_m[0][2];
	oldRow1.m_x = oldOrientation.m_m[1][0];
	oldRow1.m_y = oldOrientation.m_m[1][1];
	oldRow1.m_z = oldOrientation.m_m[1][2];
	oldRow2.m_x = oldOrientation.m_m[2][0];
	oldRow2.m_y = oldOrientation.m_m[2][1];
	oldRow2.m_z = oldOrientation.m_m[2][2];
	m_carEntity->Update(p_elapsedMs);

	GolVec3 targetRow0;
	GolVec3 targetRow1;
	targetRow0.m_x = m_bodyModelEntity->GetOrientation().m_rows[0].m_x;
	targetRow0.m_y = m_bodyModelEntity->GetOrientation().m_rows[0].m_y;
	targetRow0.m_z = m_bodyModelEntity->GetOrientation().m_rows[0].m_z;
	targetRow1.m_x = m_bodyModelEntity->GetOrientation().m_rows[1].m_x;
	targetRow1.m_y = m_bodyModelEntity->GetOrientation().m_rows[1].m_y;
	targetRow1.m_z = m_bodyModelEntity->GetOrientation().m_rows[1].m_z;
	LegoFloat modelX = m_bodyModelEntity->GetOrientation().m_rows[2].m_x;
	LegoFloat modelY = m_bodyModelEntity->GetOrientation().m_rows[2].m_y;
	LegoFloat modelZ = m_bodyModelEntity->GetOrientation().m_rows[2].m_z;
	{
		LegoFloat x = modelZ;
		x *= oldRow1.m_y;
		x -= oldRow1.m_z * modelY;
		targetRow0.m_x = x;

		LegoFloat y = oldRow1.m_z;
		y *= modelX;
		LegoFloat ySub = modelZ;
		ySub *= oldRow1.m_x;
		y -= ySub;
		targetRow0.m_y = y;

		LegoFloat z = modelY;
		z *= oldRow1.m_x;
		LegoFloat zSub = oldRow1.m_y;
		zSub *= modelX;
		z -= zSub;
		targetRow0.m_z = z;
	}

	LegoFloat pitchLength = sqrtf(targetRow0.DistanceSquaredTo(oldRow0));
	LegoFloat dot = GolCameraBase::Dot2(&targetRow0, &oldRow2);
	if (dot < 0.0f) {
		pitchLength = -pitchLength;
	}

	LegoFloat elapsed = static_cast<LegoFloat>(p_elapsedMs);
	LegoFloat scale = g_pitchLeanRate;
	scale = -scale;
	m_pitchLean += (scale * pitchLength) * elapsed / m_racerPhysics->m_mass;
	LegoFloat decay = elapsed;
	decay *= g_pitchLeanDamping;
	decay *= m_pitchLean;
	if ((m_pitchLean > 0.0f && decay < m_pitchLean) || (m_pitchLean < 0.0f && decay > m_pitchLean)) {
		m_pitchLean -= decay;
	}
	else {
		m_pitchLean = 0.0f;
	}

	{
		LegoFloat x = modelY;
		x *= oldRow0.m_z;
		x -= modelZ * oldRow0.m_y;
		targetRow1.m_x = x;

		LegoFloat y = modelZ;
		y *= oldRow0.m_x;
		LegoFloat ySub = oldRow0.m_z;
		ySub *= modelX;
		y -= ySub;
		targetRow1.m_y = y;

		LegoFloat z = oldRow0.m_y;
		z *= modelX;
		LegoFloat zSub = modelY;
		zSub *= oldRow0.m_x;
		z -= zSub;
		targetRow1.m_z = z;
	}

	LegoFloat rollLength = sqrtf(targetRow1.DistanceSquaredTo(oldRow1));
	if (GolCameraBase::Dot2(&targetRow1, &oldRow2) < 0.0f) {
		rollLength = -rollLength;
	}

	scale = g_rollLeanRate;
	scale = -scale;
	m_rollLean += (scale * rollLength) * elapsed / m_racerPhysics->m_mass;
	decay = elapsed;
	decay *= g_rollLeanDamping;
	decay *= m_rollLean;
	if ((m_rollLean > 0.0f && decay < m_rollLean) || (m_rollLean < 0.0f && decay > m_rollLean)) {
		m_rollLean -= decay;
	}
	else {
		m_rollLean = 0.0f;
	}

	GolVec3 row0;
	if (m_pitchLean == 0.0f) {
		row0 = oldRow0;
	}
	else {
		GolVec3 lean0;
		LegoFloat value = m_pitchLean;
		LegoFloat x = value;
		x *= oldRow2.m_x;
		lean0.m_x = x;
		LegoFloat y = oldRow2.m_y;
		y *= value;
		lean0.m_y = y;
		LegoFloat z = oldRow2.m_z;
		z *= value;
		lean0.m_z = z;
		GolCameraBase::Add(&targetRow0, &lean0, &row0);
	}

	GolVec3 row1;
	if (m_rollLean == 0.0f) {
		row1 = oldRow1;
	}
	else {
		GolVec3 lean1;
		LegoFloat value = m_rollLean;
		LegoFloat x = value;
		x *= oldRow2.m_x;
		lean1.m_x = x;
		LegoFloat y = oldRow2.m_y;
		y *= value;
		lean1.m_y = y;
		LegoFloat z = oldRow2.m_z;
		z *= value;
		lean1.m_z = z;
		GolCameraBase::Add(&targetRow1, &lean1, &row1);
	}

	m_bodyModelEntity->SetPosition(position);
	m_bodyModelEntity->SetDirectionSide(row0, row1);

	if (m_secondaryEntity != NULL) {
		m_bodyModelEntity->CopyOrientationAndPositionTo(m_secondaryEntity);
		m_secondaryEntity->Update(p_elapsedMs);
	}

	m_bodyModelEntity->LocalToWorld(m_driverMountOffset, &position);
	m_driverEntity->SetPosition(position);
	m_driverEntity->CopyOrientationFrom2(*m_bodyModelEntity);
}

// FUNCTION: LEGORACERS 0x0043ebd0
void GolOrientedEntity::CopyOrientationFrom2(const GolOrientedEntity& p_other)
{
	m_orientation.m_m[0][0] = p_other.m_orientation.m_m[0][0];
	m_orientation.m_m[0][1] = p_other.m_orientation.m_m[0][1];
	m_orientation.m_m[0][2] = p_other.m_orientation.m_m[0][2];
	m_orientation.m_m[1][0] = p_other.m_orientation.m_m[1][0];
	m_orientation.m_m[1][1] = p_other.m_orientation.m_m[1][1];
	m_orientation.m_m[1][2] = p_other.m_orientation.m_m[1][2];
	m_orientation.m_m[2][0] = p_other.m_orientation.m_m[2][0];
	m_orientation.m_m[2][1] = p_other.m_orientation.m_m[2][1];
	m_orientation.m_m[2][2] = p_other.m_orientation.m_m[2][2];
}

// FUNCTION: LEGORACERS 0x0043ec10
void CarVisuals::UpdateDriver(LegoU32 p_elapsedMs)
{
	DriveController* controller = &m_racer->m_driveController;
	LegoFloat activeValue = controller->m_turnRadius;
	LegoFloat speed = m_racerPhysics->m_forwardSpeed;
	LegoU32 activePart = m_driverEntity->GetActiveState();
	LegoU32 eventFlags = m_reactionFlags;

	m_driverEntity->Update(p_elapsedMs);
	m_reactionFlags = 0;

	if (p_elapsedMs < m_lookCooldownMs) {
		m_lookCooldownMs -= p_elapsedMs;
	}
	else {
		m_lookCooldownMs = 0;
	}

	if (m_racer->m_lapsCompleted >= g_raceLapCount) {
		if (m_racer->m_standingsPosition == 1) {
			if (activePart == c_animationPart13 || activePart == c_animationPart15 || activePart == c_animationPart14) {
				return;
			}

			g_randomTableIndex = (g_randomTableIndex + 1) & c_randomTableMask;
			if (g_randomTable[g_randomTableIndex] % 2 == 0) {
				m_driverEntity->PlayPart(c_animationPart13);
				return;
			}

			m_driverEntity->PlayPart(c_animationPart14);
			m_driverEntity->QueuePartTransition(c_animationPart15);
			return;
		}

		if (activePart == c_animationPart12 || activePart == c_animationPart11) {
			return;
		}

		m_driverEntity->PlayPart(c_animationPart11);
		m_driverEntity->QueuePartTransition(c_animationPart12);
		return;
	}

	if (m_lastSpeed > 0.05f && speed < 0.01f && activePart != c_animationPart0) {
		m_racer->PlayReaction(FALSE);
		m_driverEntity->PlayPart(c_animationPart0);
		m_driverEntity->QueuePartTransition(c_animationPart9);
		m_lastSpeed = 0.0f;

		if (m_racer->m_forceFeedback != NULL) {
			m_racer->m_forceFeedback->PlayReactionRumble();
		}
		return;
	}

	m_lastSpeed = speed;

	if (eventFlags & c_flags0x384Bit0) {
		m_driverEntity->PlayPart(c_animationPart1);
		m_driverEntity->QueuePartTransition(c_animationPart9);
		return;
	}

	if (eventFlags & c_reactionHit) {
		m_driverEntity->PlayPart(c_animationPart10);
		m_driverEntity->QueuePartTransition(c_animationPart9);

		if (m_racer->m_forceFeedback != NULL) {
			m_racer->m_forceFeedback->PlayReactionRumble();
		}
		return;
	}

	if (activePart == c_animationPart0 || activePart == c_animationPart1 || activePart == c_animationPart10 ||
		activePart == c_animationPart13 || activePart == c_animationPart15 || activePart == c_animationPart12) {
		return;
	}

	if (controller->m_thrust < 0.0f && speed < 0.0f) {
		if (activePart == c_animationPart2 || activePart == c_animationPart3) {
			return;
		}

		m_driverEntity->PlayPart(c_animationPart2);
		m_driverEntity->QueuePartTransition(c_animationPart3);
		return;
	}

	if (activePart == c_animationPart3) {
		m_driverEntity->PlayPart(c_animationPart4);
		m_driverEntity->QueuePartTransition(c_animationPart9);
		return;
	}

	if (activePart == c_animationPart7 || activePart == c_animationPart16 || activePart == c_animationPart8 ||
		activePart == c_animationPart17) {
		return;
	}

	if (m_lookCooldownMs == 0) {
		GolVec3 position;
		m_carEntity->GetPosition(&position);

		Racer* racer = m_racer;
		RaceState* raceState = racer->m_raceState;
		Racer* nearbyRacer = raceState->FindNearestRacerInRange(&position, 2.0f, g_lookTargetRangeSquared);
		m_nearbyRacer = nearbyRacer;

		if (nearbyRacer != NULL) {
			GolVec3 row0;
			m_carEntity->GetOrientationRow0(&row0);

			GolVec3 row1;
			m_carEntity->GetOrientationRow1(&row1);
			GolAnimatedEntity* nearbyEntity = nearbyRacer->m_visuals.m_carEntity;

			GolVec3 nearbyPosition;
			nearbyEntity->GetPosition(&nearbyPosition);

			GolVec3 direction;
			direction.m_x = nearbyPosition.m_x - position.m_x;
			direction.m_y = nearbyPosition.m_y - position.m_y;
			direction.m_z = nearbyPosition.m_z - position.m_z;
			GolMath::NormalizeVector3(direction, &direction);

			LegoFloat forwardDot = row0.m_z * direction.m_z + row0.m_y * direction.m_y + row0.m_x * direction.m_x;
			LegoU32 animationPart = 0;
			if (forwardDot < 0.2f && forwardDot > g_lookAtDotBeside) {
				LegoFloat sideDot = row1.m_z * direction.m_z + row1.m_y * direction.m_y + row1.m_x * direction.m_x;
				animationPart = sideDot < 0.0f ? c_animationPart7 : c_animationPart16;
			}
			else if (forwardDot <= g_lookAtDotBeside && forwardDot > g_lookAtDotBehind) {
				LegoFloat sideDot = row1.m_z * direction.m_z + row1.m_y * direction.m_y + row1.m_x * direction.m_x;
				animationPart = sideDot < 0.0f ? c_animationPart8 : c_animationPart17;
			}

			if (animationPart) {
				g_randomTableIndex = (g_randomTableIndex + 1) & c_randomTableMask;
				m_lookCooldownMs =
					(g_randomTable[g_randomTableIndex] % c_avoidanceCooldownRangeMs) + c_avoidanceCooldownBaseMs;
				m_driverEntity->PlayPart(animationPart);
				m_driverEntity->QueuePartTransition(c_animationPart9);
				goto done;
			}
		}
	}

	if (activeValue < 0.0f && activePart != c_animationPart5) {
		m_driverEntity->TransitionToPart(c_animationPart5, c_animationTransitionMs, 0.0f, TRUE, TRUE, TRUE);
		return;
	}

	if (activeValue > 0.0f && activePart != c_animationPart6) {
		m_driverEntity->TransitionToPart(c_animationPart6, c_animationTransitionMs, 0.0f, TRUE, TRUE, TRUE);
		return;
	}

	if (activeValue == 0.0f && activePart != c_animationPart9) {
		m_driverEntity->TransitionToPart(c_animationPart9, c_animationTransitionMs, 0.0f, TRUE, TRUE, TRUE);
	}

done:
	return;
}

inline LegoFloat DotVectors(const GolVec3& p_left, const GolVec3& p_right)
{
	LegoFloat result = p_left.m_z;
	LegoFloat z = p_right.m_z;
	result *= z;
	LegoFloat y = p_left.m_y;
	LegoFloat rightY = p_right.m_y;
	y *= rightY;
	result += y;
	result += p_left.m_x * p_right.m_x;

	return result;
}

// FUNCTION: LEGORACERS 0x0043f1e0
void CarVisuals::UpdateSkidMarks(LegoU32 p_elapsedMs)
{
	if (!(m_flags & c_flagSkidding)) {
		return;
	}

	GolVec3 position;

	{
		for (LegoU32 i = 0; i < sizeOfArray(m_wheelSkidFlags); i++) {
			LegoU8 flags = m_wheelSkidFlags[i];
			if (flags & c_wheelSkidActive) {
				if (!(flags & c_wheelSkidGrounded) &&
					(m_racerPhysics->m_wheelProbes[i].m_flags & RacerPhysics::WheelProbe::c_flagContact)) {
					flags |= c_wheelSkidGrounded;
					m_wheelSkidFlags[i] = flags;
				}
				else {
					if (!(m_racerPhysics->m_wheelProbes[i].m_flags & RacerPhysics::WheelProbe::c_flagContact)) {
						m_wheelAirTimers[i] += p_elapsedMs;
						if (m_wheelAirTimers[i] > 150) {
							m_wheelSkidFlags[i] &= ~c_wheelSkidGrounded;
							m_wheelAirTimers[i] = 0;
						}
					}
					else {
						m_wheelAirTimers[i] = 0;
					}
				}
			}
			else {
				m_wheelSkidFlags[i] = flags & ~c_wheelSkidGrounded;
			}

			if (m_skidMarks[i]) {
				m_carEntity->LocalToWorld(m_wheelOffsets[i], &position);
				m_skidMarks[i]->AddSample(p_elapsedMs, position);
			}
		}
	}

	if (m_racerPhysics->m_flags & RacerPhysics::c_flagSpinning) {
		m_wheelSkidFlags[0] |= c_wheelSkidAllButActive;
		m_wheelSkidFlags[1] |= c_wheelSkidAllButActive;
		m_wheelSkidFlags[2] |= c_wheelSkidAllButActive;
		m_wheelSkidFlags[3] |= c_wheelSkidAllButActive;
	}
	else if (m_racer->m_flags & Racer::c_flagTurbo) {
		m_wheelSkidFlags[0] &= ~c_wheelSkidActive;
		m_wheelSkidFlags[2] |= c_wheelSkidActive;
		m_wheelSkidFlags[1] &= ~c_wheelSkidActive;
		m_wheelSkidFlags[3] |= c_wheelSkidActive;
	}
	else {
		GolVec3 slipDirection = m_racerPhysics->m_velocityDirection;
		GolVec3 side;
		m_carEntity->GetOrientationRow1(&side);
		LegoFloat dot = DotVectors(slipDirection, side);
		if (dot > 0.0f) {
			m_wheelSkidFlags[0] &= ~c_wheelSkidActive;
			m_wheelSkidFlags[2] &= ~c_wheelSkidActive;
			m_wheelSkidFlags[1] |= c_wheelSkidActive;
			m_wheelSkidFlags[3] |= c_wheelSkidActive;
		}
		else {
			m_wheelSkidFlags[0] |= c_wheelSkidActive;
			m_wheelSkidFlags[2] |= c_wheelSkidActive;
			m_wheelSkidFlags[1] &= ~c_wheelSkidActive;
			m_wheelSkidFlags[3] &= ~c_wheelSkidActive;
		}
	}

	{
		LegoU32 i = 0;
		RaceDecalManager::Trail** itemSlot = m_skidMarks;
		LegoU8 colorByte = 0xff;
		do {
			RaceDecalManager::Trail* item;
			if (((m_flags & c_flagSliding) && (item = *itemSlot) && item->GetDurationMs() == 1000) ||
				(!(m_flags & c_flagSliding) && (item = *itemSlot) && item->GetDurationMs() == 250)) {
				m_skidMarkManager->ReleaseTrail(item, 0);
				*itemSlot = NULL;
			}

			if ((m_wheelSkidFlags[i] & c_wheelSkidActive) && !*itemSlot) {
				if (m_flags & c_flagSliding) {
					*itemSlot = m_skidMarkManager->AcquireTrail(250);
				}
				else {
					*itemSlot = m_skidMarkManager->AcquireTrail(1000);
				}

				if (*itemSlot) {
					ColorRGBA color;
					color.m_red = colorByte;
					color.m_grn = colorByte;
					color.m_blu = colorByte;
					color.m_alp = colorByte;
					(*itemSlot)->SetColor(&color);
					(*itemSlot)->SetMaterialTable(&m_skidMaterialTable);

					if (i == 0 || i == 1) {
						(*itemSlot)->SetWidth(m_frontSkidWidth);
					}
					else {
						(*itemSlot)->SetWidth(m_rearSkidWidth);
					}
				}
			}
			else if (!(m_wheelSkidFlags[i] & c_wheelSkidActive) && *itemSlot) {
				m_skidMarkManager->ReleaseTrail(*itemSlot, 0);
				*itemSlot = NULL;
			}
			i++;
			itemSlot++;
		} while (i < sizeOfArray(m_skidMarks));
	}
}

inline void CrossVectors(const GolVec3& p_left, const GolVec3& p_right, GolVec3* p_dest)
{
	LegoFloat x = p_left.m_y * p_right.m_z;
	LegoFloat xSub = p_left.m_z * p_right.m_y;
	x -= xSub;
	p_dest->m_x = x;

	LegoFloat y = p_left.m_z;
	y *= p_right.m_x;
	LegoFloat ySub = p_left.m_x * p_right.m_z;
	y -= ySub;
	p_dest->m_y = y;

	LegoFloat z = p_left.m_x * p_right.m_y;
	LegoFloat zSub = p_left.m_y;
	zSub *= p_right.m_x;
	z -= zSub;
	p_dest->m_z = z;
}

// FUNCTION: LEGORACERS 0x0043f530
void CarVisuals::UpdateCurseEntity(LegoU32 p_elapsedMs)
{
	if (p_elapsedMs > m_cursePhaseMs) {
		m_cursePhaseMs = 1000;
	}
	else {
		m_cursePhaseMs -= p_elapsedMs;
	}

	if (p_elapsedMs > m_curseBlendMs) {
		m_curseBlendMs = 0;
	}
	else {
		m_curseBlendMs -= p_elapsedMs;
	}

	LegoFloat phase = static_cast<LegoFloat>(m_cursePhaseMs) * g_cursePhaseRate;
	LegoFloat indexPhase = phase;
	indexPhase *= -162.97466f;
	LegoS32 tableIndex = (0xffffff00 - static_cast<LegoS32>(indexPhase)) & c_randomTableMask;
	LegoFloat offsetX = g_cosineTable[tableIndex];
	tableIndex = static_cast<LegoS32>(phase * 162.974655f) & c_randomTableMask;
	LegoFloat offsetY = g_cosineTable[tableIndex];

	GolVec3 chaseDelta;
	GolModelEntity* entity = &m_curseEntity;
	GolVec3 position;
	entity->GetPosition(&position);

	GolVec3 target;
	m_bodyModelEntity->GetPosition(&target);
	LegoFloat targetX = g_curseOrbitRadius;
	targetX *= offsetX;
	targetX += target.m_x;
	target.m_x = targetX;
	target.m_y = g_curseOrbitRadius * offsetY + target.m_y;
	target.m_z = g_curseHoverHeight + target.m_z;

	LegoFloat speed = m_racerPhysics->m_speed > g_curseChaseMinSpeed ? m_racerPhysics->m_speed : g_curseChaseMinSpeed;
	LegoFloat elapsed = static_cast<LegoFloat>(static_cast<LegoS32>(p_elapsedMs));
	LegoFloat maxMove = elapsed * speed;
	LegoFloat dx = position.m_x - targetX;
	LegoFloat dy = position.m_y - target.m_y;
	LegoFloat dz = position.m_z - target.m_z;
	if (dz * dz + dy * dy + dx * dx > maxMove * maxMove) {
		chaseDelta.m_x = targetX - position.m_x;
		chaseDelta.m_y = target.m_y - position.m_y;
		chaseDelta.m_z = target.m_z - position.m_z;
		GolMath::NormalizeVector3(chaseDelta, &chaseDelta);
		GolVec3 movement;
		movement.m_x = chaseDelta.m_x * maxMove;
		movement.m_y = chaseDelta.m_y * maxMove;
		movement.m_z = chaseDelta.m_z * maxMove;
		position += movement;
	}
	else {
		position.m_x = targetX;
		position.m_y = target.m_y;
		position.m_z = target.m_z;
	}
	entity->SetPosition(position);

	GolVec3 up;
	up.m_x = 0.0f;
	up.m_y = 0.0f;
	up.m_z = 1.0f;

	GolVec3 delta;
	m_bodyModelEntity->GetPosition(&target);
	delta.m_x = target.m_x - position.m_x;
	delta.m_y = target.m_y - position.m_y;
	delta.m_z = target.m_z - position.m_z;
	GolMath::NormalizeVector3(delta, &delta);

	GolVec3 right;
	CrossVectors(up, delta, &right);
	GolMath::NormalizeVector3(right, &right);

	if (m_curseBlendMs > 0) {
		GolMatrix34 currentOrientation;
		entity->CopyOrientation(&currentOrientation.m_orientation);
		currentOrientation.m_position.Clear();
		GolVec3 movement;
		GolMath::NormalizeVector3(right, &movement);

		LegoFloat dot = (((((((DotVectors(movement, up))))))));
		GolVec3 projection = movement * dot;
		up -= projection;
		GolMath::NormalizeVector3(up, &up);

		CrossVectors(up, right, &delta);

		GolMatrix34 desiredOrientation;
		desiredOrientation.m_orientation.m_m[0][0] = right.m_x;
		desiredOrientation.m_orientation.m_m[0][1] = right.m_y;
		desiredOrientation.m_orientation.m_m[0][2] = right.m_z;
		desiredOrientation.m_orientation.m_m[1][0] = delta.m_x;
		desiredOrientation.m_orientation.m_m[1][1] = delta.m_y;
		desiredOrientation.m_orientation.m_m[1][2] = delta.m_z;
		desiredOrientation.m_orientation.m_m[2][0] = up.m_x;
		desiredOrientation.m_orientation.m_m[2][1] = up.m_y;
		desiredOrientation.m_orientation.m_m[2][2] = up.m_z;

		desiredOrientation.m_position.Clear();
		LegoFloat amount = static_cast<LegoFloat>(static_cast<LegoS32>(m_curseBlendMs)) * 0.001f;
		GolQuat desiredRotation;
		GolQuat currentRotation;
		GolQuat blendedRotation;
		GolMath::Matrix3ToQuat(desiredOrientation.m_orientation, &desiredRotation);
		GolMath::Matrix3ToQuat(currentOrientation.m_orientation, &currentRotation);
		GolMath::LerpQuat(currentRotation, desiredRotation, amount, &blendedRotation);

		GolMath::QuatToMatrix3(&blendedRotation, &currentOrientation.m_orientation.m_m[0][0]);
		entity->SetOrientationMatrix(currentOrientation.m_orientation);
	}
	else {
		entity->SetDirectionUp(right, up);
	}

	LegoFloat scale = m_curseEntity.GetScale();
	if (scale > g_curseMinScale) {
		LegoFloat shrink = elapsed;
		shrink *= g_unk0x004b0b18;
		shrink *= g_curseShrinkRate;
		scale -= shrink;
		if (scale < g_curseMinScale) {
			scale = g_curseMinScale;
		}
		m_curseEntity.SetScaleThenInvalidateRadius(scale);
	}
	entity->Update(p_elapsedMs);
}

// FUNCTION: LEGORACERS 0x0043fa50
void CarVisuals::UpdateShadow(GolCamera* p_camera)
{
	LegoU32 flags = m_flags;
	if ((flags & c_flagShadowVisible) || !(flags & c_flagShadowEnabled)) {
		return;
	}

	GolVec3 entityPosition;
	m_carEntity->GetPosition(&entityPosition);

	GolVec3 cameraPosition;
	p_camera->GetTransform()->GetPosition(&cameraPosition);

	LegoFloat deltaX = entityPosition.m_x - cameraPosition.m_x;
	LegoFloat deltaY = entityPosition.m_y - cameraPosition.m_y;
	LegoFloat deltaZ = entityPosition.m_z - cameraPosition.m_z;
	LegoFloat distanceSquared = deltaZ * deltaZ + deltaY * deltaY + deltaX * deltaX;
	if (distanceSquared < m_carEntity->GetModelDistance(0)) {
		m_flags |= c_flagShadowVisible;

		GolVec3 up;
		m_carEntity->GetOrientationRow1(&up);

		GolVec3 center;
		m_carEntity->GetBoundsCenter(&center);

		LegoFloat length;
		if (m_carEntity->GetScale() != 1.0f) {
			LegoFloat width = m_shadowWidth;
			width *= m_carEntity->GetScale();
			m_shadowDecal.SetWidth(width);
			length = m_carEntity->GetScale() * m_shadowLength;
		}
		else {
			LegoFloat width = m_shadowWidth;
			m_shadowDecal.SetWidth(width);
			length = m_shadowLength;
		}
		m_shadowDecal.SetLength(length);

		m_shadowDecal.SetDepth(g_unk0x004b0af0);
		center.m_z += g_shadowProbeHeight;

		DecalGeometry* field = &m_shadowDecal;
		MaterialTable* materialTable = &m_shadowMaterialTable;
		field->m_center.m_x = center.m_x;
		field->m_center.m_y = center.m_y;
		field->m_center.m_z = center.m_z;

		up.m_x = -up.m_x;
		up.m_y = -up.m_y;
		GolVec3* upVector = &up;
		GolVec3* vector = &m_shadowDirection;
		m_shadowDecal.GetEntity().SetPrimaryMaterialTable(materialTable);
		up.m_z = -up.m_z;
		field->SetOrientation(vector, upVector);
		field->Project(m_trackCollidable);
	}
}

// FUNCTION: LEGORACERS 0x0043fbc0
void CarVisuals::Draw(GolD3DRenderDevice* p_renderer)
{
	if (!(m_flags & c_flagVisible0)) {
		p_renderer->DrawModelEntity(m_carEntity);
	}

	if (!(m_flags & c_flagVisible1)) {
		p_renderer->DrawModelEntity(m_bodyModelEntity);

		if (m_secondaryEntity) {
			p_renderer->DrawModelEntity(m_secondaryEntity);
		}
	}

	if (!(m_flags & c_flagVisible2)) {
		p_renderer->DrawModelEntity(m_driverEntity);
	}
}

// FUNCTION: LEGORACERS 0x0043fc20
void CarVisuals::DrawTransparent(GolD3DRenderDevice* p_renderer)
{
	if (m_flags & c_flagShadowVisible) {
		GolCamera* camera = p_renderer->GetCurrentCamera();
		GolVec3 cameraPosition;
		camera->m_transform->GetPosition(&cameraPosition);

		DecalGeometry* field = &m_shadowDecal;
		GolVec3 position;
		LegoFloat deltaX = field->m_center.m_x;
		if (deltaX == 0) {
		}
		position.m_y = field->m_center.m_y;
		position.m_z = field->m_center.m_z;
		LegoFloat cameraPosX = cameraPosition.m_x;
		deltaX = cameraPosX - deltaX;
		LegoFloat deltaY = cameraPosition.m_y;
		deltaY -= position.m_y;
		LegoFloat deltaZ = cameraPosition.m_z - position.m_z;
		LegoFloat distanceSquared = deltaZ * deltaZ + deltaY * deltaY + deltaX * deltaX;

		LegoS32 alpha;
		if (distanceSquared <= g_shadowFadeNearSquared) {
			alpha = c_fadeAlphaMax;
		}
		else if (
			distanceSquared >= g_shadowFadeFarSquared ||
			!(alpha = c_fadeAlphaMax - static_cast<LegoS32>(
										   ((distanceSquared - g_shadowFadeNearSquared) /
											(g_shadowFadeFarSquared - g_shadowFadeNearSquared)) *
										   191.0f
									   ))
		) {
			alpha = 0;
		}

		if (alpha) {
			p_renderer->SetAlphaOverride(alpha, c_alphaOverrideFlag);
			field->Draw(p_renderer);
			p_renderer->ClearAlphaOverride();
		}
	}

	if (m_racer->m_flags & Racer::c_flagCursed) {
		p_renderer->DrawModelEntity(&m_curseEntity);
	}
}

// FUNCTION: LEGORACERS 0x0043fd30
void CarVisuals::StartTurboEffects()
{
	if (m_racer->m_controlMode != Racer::c_controlAi) {
		StartDust();
		StartCarSmoke();

		if (m_racer->m_turboLevel > 0) {
			UseTurboSkidMaterial();
			StartSkidEffects();
		}
	}
}

// FUNCTION: LEGORACERS 0x0043fd70
void CarVisuals::StopTurboEffects()
{
	StopSkidEffects();
	UseNormalSkidMaterial();
}

// FUNCTION: LEGORACERS 0x0043fd90
void CarVisuals::StartSlideSkid()
{
	m_flags |= c_flagSliding;

	if (m_racer->m_controlMode != Racer::c_controlAi) {
		StartSkidEffects();
	}
}

// FUNCTION: LEGORACERS 0x0043fdb0
void CarVisuals::StopSlideSkid()
{
	m_flags &= ~c_flagSliding;
	StopSkidEffects();
}

// FUNCTION: LEGORACERS 0x0043fdc0
LegoBool32 CarVisuals::IntersectSegment(const GolVec3* p_start, const GolVec3* p_end, GolVec3* p_hit)
{
	GolVec3 center;
	LegoFloat radius;
	m_bodyModelEntity->GetModelBounds(0, &center, &radius);
	LegoFloat radiusSquared = radius * radius;

	GolVec3 direction;
	direction.m_x = p_end->m_x - p_start->m_x;
	direction.m_y = p_end->m_y - p_start->m_y;
	direction.m_z = p_end->m_z - p_start->m_z;
	GolMath::NormalizeVector3(direction, &direction);

	LegoFloat centerDeltaZ = center.m_z - p_start->m_z;
	LegoFloat centerDeltaX = center.m_x - p_start->m_x;
	LegoFloat projection = (center.m_z - p_start->m_z) * direction.m_z + (center.m_y - p_start->m_y) * direction.m_y +
						   centerDeltaX * direction.m_x;
	LegoFloat sqZ = center.m_z - p_start->m_z;
	LegoFloat discriminant =
		radiusSquared -
		((centerDeltaX * centerDeltaX + (center.m_y - p_start->m_y) * (center.m_y - p_start->m_y) + sqZ * sqZ) -
		 projection * projection);
	if (discriminant <= 0.0f) {
		return FALSE;
	}

	LegoFloat distance = projection - static_cast<LegoFloat>(sqrt(discriminant));
	LegoFloat segmentDeltaX = p_start->m_x - p_end->m_x;
	LegoFloat segmentDeltaY = p_start->m_y - p_end->m_y;
	LegoFloat segmentDeltaZ = p_start->m_z - p_end->m_z;
	if (distance * distance >
		segmentDeltaZ * segmentDeltaZ + segmentDeltaY * segmentDeltaY + segmentDeltaX * segmentDeltaX) {
		return FALSE;
	}

	GolVec3 hitDelta;
	hitDelta.m_x = direction.m_x;
	hitDelta.m_x *= distance;
	hitDelta.m_y = direction.m_y;
	hitDelta.m_y *= distance;
	hitDelta.m_z = direction.m_z;
	hitDelta.m_z *= distance;
	p_hit->m_x = p_start->m_x + hitDelta.m_x;
	p_hit->m_y = p_start->m_y + hitDelta.m_y;
	p_hit->m_z = p_start->m_z + hitDelta.m_z;

	return TRUE;
}

// FUNCTION: LEGORACERS 0x0043ff20
void CarVisuals::RenderShadowSilhouette(GolD3DRenderDevice* p_renderer)
{
	GolMaterial* material = p_renderer->FindMaterialByName(m_shadowTextureName);
	g_carShadowRenderState.Initialize(p_renderer, material->GetTexture());

	GolVec3 position;
	m_carEntity->GetPosition(&position);
	LegoFloat origin[2];
	origin[0] = position.m_x;
	origin[1] = position.m_y;

	ColorRGBA color = {0, 0, 0, 0};
	g_carShadowRenderState.SetFillColor(&color);

	color.m_red = 8;
	color.m_grn = 8;
	color.m_blu = 8;
	color.m_alp = 0xff;
	g_carShadowRenderState.SetSilhouetteColor(&color);

	LegoFloat width = m_shadowWidth;
	width *= 1.15f;
	LegoFloat length = m_shadowLength;
	length *= 1.15f;
	g_carShadowRenderState.BeginCapture(origin, length, width, g_silhouetteClearMask | g_silhouetteFlattenMask);
	g_carShadowRenderState.RenderEntity(m_carEntity, 0);
	g_carShadowRenderState.RenderEntity(m_bodyModelEntity, 0);

	if (m_secondaryEntity) {
		g_carShadowRenderState.RenderEntity(m_secondaryEntity, 0);
	}

	g_carShadowRenderState.EndCapture();
}

// FUNCTION: LEGORACERS 0x00440030
void CarVisuals::RebuildEntityGroup()
{
	m_entityGroup.Allocate(4);

	if (m_bodyModelEntity && !(m_flags & c_flagVisible1)) {
		m_entityGroup.AddEntity(m_bodyModelEntity);
	}

	if (m_secondaryEntity && !(m_flags & c_flagVisible1)) {
		m_entityGroup.AddEntity(m_secondaryEntity);
	}

	if (m_carEntity && !(m_flags & c_flagVisible0)) {
		m_entityGroup.AddEntity(m_carEntity);
	}

	if (m_driverEntity && !(m_flags & c_flagVisible2)) {
		m_entityGroup.AddEntity(m_driverEntity);
	}
}

// FUNCTION: LEGORACERS 0x004400a0
void CarVisuals::SetColorTransform(ColorTransform* p_transform)
{
	m_baseColorTransform = *p_transform;

	LegoU32 wasFlashing = m_isFlashing;
	m_hasColorTransform = 1;

	if (!wasFlashing) {
		m_entityGroup.ApplyColorTransform(&m_baseColorTransform);
	}
}

// FUNCTION: LEGORACERS 0x004400e0
void CarVisuals::ClearColorTransform()
{
	LegoU32 wasFlashing = m_isFlashing;
	m_hasColorTransform = 0;

	if (!wasFlashing) {
		m_entityGroup.ClearColorTransform();
	}
}

// FUNCTION: LEGORACERS 0x00440100
void CarVisuals::FlashColor(ColorTransform* p_transform, undefined4 p_durationMs)
{
	m_isFlashing = 1;
	m_flashTimerMs = p_durationMs;
	m_entityGroup.ApplyColorTransform(p_transform);
}

// FUNCTION: LEGORACERS 0x00440130
void CarVisuals::EndFlash()
{
	LegoU32 hadColorTransform = m_hasColorTransform;
	m_isFlashing = 0;
	m_flashTimerMs = 0;

	if (hadColorTransform) {
		m_entityGroup.ApplyColorTransform(&m_baseColorTransform);
	}
	else {
		m_entityGroup.ClearColorTransform();
	}
}

// FUNCTION: LEGORACERS 0x00440160
void CarVisuals::SetScale(LegoFloat p_scale)
{
	m_carEntity->SetScaleAndInvalidateRadius(p_scale);
	m_bodyModelEntity->SetScaleAndInvalidateRadius(p_scale);

	if (m_secondaryEntity) {
		m_secondaryEntity->SetScaleAndInvalidateRadius(p_scale);
	}

	m_driverEntity->SetScaleAndInvalidateRadius(p_scale);
}

// FUNCTION: LEGORACERS 0x004401a0
void CarVisuals::ResetDriverAnimation()
{
	m_driverEntity->PlayPart(9);
}

// FUNCTION: LEGORACERS 0x004401b0
void CarVisuals::PlayForwardAnimation()
{
	if (m_carEntity->GetActiveState()) {
		m_carEntity->PlayPart(0);
	}
}

// FUNCTION: LEGORACERS 0x004401e0
void CarVisuals::PlayReverseAnimation()
{
	CmbModelPart* modelPart = m_carEntity->GetModelPart();

	if (modelPart->GetPartCount() > 1 && m_carEntity->GetActiveState() != 1) {
		m_carEntity->PlayPart(1);
	}
}
