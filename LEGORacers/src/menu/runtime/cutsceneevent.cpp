#include "menu/runtime/cutsceneevent.h"

#include "core/gol.h"
#include "golanimatedentity.h"
#include "golerror.h"
#include "golfileparser.h"
#include "golmodelbase.h"
#include "golscenenode.h"
#include "golworldentity.h"
#include "menu/runtime/cutscenedefinition.h"
#include "menu/runtime/cutsceneplayer.h"
#include "race/raceconstants.h"

DECOMP_SIZE_ASSERT(CutsceneEvent, 0x14)

// FUNCTION: LEGORACERS 0x0049fd70
CutsceneEvent::CutsceneEvent()
{
	Reset();
}

// FUNCTION: LEGORACERS 0x0049fdb0
CutsceneEvent::~CutsceneEvent()
{
	// empty
}

// FUNCTION: LEGORACERS 0x0049fdc0
void CutsceneEvent::Reset()
{
	m_parsedEntity = 0;
	m_entity = 0;
	m_animatedEntity = 0;
	m_disabled = 0;
}

// FUNCTION: LEGORACERS 0x0049fdd0
void CutsceneEvent::StartAt(const GolVec3*, const GolVec3*, const GolVec3*)
{
	if (m_disabled == 0) {
		Start();
	}
}

// FUNCTION: LEGORACERS 0x0049fde0
void CutsceneEvent::StartOnBsp(GolWorldEntity*)
{
	if (m_disabled == 0) {
		Start();
	}
}

// FUNCTION: LEGORACERS 0x0049fdf0
void CutsceneEvent::StartOnModel(GolWorldEntity* p_entity)
{
	if (m_disabled == 0) {
		StartOnBsp(p_entity);
	}
}

// FUNCTION: LEGORACERS 0x0049fe10
void CutsceneEvent::StartOnJointed(GolWorldEntity* p_entity)
{
	if (m_disabled == 0) {
		StartOnModel(p_entity);
	}
}

// FUNCTION: LEGORACERS 0x0049fe30
void CutsceneEvent::GetJointPosition(undefined4 p_jointIndex, GolVec3* p_position)
{
	m_animatedEntity->ApplyPartAnimation(0);
	GolSceneNode* sceneNode = m_animatedEntity->GetSceneNode(0);

	GolVec3 jointPoint;
	GolVec3 modelPoint;
	jointPoint.m_x = 0.0f;
	jointPoint.m_y = 0.0f;
	jointPoint.m_z = 0.0f;

	sceneNode->TransformPointToWorld(p_jointIndex, &jointPoint, &modelPoint);

	LegoFloat scale = m_animatedEntity->GetModel(0)->GetScale() * m_animatedEntity->GetScale();
	modelPoint.m_x *= scale;
	modelPoint.m_y *= scale;
	modelPoint.m_z *= scale;
	m_animatedEntity->LocalToWorld(modelPoint, p_position);
}

// FUNCTION: LEGORACERS 0x0049fec0
void CutsceneEvent::GetJointAxes(undefined4 p_jointIndex, GolVec3* p_direction, GolVec3* p_up)
{
	m_animatedEntity->ApplyPartAnimation(0);
	GolSceneNode* sceneNode = m_animatedEntity->GetSceneNode(0);

	GolVec3 jointAxis;
	GolVec3 modelAxis;
	jointAxis.m_x = 1.0f;
	jointAxis.m_y = 0.0f;
	jointAxis.m_z = 0.0f;

	sceneNode->TransformVectorToWorld(p_jointIndex, &jointAxis, &modelAxis);
	m_animatedEntity->RotateToWorld(modelAxis, p_direction);

	jointAxis.m_x = 0.0f;
	jointAxis.m_y = 0.0f;
	jointAxis.m_z = 1.0f;
	sceneNode->TransformVectorToWorld(p_jointIndex, &jointAxis, &modelAxis);
	m_animatedEntity->RotateToWorld(modelAxis, p_up);
}

// FUNCTION: LEGORACERS 0x0049ff70
void CutsceneEvent::ParseCommonToken(
	GolFileParser* p_parser,
	CutscenePlayer* p_owner,
	GolFileParser::ParserTokenType p_token
)
{
	GolName name;
	LegoChar text[64];
	::strncpy(name, p_parser->ReadStringWithMaxLength(sizeof(GolName)), sizeof(GolName));

	switch (p_token) {
	case CutscenePlayer::CebTxtParser::e_jointedEntityName:
		m_parsedEntity = m_entity = m_animatedEntity =
			static_cast<GolAnimatedEntity*>(p_owner->FindJointedEntity(name));
		if (m_parsedEntity) {
			return;
		}
		::strncpy(text, name, sizeof(GolName));
		text[sizeof(GolName)] = '\0';
		::strcat(text, ": unable to find jointed model");
		GOL_FATALERROR_MESSAGE(text);
		break;
	case CutscenePlayer::CebTxtParser::e_modelEntityName:
		m_parsedEntity = m_entity = p_owner->FindModelEntity(name);
		if (m_parsedEntity) {
			return;
		}
		::strncpy(text, name, sizeof(GolName));
		text[sizeof(GolName)] = '\0';
		::strcat(text, ": unable to find model");
		GOL_FATALERROR_MESSAGE(text);
		break;
	case CutscenePlayer::CebTxtParser::e_bspEntityName:
		m_parsedEntity = m_entity = p_owner->FindBspEntity(name);
		if (m_parsedEntity) {
			return;
		}
		::strncpy(text, name, sizeof(GolName));
		text[sizeof(GolName)] = '\0';
		::strcat(text, ": unable to find bsp model");
		GOL_FATALERROR_MESSAGE(text);
		break;
	default:
		p_parser->HandleUnexpectedToken(GolFileParser::e_syntaxerror);
		break;
	}
}

// FUNCTION: LEGORACERS 0x004164c0 FOLDED
void CutsceneEvent::Start()
{
}

// FUNCTION: LEGORACERS 0x004164c0 FOLDED
void CutsceneEvent::Stop()
{
}
