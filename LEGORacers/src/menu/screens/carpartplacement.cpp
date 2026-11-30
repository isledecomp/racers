#include "audio/soundgroupbinding.h"
#include "camera/golcamera.h"
#include "core/gol.h"
#include "decomp.h"
#include "golerror.h"
#include "golmodelbase.h"
#include "golscenenode.h"
#include "menu/menugamecontext.h"
#include "menu/screens/carmodelscreenbase.h"
#include "racer/drivercosmetics.h"
#include "silhouettemasks.h"

#include <float.h>
#include <math.h>
#include <string.h>

// This object's copies of the silhouettemasks.h flags.
// GLOBAL: LEGORACERS 0x004c1f88
// g_silhouetteClearMask

// GLOBAL: LEGORACERS 0x004c1f8c
// g_silhouetteFlattenMask

extern const LegoFloat g_carBuildModelHeightScale;

DECOMP_SIZE_ASSERT(CarModelScreenBase::CarPartPlacement, 0x2d0)
DECOMP_SIZE_ASSERT(CarModelScreenBase::CarPartPlacement::CreateParams, 0x30)

// GLOBAL: LEGORACERS 0x004b2e68
extern const LegoFloat g_carPartPlacementMaxFloat = FLT_MAX;

// GLOBAL: LEGORACERS 0x004b2e6c
static const LegoFloat g_twoPiPlacement = 6.2831855f;

// GLOBAL: LEGORACERS 0x004b2e70
const LegoFloat g_placementAlphaScale = 50.0f;

// GLOBAL: LEGORACERS 0x004b2e74
const LegoFloat g_pieceBobRate = 0.01f;

// GLOBAL: LEGORACERS 0x004b2e78
const LegoFloat g_pieceRiseRate = 0.01f;

// GLOBAL: LEGORACERS 0x004b2e7c
const LegoFloat g_resetRiseRate = 0.006f;

// GLOBAL: LEGORACERS 0x004b2e80
const GolVec3 g_carPartCameraMinPositions[] = {
	{0.0f, -14.0f, 9.0f},
	{0.0f, -10.0f, 14.0f},
	{0.0f, -0.3f, 17.0f},
};

// GLOBAL: LEGORACERS 0x004b2ea8
const GolVec3 g_carPartCameraMaxPositions[] = {
	{0.0f, -18.0f, 10.0f},
	{0.0f, -12.0f, 17.0f},
	{0.0f, -0.3f, 20.0f},
};

// GLOBAL: LEGORACERS 0x004b2ecc
extern const LegoFloat g_carPartCameraMinDistance = 5.9f;

// GLOBAL: LEGORACERS 0x004b2ed0
extern const LegoFloat g_carPartCameraMaxDistance = 8.5f;

// GLOBAL: LEGORACERS 0x004b2ed4
extern const LegoFloat g_carPartHoverHeight = 1.2f;

// GLOBAL: LEGORACERS 0x004b2ed8
extern const LegoFloat g_pieceCommitHeight = 1.0f;

extern LegoFloat g_viewAngleStep;

// FUNCTION: LEGORACERS 0x004778f0
CarModelScreenBase::CarPartPlacement::CarPartPlacement()
{
	LegoFloat angle = 1.57f;

	for (LegoS32 i = 0; i < 8; i++) {
		m_viewAngles[i] = angle;
		angle += g_viewAngleStep;
		if (angle >= 6.2831855f) {
			angle -= 6.2831855f;
		}
	}

	Reset();
}

// FUNCTION: LEGORACERS 0x004779d0
CarModelScreenBase::CarPartPlacement::~CarPartPlacement()
{
	Destroy();
}

// FUNCTION: LEGORACERS 0x00477a40
void CarModelScreenBase::CarPartPlacement::Reset()
{
	m_overlayVisible = 1;
	m_piecePosition.m_z = 0.0f;
	m_piecePosition.m_y = 0.0f;
	m_piecePosition.m_x = 0.0f;
	m_context = NULL;
	m_driverModel = NULL;
	m_bodySceneNode = NULL;
	m_screen = NULL;
	m_previewDirty = 0;
	m_animFlags = 0;
	m_viewSlot = 0;
	m_pieceAnimMs = 0;
	m_bobMs = 0;
	m_pieceAnimPhase = FALSE;
	m_pieceHeight = 0;
	m_pieceRestHeight = 0;
	m_commitHeight = 0;
	m_pitchTarget = FALSE;
	m_viewResetDelayMs = 0;
	m_viewAngle = 0;
	m_viewAnimMs = 0;
	m_viewAnimRemainingMs = 0;
	m_viewPitch = 0;
	m_viewAngleF = 0;
	m_focusedPane = 0;
	m_carSizeBlend = 0;
}

// FUNCTION: LEGORACERS 0x00477ae0
LegoBool32 CarModelScreenBase::CarPartPlacement::Create(CreateParams* p_createParams)
{
	Destroy();

	m_screen = p_createParams->m_screen;
	m_soundGroupBinding = p_createParams->m_soundGroupBinding;
	m_context = p_createParams->m_context;
	m_piecePosition.m_x = p_createParams->m_piecePosition.m_x;
	m_piecePosition.m_y = p_createParams->m_piecePosition.m_y;
	m_piecePosition.m_z = p_createParams->m_piecePosition.m_z;

	if (MenuSceneElement::Create(p_createParams)) {
		CreateDriverModel(p_createParams->m_useBinaryFiles);
		CreateCarGroup();
		ResetCamera();
		CreatePieceModel();
		m_placement.FUN_004513d0(&m_context->m_carBuildModel);
		SetViewSlot(TRUE);
		BeginViewReset(FALSE);
	}

	return m_created;
}

// FUNCTION: LEGORACERS 0x00477b80
LegoBool32 CarModelScreenBase::CarPartPlacement::Destroy()
{
	if (!m_created) {
		return TRUE;
	}

	if (m_pieceEntity.HasModel()) {
		m_golExport->DestroyModel(m_pieceModel);
	}

	m_driverEntity.ResetModelState();

	if (m_bodySceneNode) {
		m_golExport->DestroySceneNode(m_bodySceneNode);
	}

	if (m_driverModel) {
		m_golExport->DestroyModel(m_driverModel);
	}

	return MenuSceneElement::Destroy();
}

// FUNCTION: LEGORACERS 0x00477bf0
void CarModelScreenBase::CarPartPlacement::ResetCamera()
{
	GolVec3 targetPosition;
	GetViewPosition(&m_cameraEye, 0);
	LegoFloat targetZ = m_piecePosition.m_z + 4.0f;
	targetPosition.m_x = m_piecePosition.m_x;
	targetPosition.m_y = m_piecePosition.m_y;
	targetPosition.m_z = targetZ;
	m_pitchTarget = 0;
	m_viewPitch = 0;
	m_sceneView->SetCameraLookAt(&m_cameraEye, &targetPosition);
}

// FUNCTION: LEGORACERS 0x00477c50
void CarModelScreenBase::CarPartPlacement::CreatePieceModel()
{
	m_pieceModel = m_golExport->CreateModel();
	if (m_pieceModel == NULL) {
		GOL_FATALERROR(c_golErrorOutOfMemory);
	}

	LegoS32 maxHighPieceOffset = m_context->m_pieceLibrary.GetMaxHighPieceOffset();
	m_pieceModel->Allocate(m_renderer, 2, maxHighPieceOffset * 3, maxHighPieceOffset, 100, 5);
	m_pieceEntity.SetPrimaryModel(m_pieceModel, g_carPartPlacementMaxFloat);
}

// FUNCTION: LEGORACERS 0x00477cc0
void CarModelScreenBase::CarPartPlacement::CreateDriverModel(undefined4)
{
	DriverCosmetics cosmetics;
	m_context->m_modelBuilder.SetExpressionMask(0xffff);
	m_context->m_saveSystem.GetActiveRecord().GetCosmetics(&cosmetics);

	m_driverModel = m_context->m_modelBuilder.BuildDriverModel(&cosmetics, NULL, 0);
	if (m_driverModel == NULL) {
		GOL_FATALERROR(c_golErrorOutOfMemory);
	}

	m_context->m_modelBuilder.ApplyFaceExpression(m_driverModel, &cosmetics);

	m_bodySceneNode = m_golExport->CreateSceneNode();
	m_bodySceneNode->CopyFrom(m_context->m_modelBuilder.GetBodySceneNode(&cosmetics));
	if (m_bodySceneNode == NULL) {
		GOL_FATALERROR(c_golErrorOutOfMemory);
	}

	m_bodyModelPart = m_context->m_modelBuilder.GetBodyModelPart(&cosmetics);
	m_driverEntity.SetModel(m_driverModel, m_bodySceneNode, m_bodyModelPart, g_carPartPlacementMaxFloat);
}

// FUNCTION: LEGORACERS 0x00477dc0
void CarModelScreenBase::CarPartPlacement::CreateCarGroup()
{
	AwardCinematicScreen::SceneEntityGroup::CreateParams createParams;
	::memset(&createParams, 0, sizeof(createParams));
	createParams.m_chassisModels = &m_context->m_chassisModels;
	createParams.m_buildModel = &m_context->m_carBuildModel;
	createParams.m_carEntity = m_context->m_carBuildModel.GetModelEntity();
	createParams.m_driverEntity = &m_driverEntity;
	m_context->m_saveSystem.GetActiveRecord().GetChassisName(createParams.m_chassisName);

	m_carGroup.Create(&createParams);
	m_carGroup.SetPosition(m_piecePosition);
	m_carGroup.UpdateBounds();
}

// FUNCTION: LEGORACERS 0x00477e40
void CarModelScreenBase::CarPartPlacement::SelectPieceChoice(LegoS32 p_choice)
{
	CarPartSet::Entry* entry = m_context->m_partSet.GetSelectedEntry();
	LegoS32 colorRecordIndex;
	m_selectedChoice = p_choice;
	entry->GetChoice(p_choice, &p_choice, &colorRecordIndex);

	LegoPieceLibrary::PieceRecord* pieceRecord = m_context->m_pieceLibrary.FindPieceRecord(p_choice, TRUE);
	m_placement.SetPiece(pieceRecord, colorRecordIndex, entry->GetPieceType());

	LegoS32 x;
	LegoS32 y;
	LegoS32 rotation;
	m_placement.GetPlacement(&x, &y, &rotation);

	m_context->m_carBuildModel.UpdateOffset(TRUE);
	m_context->m_carBuildModel.RefreshOverlay(&m_placement, &m_pieceEntity);
	m_pieceEntity.SetPosition(m_piecePosition);
	m_previewDirty = 1;
}

// FUNCTION: LEGORACERS 0x00477f00
void CarModelScreenBase::CarPartPlacement::SetViewSlot(LegoS32 p_slot)
{
	m_viewSlot = static_cast<LegoS8>(p_slot);
	m_viewAngleF = static_cast<LegoFloat>(p_slot);
	ApplyViewAngle(m_viewAngles[m_viewSlot]);
}

// FUNCTION: LEGORACERS 0x00477f30
void CarModelScreenBase::CarPartPlacement::ApplyViewAngle(LegoFloat p_angle)
{
	GolVec3 direction;
	GolVec3 up;

	direction.m_x = 1.0f;
	direction.m_y = 0.0f;
	direction.m_z = 0.0f;
	up.m_x = 0.0f;
	up.m_y = 0.0f;
	up.m_z = 1.0f;

	GolMath::RotateAboutAxis(&direction, &direction, &up, p_angle);
	m_carGroup.SetDirectionUp(direction, up);
	m_pieceEntity.SetDirectionUp(direction, up);
}

// FUNCTION: LEGORACERS 0x00477fc0
LegoBool32 CarModelScreenBase::CarPartPlacement::RotateViewAnalog(LegoFloat p_delta)
{
	if ((m_animFlags & c_flagRotatingAroundCar) || p_delta == 0.0f) {
		return FALSE;
	}

	m_viewAngleF += p_delta;
	if (m_viewAngleF < 0.0f) {
		m_viewAngleF += 8.0f;
	}
	else if (m_viewAngleF >= 8.0f) {
		m_viewAngleF -= 8.0f;
	}

	LegoS32 index = static_cast<LegoS32>(m_viewAngleF);
	m_viewAngle = m_viewAngles[index] + ((m_viewAngleF - index) * g_viewAngleStep);
	ApplyViewAngle(m_viewAngle);
	return TRUE;
}

// FUNCTION: LEGORACERS 0x00478080
LegoBool32 CarModelScreenBase::CarPartPlacement::RotateViewStep(LegoS32 p_delta, LegoBool32 p_setCurrentAngle)
{
	if (m_animFlags & c_flagRotatingAroundCar) {
		return FALSE;
	}

	m_animFlags |= c_flagRotatingAroundCar;
	m_viewAnimMs = 150;
	m_viewAnimRemainingMs = 150;

	if (p_setCurrentAngle) {
		m_viewAngle = m_viewAngles[m_viewSlot];
	}

	m_viewSlot += static_cast<LegoS8>(p_delta);
	if (m_viewSlot >= 0) {
		m_viewSlot %= 8;
	}
	else {
		m_viewSlot += 8;
	}

	m_viewAngleF = m_viewSlot;
	return TRUE;
}

// FUNCTION: LEGORACERS 0x00478120
void CarModelScreenBase::CarPartPlacement::SnapViewRotation()
{
	if (m_animFlags & c_flagRotatingAroundCar) {
		return;
	}

	LegoS32 index = static_cast<LegoS32>(m_viewAngleF + 0.5f);
	if (index == 8) {
		index = 0;
	}

	if (index != m_viewSlot || static_cast<LegoFloat>(index) != m_viewAngleF) {
		RotateViewStep(index - m_viewSlot, FALSE);
	}
}

// FUNCTION: LEGORACERS 0x00478180
LegoBool32 CarModelScreenBase::CarPartPlacement::PitchViewAnalog(LegoFloat p_delta)
{
	if ((m_animFlags & c_flagPitchChanging) || p_delta == 0.0f) {
		return FALSE;
	}

	if (p_delta > 0.0f) {
		if (m_viewPitch >= 2.0f) {
			return FALSE;
		}
	}
	else if (m_viewPitch <= 0.0f) {
		return FALSE;
	}

	m_viewPitch += p_delta;
	if (m_viewPitch < 0.0f) {
		m_viewPitch = 0.0f;
	}
	else if (m_viewPitch > 2.0f) {
		m_viewPitch = 2.0f;
	}

	LegoS32 index = static_cast<LegoS32>(m_viewPitch);
	if (index == 2) {
		index = 1;
	}

	LegoFloat interpolation = m_viewPitch - static_cast<LegoFloat>(index);
	GolVec3 minPosition;
	GolVec3 maxPosition;
	GetViewPosition(&minPosition, index);
	GetViewPosition(&maxPosition, index + 1);

	GolVec3 targetPosition;
	LegoFloat targetZ = m_piecePosition.m_z;
	targetZ += 4.0f;
	m_cameraEye.m_x = ((maxPosition.m_x - minPosition.m_x) * interpolation) + minPosition.m_x;
	targetPosition.m_x = m_piecePosition.m_x;
	targetPosition.m_y = m_piecePosition.m_y;
	m_cameraEye.m_y = ((maxPosition.m_y - minPosition.m_y) * interpolation) + minPosition.m_y;
	m_cameraEye.m_z = ((maxPosition.m_z - minPosition.m_z) * interpolation) + minPosition.m_z;
	targetPosition.m_z = targetZ;
	m_sceneView->SetCameraLookAt(&m_cameraEye, &targetPosition);
	return TRUE;
}

// FUNCTION: LEGORACERS 0x004782f0
LegoBool32 CarModelScreenBase::CarPartPlacement::PitchViewStep(LegoS32 p_delta, LegoBool32 p_setCurrentPosition)
{
	if (m_animFlags & c_flagPitchChanging) {
		return FALSE;
	}

	if ((p_delta < 0 && m_pitchTarget == 0) || (p_delta > 0 && m_pitchTarget == 2)) {
		return FALSE;
	}

	if (p_setCurrentPosition) {
		GetViewPosition(&m_cameraEye, m_pitchTarget);
	}

	if (p_delta < 0) {
		if (-p_delta > m_pitchTarget) {
			m_pitchTarget = 0;
		}
		else {
			m_pitchTarget += static_cast<LegoS8>(p_delta);
		}
	}
	else {
		m_pitchTarget += static_cast<LegoU8>(p_delta);
		if (m_pitchTarget >= 2) {
			m_pitchTarget = 2;
		}
	}

	LegoU32 flags = m_animFlags;
	flags |= c_flagPitchChanging;
	LegoS32 pitchIndex = m_pitchTarget;
	m_viewResetDelayMs = 300;
	m_animFlags = flags;
	m_viewPitch = static_cast<LegoFloat>(pitchIndex);
	return TRUE;
}

// FUNCTION: LEGORACERS 0x004783d0
void CarModelScreenBase::CarPartPlacement::SnapViewPitch()
{
	if (m_animFlags & c_flagPitchChanging) {
		return;
	}

	GolVec3 cameraPosition;
	GolCamera* camera = m_sceneView->GetCamera();
	camera->m_transform->GetPosition(&cameraPosition);

	LegoU32 closestIndex = 0;
	GolVec3 position;
	GetViewPosition(&position, 0);
	LegoFloat deltaX = cameraPosition.m_x - position.m_x;
	LegoFloat deltaY = cameraPosition.m_y - position.m_y;
	LegoFloat deltaZ = cameraPosition.m_z - position.m_z;
	LegoU32 i = 1;
	LegoFloat closestDistance = GOL_SQUARED(deltaX) + GOL_SQUARED(deltaY) + GOL_SQUARED(deltaZ);

	for (; i < 3; i++) {
		GetViewPosition(&position, i);
		LegoFloat currentDeltaX = cameraPosition.m_x - position.m_x;
		LegoFloat currentDeltaY = cameraPosition.m_y - position.m_y;
		LegoFloat currentDeltaZ = cameraPosition.m_z - position.m_z;
		LegoFloat distance = GOL_SQUARED(currentDeltaX) + GOL_SQUARED(currentDeltaY) + GOL_SQUARED(currentDeltaZ);
		if (distance < closestDistance) {
			closestDistance = distance;
			closestIndex = i;
		}
	}

	if (closestDistance == 0.0f) {
		m_pitchTarget = static_cast<LegoU8>(closestIndex);
	}
	else {
		PitchViewStep(closestIndex - m_pitchTarget, FALSE);
	}
}

// FUNCTION: LEGORACERS 0x004784d0
LegoBool32 CarModelScreenBase::CarPartPlacement::BeginViewReset(LegoBool32 p_rotateFirst)
{
	if (m_animFlags & c_flagPitchChanging) {
		return FALSE;
	}

	if (p_rotateFirst) {
		if (!RotateViewStep(9 - m_viewSlot, TRUE)) {
			return FALSE;
		}

		GetViewPosition(&m_cameraEye, m_pitchTarget);
		m_viewResetDelayMs = 300;
	}
	else {
		m_viewResetDelayMs = 1;
	}

	m_pitchTarget = 1;
	m_animFlags |= c_flagPitchChanging;
	m_viewPitch = 1.0f;
	return TRUE;
}

// FUNCTION: LEGORACERS 0x00478560
void CarModelScreenBase::CarPartPlacement::RotatePiece()
{
	m_placement.Rotate();
	m_context->m_carBuildModel.UpdateOffset(TRUE);
	m_context->m_carBuildModel.RefreshOverlay(&m_placement, &m_pieceEntity);
	m_pieceEntity.SetPosition(m_piecePosition);
}

// FUNCTION: LEGORACERS 0x004785b0
LegoBool32 CarModelScreenBase::CarPartPlacement::MovePieceX(LegoS32 p_delta)
{
	LegoS32 oldX;
	LegoS32 newX;
	LegoS32 oldY;
	LegoS32 newY;
	LegoS32 oldRotation;
	LegoS32 newRotation;

	m_placement.GetPlacement(&oldX, &oldY, &oldRotation);
	m_placement.MoveX(p_delta);
	m_placement.GetPlacement(&newX, &newY, &newRotation);
	if (oldX == newX && oldY == newY && oldRotation == newRotation) {
		return FALSE;
	}

	m_context->m_carBuildModel.UpdateOffset(TRUE);
	m_context->m_carBuildModel.RefreshOverlay(&m_placement, &m_pieceEntity);
	m_pieceEntity.SetPosition(m_piecePosition);
	return TRUE;
}

// FUNCTION: LEGORACERS 0x00478670
LegoBool32 CarModelScreenBase::CarPartPlacement::MovePieceY(LegoS32 p_delta)
{
	LegoS32 oldX;
	LegoS32 newX;
	LegoS32 oldY;
	LegoS32 newY;
	LegoS32 oldRotation;
	LegoS32 newRotation;

	m_placement.GetPlacement(&oldX, &oldY, &oldRotation);
	m_placement.MoveY(p_delta);
	m_placement.GetPlacement(&newX, &newY, &newRotation);
	if (oldX == newX && oldY == newY && oldRotation == newRotation) {
		return FALSE;
	}

	m_context->m_carBuildModel.UpdateOffset(TRUE);
	m_context->m_carBuildModel.RefreshOverlay(&m_placement, &m_pieceEntity);
	m_pieceEntity.SetPosition(m_piecePosition);
	return TRUE;
}

// FUNCTION: LEGORACERS 0x00478730
LegoBool32 CarModelScreenBase::CarPartPlacement::CommitPiece()
{
	LegoS32 x;
	LegoS32 y;
	LegoS32 rotation;
	LegoPieceLibrary::PieceRecord* pieceRecord = m_placement.GetPieceRecord();
	m_placement.GetPlacement(&x, &y, &rotation);

	LegoS32 result = m_context->m_carBuildModel.TestPlacement(pieceRecord, x, y, rotation);
	if (result < 0) {
		if (result != -7) {
			m_soundGroupBinding->PlaySoundByIndex(18);
		}
		else {
			m_screen->ShowPlacementError();
		}

		return FALSE;
	}

	m_context->m_saveSystem.GetActiveRecord().MarkCarModified();
	m_animFlags |= c_flagCommittingPart;
	m_commitHeight = g_pieceCommitHeight;
	m_feedbackMs = 2500;
	return TRUE;
}

// FUNCTION: LEGORACERS 0x004787e0
LegoBool32 CarModelScreenBase::CarPartPlacement::UndoLastPiece(
	LegoS32* p_partType,
	LegoS32* p_pieceType,
	LegoS32* p_colorRecordIndex
)
{
	CarBuildModel* carModel = &m_context->m_carBuildModel;
	LegoS32 count = carModel->GetPlacedPieceCount();

	if (count == 1) {
		m_soundGroupBinding->PlaySoundByIndex(18);
		*p_colorRecordIndex = 0;
		*p_pieceType = 0;
		*p_partType = 0;
		return FALSE;
	}

	LegoPieceLibrary::PieceRecord* pieceRecord;
	LegoS32 x;
	LegoS32 y;
	LegoS32 anchor;
	LegoS32 rotation;
	carModel->GetPieceInfo(count - 1, &pieceRecord, &x, &y, &anchor, &rotation, p_colorRecordIndex, p_partType);
	carModel->RemoveLastPiece();
	carModel->UpdateOffset(TRUE);
	carModel->RebuildModel(1, 127);
	m_placement.SetPiece(pieceRecord, *p_colorRecordIndex, 0);
	m_placement.SetPlacement(x, y, rotation, 0);
	carModel->RefreshOverlay(&m_placement, &m_pieceEntity);
	*p_pieceType = pieceRecord->m_pieceType;
	m_context->m_saveSystem.GetActiveRecord().MarkCarModified();
	m_soundGroupBinding->PlaySoundByIndex(13);
	return TRUE;
}

// FUNCTION: LEGORACERS 0x004788f0
LegoBool32 CarModelScreenBase::CarPartPlacement::Draw()
{
	ColorRGBA originalColor;
	ColorRGBA highlightColor;
	GolRenderDevice::MaterialColor* material = m_renderer->GetCurrentMaterialColor();
	originalColor.m_red = 0x78;
	originalColor.m_grn = 0x78;
	originalColor.m_blu = 0x78;
	originalColor.m_alp = 0xff;
	highlightColor.m_red = 0xb4;
	highlightColor.m_grn = 0xb4;
	highlightColor.m_blu = 0xb4;
	highlightColor.m_alp = 0xff;

	if (material == NULL) {
		material = &m_pieceMaterial;
		material->SetColor(originalColor);
		m_renderer->SetAmbient(material);
	}

	originalColor = material->GetColor();
	if (m_focusedPane == 2) {
		material->SetColor(highlightColor);
		m_renderer->ApplyLights();
	}

	m_carGroup.Draw(*m_renderer);

	if (m_focusedPane == 2) {
		material->SetColor(originalColor);
		m_renderer->ApplyLights();
	}

	if (m_previewDirty) {
		if (m_overlayVisible) {
			m_context->m_carBuildModel.DrawOverlay(m_renderer, 0.1f);
		}

		GolModelEntity* entity = &m_pieceEntity;
		GolVec3 position;
		position.m_x = m_piecePosition.m_x;
		position.m_y = m_piecePosition.m_y;
		position.m_z = m_pieceHeight;
		entity->SetPosition(position);

		if (m_focusedPane == 1) {
			material->SetColor(highlightColor);
			m_renderer->ApplyLights();
		}

		if (!(m_animFlags & (c_flagCommittingPart | c_flagResettingView))) {
			if ((m_pieceAnimPhase & c_placementFeedbackMask) && m_pitchTarget != 2) {
				m_renderer->SetAlphaOverride(0x40, 0);
				m_renderer->DrawModelEntity(entity);
				m_renderer->ClearAlphaOverride();
			}
		}

		LegoU32 alpha;
		if (m_pieceAnimPhase & c_placementFeedbackMask) {
			alpha = 0x96;
			LegoFloat value = m_pieceHeight - m_pieceRestHeight - g_carPartHoverHeight;

			if (value < g_carPartHoverHeight && m_pitchTarget != 2) {
				if (value < 0.0f) {
					alpha = 0;
				}
				else {
					LegoFloat alphaValue = value;
					alphaValue /= g_carPartHoverHeight;
					alphaValue *= 150.0f;
					alpha = static_cast<LegoS32>(alphaValue);
				}
			}
		}
		else {
			LegoFloat scaledTime = static_cast<LegoFloat>(static_cast<LegoS32>(m_bobMs));
			scaledTime *= 0.001f;
			scaledTime *= 6.2831855f;
			scaledTime *= -162.97466f;
			LegoS32 index = (0xffffff00 - static_cast<LegoS32>(scaledTime)) & 0x3ff;
			LegoFloat interpolation = g_cosineTable[index];
			LegoFloat scaledAlpha;
			scaledAlpha = interpolation * g_placementAlphaScale;
			interpolation = scaledAlpha;
			alpha = static_cast<LegoS32>(interpolation);
			alpha += 0x64;
		}

		position.m_z = m_pieceRestHeight;
		entity->SetPosition(position);

		if (!(m_animFlags & (c_flagCommittingPart | c_flagResettingView)) && alpha > 0) {
			m_renderer->SetAlphaOverride(alpha, 0);
			m_renderer->DrawModelEntity(entity);
			m_renderer->ClearAlphaOverride();
		}

		if (m_animFlags & (c_flagCommittingPart | c_flagResettingView)) {
			position.m_z = m_commitHeight;
		}
		else {
			position.m_z = g_pieceCommitHeight;
		}

		entity->SetPosition(position);

		if (m_pitchTarget != 2 || (m_animFlags & (c_flagCommittingPart | c_flagResettingView))) {
			m_renderer->DrawModelEntity(entity);
		}

		entity->SetPosition(m_piecePosition);

		if (m_focusedPane == 1) {
			material->SetColor(originalColor);
			m_renderer->ApplyLights();
		}
	}

	if (!(m_animFlags & (c_flagCommittingPart | c_flagResettingView))) {
		m_overlayVisible = TRUE;
	}

	return TRUE;
}

// FUNCTION: LEGORACERS 0x00478be0
LegoBool32 CarModelScreenBase::CarPartPlacement::Update(undefined4 p_elapsed)
{
	UpdatePieceBob(p_elapsed);

	if (p_elapsed >= m_bobMs) {
		m_bobMs = m_bobMs - p_elapsed + 1000;
	}
	else {
		m_bobMs -= p_elapsed;
	}

	m_driverEntity.Update(p_elapsed);

	if (m_animFlags) {
		if (m_animFlags & c_flagRotatingAroundCar) {
			UpdateViewRotation(p_elapsed);
		}
		if (m_animFlags & c_flagPitchChanging) {
			UpdateViewPitch(p_elapsed);
		}
		if (m_animFlags & c_flagCommittingPart) {
			UpdateCommitFeedback(p_elapsed);
		}
		if (m_animFlags & c_flagResettingView) {
			UpdateResetAnimation(p_elapsed);
		}
	}

	return TRUE;
}

// FUNCTION: LEGORACERS 0x00478c70
void CarModelScreenBase::CarPartPlacement::UpdatePieceBob(LegoS32 p_elapsed)
{
	if (m_animFlags & (c_flagCommittingPart | c_flagResettingView)) {
		return;
	}

	LegoS32 x;
	LegoS32 y;
	LegoS32 rotation;
	LegoPieceLibrary::PieceRecord* pieceRecord = m_placement.GetPieceRecord();
	m_placement.GetPlacement(&x, &y, &rotation);

	LegoS32 result = m_context->m_carBuildModel.TestPlacement(pieceRecord, x, y, rotation);
	if (result >= 0) {
		if (!m_pieceAnimPhase) {
			StartPieceLower(0);
		}
	}
	else {
		m_pieceAnimPhase &= ~c_placementFeedbackMask;
		m_pieceHeight = m_pieceRestHeight;
	}

	LegoU8 feedbackFlags = m_pieceAnimPhase;
	if (feedbackFlags & c_placementFeedbackMask) {
		if (p_elapsed >= m_pieceAnimMs) {
			if (feedbackFlags & c_placementFeedbackLowering) {
				m_pieceAnimMs = 0;
				m_pieceAnimPhase = (feedbackFlags & ~c_placementFeedbackLowering) | c_placementFeedbackHold;
			}
			else if (feedbackFlags & c_placementFeedbackHold) {
				StartPieceRaise(p_elapsed - m_pieceAnimMs);
			}
			else if (feedbackFlags & c_placementFeedbackRaising) {
				StartPieceLower(p_elapsed - m_pieceAnimMs);
			}
		}
		else {
			m_pieceAnimMs -= p_elapsed;
		}
	}

	m_pieceRestHeight =
		(m_context->m_carBuildModel.GetOverlayHeight() * g_carBuildModelHeightScale) + (g_pieceCommitHeight - 8.4f);

	feedbackFlags = m_pieceAnimPhase;
	if (feedbackFlags & c_placementFeedbackMask) {
		if (feedbackFlags & c_placementFeedbackLowering) {
			LegoFloat delta = static_cast<LegoFloat>(static_cast<LegoS32>(m_pieceHeight - m_pieceRestHeight));
			delta *= 0.33333334f;
			if (delta > 1.0f) {
				delta = 1.0f;
			}
			else if (delta < 0.3f) {
				delta = 0.3f;
			}

			delta *= g_pieceBobRate;
			LegoFloat elapsed = static_cast<LegoFloat>(p_elapsed);
			delta *= elapsed;
			m_pieceHeight -= delta;
			if (m_pieceHeight <= m_pieceRestHeight) {
				m_pieceAnimMs = 0;
				m_pieceHeight = m_pieceRestHeight;
			}
		}
		else if (feedbackFlags & c_placementFeedbackRaising) {
			m_pieceHeight += p_elapsed * g_pieceRiseRate;
			LegoFloat limit = g_pieceCommitHeight - (g_carPartHoverHeight + g_carPartHoverHeight);
			if (m_pieceHeight >= limit) {
				m_pieceAnimMs = 0;
				m_pieceHeight = limit;
			}
		}
	}
	else {
		m_pieceAnimMs = 2500;
		m_pieceHeight = m_pieceRestHeight;
	}
}

// FUNCTION: LEGORACERS 0x00478e90
void CarModelScreenBase::CarPartPlacement::StartPieceRaise(LegoS32 p_elapsed)
{
	m_pieceAnimMs = 2500 - p_elapsed;
	m_pieceAnimPhase =
		(m_pieceAnimPhase & ~(c_placementFeedbackLowering | c_placementFeedbackHold)) | c_placementFeedbackRaising;
}

// FUNCTION: LEGORACERS 0x00478ec0
void CarModelScreenBase::CarPartPlacement::StartPieceLower(LegoS32 p_elapsed)
{
	m_pieceAnimMs = 2500 - p_elapsed;
	m_pieceAnimPhase =
		(m_pieceAnimPhase & ~(c_placementFeedbackHold | c_placementFeedbackRaising)) | c_placementFeedbackLowering;
}

// FUNCTION: LEGORACERS 0x00478ef0
void CarModelScreenBase::CarPartPlacement::UpdateViewRotation(LegoU32 p_elapsed)
{
	if (m_viewAnimMs == 0) {
		return;
	}

	if (p_elapsed >= static_cast<LegoU32>(m_viewAnimMs)) {
		m_viewAnimMs = 0;
		m_animFlags &= ~c_flagRotatingAroundCar;
	}
	else {
		m_viewAnimMs -= p_elapsed;
	}

	LegoFloat scaledTime = static_cast<LegoFloat>(m_viewAnimMs);
	LegoFloat totalTime = static_cast<LegoFloat>(m_viewAnimRemainingMs);
	scaledTime /= totalTime;
	scaledTime *= 1.5707964f;
	scaledTime *= -162.97466f;
	LegoS32 index = (0xffffff00 - static_cast<LegoS32>(scaledTime)) & 0x3ff;
	LegoFloat interpolation = g_cosineTable[index];
	LegoFloat targetAngle = m_viewAngles[m_viewSlot];

	LegoFloat upperLimit = m_viewAngle;
	upperLimit += 1.5707964f;
	if (targetAngle > upperLimit) {
		targetAngle -= 6.2831855f;
	}
	else if (targetAngle < m_viewAngle - 1.5707964f) {
		targetAngle += 6.2831855f;
	}

	ApplyViewAngle(targetAngle + ((m_viewAngle - targetAngle) * interpolation));
}

// FUNCTION: LEGORACERS 0x00478fd0
void CarModelScreenBase::CarPartPlacement::UpdateViewPitch(LegoU32 p_elapsed)
{
	if (m_viewResetDelayMs == 0) {
		return;
	}

	if (p_elapsed >= static_cast<LegoU32>(m_viewResetDelayMs)) {
		m_viewResetDelayMs = 0;
		m_animFlags &= ~c_flagPitchChanging;
	}
	else {
		m_viewResetDelayMs -= p_elapsed;
	}

	LegoFloat scaledTime = static_cast<LegoFloat>(m_viewResetDelayMs);
	scaledTime *= 0.0033333334f;
	scaledTime *= 1.5707964f;
	scaledTime *= -162.97466f;
	LegoS32 index = (0xffffff00 - static_cast<LegoS32>(scaledTime)) & 0x3ff;
	LegoFloat interpolation = g_cosineTable[index];

	GolVec3 targetPosition;
	GetViewPosition(&targetPosition, m_pitchTarget);

	GolVec3 delta;
	delta.m_x = m_cameraEye.m_x - targetPosition.m_x;
	delta.m_y = m_cameraEye.m_y - targetPosition.m_y;

	GolVec3 lookAt;
	lookAt.m_x = m_piecePosition.m_x;
	lookAt.m_y = m_piecePosition.m_y;

	GolVec3 position;
	delta.m_z = m_cameraEye.m_z - targetPosition.m_z;
	position.m_x = targetPosition.m_x + (delta.m_x * interpolation);
	position.m_y = targetPosition.m_y + (delta.m_y * interpolation);
	position.m_z = targetPosition.m_z + (delta.m_z * interpolation);
	lookAt.m_z = m_piecePosition.m_z + 4.0f;
	m_sceneView->SetCameraLookAt(&position, &lookAt);
}

// FUNCTION: LEGORACERS 0x004790f0
void CarModelScreenBase::CarPartPlacement::UpdateCommitFeedback(LegoS32 p_elapsed)
{
	if (p_elapsed >= m_feedbackMs) {
		LegoPieceLibrary::PieceRecord* pieceRecord = m_placement.GetPieceRecord();
		LegoS32 x;
		LegoS32 y;
		LegoS32 rotation;
		m_placement.GetPlacement(&x, &y, &rotation);

		m_animFlags &= ~c_flagCommittingPart;
		m_feedbackMs = 0;
		m_carGroup.SetBoundsRadius(-1.0f);
		m_carGroup.UpdateBounds();

		m_context->m_carBuildModel.PlacePiece(
			pieceRecord,
			x,
			y,
			rotation,
			m_placement.GetColorRecordIndex(),
			m_context->m_partSet.GetSelectedEntry()->GetPieceType()
		);
		m_context->m_carBuildModel.UpdateOffset(TRUE);
		m_context->m_carBuildModel.RebuildModel(1, 127);
		m_screen->OnCarouselSettled(m_sceneView);

		if (m_context->m_carBuildModel.GetBuildStatus()) {
			m_screen->ShowPlacementError();
			m_context->m_carBuildModel.RemoveLastPiece();
			m_context->m_carBuildModel.UpdateOffset(TRUE);
			m_context->m_carBuildModel.RebuildModel(1, 127);
		}
		else {
			m_soundGroupBinding->PlaySoundByIndex(10);
		}
	}
	else {
		m_feedbackMs -= p_elapsed;
	}

	m_commitHeight -= p_elapsed * g_pieceBobRate;
	if (m_commitHeight < m_pieceRestHeight) {
		m_feedbackMs = 0;
		m_commitHeight = m_pieceRestHeight;
	}
}

// FUNCTION: LEGORACERS 0x00479250
void CarModelScreenBase::CarPartPlacement::UpdateResetAnimation(LegoS32 p_elapsed)
{
	if (p_elapsed >= m_feedbackMs) {
		LegoU32 flags = m_animFlags & ~c_flagResettingView;
		m_feedbackMs = 0;
		m_animFlags = flags;
		m_screen->OnCarouselSettled(m_sceneView);
	}
	else {
		m_feedbackMs -= p_elapsed;
	}

	m_commitHeight += p_elapsed * g_resetRiseRate;
	if (m_commitHeight > g_pieceCommitHeight) {
		m_feedbackMs = 0;
		m_commitHeight = g_pieceCommitHeight;
	}
}

// FUNCTION: LEGORACERS 0x004792d0
void CarModelScreenBase::CarPartPlacement::BeginResetAnimation()
{
	m_feedbackMs = 2000;
	m_overlayVisible = 0;
	m_animFlags |= 8;
	m_commitHeight = m_pieceRestHeight;
}

// FUNCTION: LEGORACERS 0x00479300
void CarModelScreenBase::CarPartPlacement::FocusCar()
{
	m_focusedPane = 2;
}

// FUNCTION: LEGORACERS 0x00479310
void CarModelScreenBase::CarPartPlacement::FocusPiece()
{
	m_focusedPane = 1;
}

// FUNCTION: LEGORACERS 0x00479320
void CarModelScreenBase::CarPartPlacement::ClearFocusPane()
{
	m_focusedPane = 0;
}

// FUNCTION: LEGORACERS 0x00479330
void CarModelScreenBase::CarPartPlacement::GetViewPosition(GolVec3* p_dest, LegoS32 p_index)
{
	m_carSizeBlend = (m_carGroup.GetBoundsRadius() - g_carPartCameraMinDistance) /
					 (g_carPartCameraMaxDistance - g_carPartCameraMinDistance);
	if (m_carSizeBlend > 1.0f) {
		m_carSizeBlend = 1.0f;
	}
	else if (m_carSizeBlend < 0.0f) {
		m_carSizeBlend = 0.0f;
	}

	LegoFloat value = g_carPartCameraMinPositions[p_index].m_x;
	value *= 1.0f - m_carSizeBlend;
	value += g_carPartCameraMaxPositions[p_index].m_x * m_carSizeBlend;
	p_dest->m_x = value;

	value = g_carPartCameraMinPositions[p_index].m_y;
	value *= 1.0f - m_carSizeBlend;
	value += g_carPartCameraMaxPositions[p_index].m_y * m_carSizeBlend;
	p_dest->m_y = value;

	value = g_carPartCameraMinPositions[p_index].m_z;
	value *= 1.0f - m_carSizeBlend;
	value += g_carPartCameraMaxPositions[p_index].m_z * m_carSizeBlend;
	p_dest->m_z = value;
}

// GLOBAL: LEGORACERS 0x004c7668
LegoFloat g_viewAngleStep = g_twoPiPlacement * 0.125f;
