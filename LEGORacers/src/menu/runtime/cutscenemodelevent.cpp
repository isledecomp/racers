#include "camera/golcamera.h"
#include "core/gol.h"
#include "golanimatedentity.h"
#include "golbinparser.h"
#include "golcamerabase.h"
#include "golcollidableentity.h"
#include "golerror.h"
#include "golfileparser.h"
#include "golmodelbase.h"
#include "golmodelentity.h"
#include "golworldentity.h"
#include "mabmaterialanimation.h"
#include "mabmaterialtrack.h"
#include "menu/runtime/cutscenedefinition.h"
#include "render/gold3drenderdevice.h"
#include "util/cutsceneeventsink.h"
#include "world/golworlddatabase.h"

#include <stdlib.h>
#include <string.h>

DECOMP_SIZE_ASSERT(CutsceneDefinition, 0x2c)
DECOMP_SIZE_ASSERT(CutsceneDefinition::CdbTxtParser, 0x1fc)
DECOMP_SIZE_ASSERT(CutsceneDefinition::Frame, 0xb8)
DECOMP_SIZE_ASSERT(CutsceneDefinition::Frame::Event, 0x20)
DECOMP_SIZE_ASSERT(CutsceneDefinition::Frame::ModelEvent, 0x68)
DECOMP_SIZE_ASSERT(CutsceneDefinition::Frame::ModelEvent::ModelIndexRef, 0x08)
DECOMP_SIZE_ASSERT(CutsceneDefinition::Frame::ModelEvent::ModelRef, 0x08)
DECOMP_SIZE_ASSERT(CutsceneDefinition::Frame::ModelEvent::Animation, 0x1c)
DECOMP_SIZE_ASSERT(CutsceneDefinition::Frame::CameraEvent, 0x34)
DECOMP_SIZE_ASSERT(CutsceneDefinition::Frame::AmbientLightEvent, 0x38)
DECOMP_SIZE_ASSERT(CutsceneDefinition::Frame::DirectionalLightEvent, 0x44)
DECOMP_SIZE_ASSERT(CutsceneDefinition::Frame::TransformEvent, 0x44)

// FUNCTION: LEGORACERS 0x00404920
CutsceneDefinition::Frame::ModelEvent::ModelEvent()
{
	Reset();
}

// FUNCTION: LEGORACERS 0x00404970
CutsceneDefinition::Frame::ModelEvent::~ModelEvent()
{
	Destroy();
}

// FUNCTION: LEGORACERS 0x004049c0
LegoU32 CutsceneDefinition::Frame::ModelEvent::Reset()
{
	LegoU32 result = 0;

	m_modelRef.m_name[0] = '\0';
	m_modelRefType = c_modelRefNone;
	m_modelRef.m_indexedRef.m_resourceIndex = 0;
	m_modelRef.m_indexedRef.m_modelIndex = 0;
	m_definition = NULL;
	m_entity = NULL;
	m_location.m_x = 0.0f;
	m_location.m_y = 0.0f;
	m_location.m_z = 0.0f;
	m_direction.m_x = 1.0f;
	m_direction.m_y = 0.0f;
	m_direction.m_z = 0.0f;
	m_up.m_x = 0.0f;
	m_up.m_y = 0.0f;
	m_up.m_z = 1.0f;
	m_animationIndex = -1;
	m_animationCount = 0;
	m_animations = NULL;
	m_transparent = 0;

	return result;
}

// FUNCTION: LEGORACERS 0x00404a10
void CutsceneDefinition::Frame::ModelEvent::Parse(CutsceneDefinition* p_parent, GolFileParser* p_parser)
{
	LegoU32 duration = 0;
	m_definition = p_parent;

	p_parser->AssertNextTokenIs(static_cast<GolFileParser::ParserTokenType>(CutsceneDefinition::c_tokenModelBlock));
	::strncpy(m_name, p_parser->ReadStringWithMaxLength(8), sizeof(m_name));
	p_parser->ReadLeftCurly();

	GolFileParser::ParserTokenType token;
	while ((token = p_parser->GetNextToken()) != GolFileParser::e_rightCurly) {
		switch (token) {
		case CutsceneDefinition::c_tokenStaticModelName:
			::strncpy(m_modelRef.m_name, p_parser->ReadStringWithMaxLength(8), sizeof(m_modelRef.m_name));
			m_modelRefType = c_modelRefStaticModel;
			break;
		case CutsceneDefinition::c_tokenJointedModelName:
			::strncpy(m_modelRef.m_name, p_parser->ReadStringWithMaxLength(8), sizeof(m_modelRef.m_name));
			m_modelRefType = c_modelRefJointedModel;
			break;
		case CutsceneDefinition::c_tokenBspModelName:
			::strncpy(m_modelRef.m_name, p_parser->ReadStringWithMaxLength(8), sizeof(m_modelRef.m_name));
			m_modelRefType = c_modelRefBspModel;
			break;
		case CutsceneDefinition::c_tokenIndexedModelRef:
			m_modelRef.m_indexedRef.m_resourceIndex = p_parser->ReadInteger();
			m_modelRef.m_indexedRef.m_modelIndex = p_parser->ReadInteger();
			m_modelRefType = c_modelRefIndexedModel;
			break;
		case CutsceneDefinition::c_tokenStartFrame:
			m_startFrame = p_parser->ReadInteger();
			break;
		case CutsceneDefinition::c_tokenDuration:
			duration = p_parser->ReadInteger();
			break;
		case CutsceneDefinition::c_tokenAnimationSequence:
			m_animationIndex = p_parser->ReadInteger();
			break;

		case CutsceneDefinition::c_tokenMaterialAnimationRefs: {
			m_animationCount = p_parser->ReadBracketedCountAndLeftCurly();
			if (!m_animationCount) {
				p_parser->HandleUnexpectedToken(GolFileParser::e_int);
			}

			m_animations = new Animation[m_animationCount];
			if (!m_animations) {
				GOL_FATALERROR(c_golErrorOutOfMemory);
			}

			for (LegoU32 i = 0; i < m_animationCount; i++) {
				m_animations[i].m_resourceIndex = p_parser->ReadInteger();
				m_animations[i].m_animationIndex = p_parser->ReadInteger();
				m_animations[i].m_itemIndex = p_parser->ReadInteger();
				m_animations[i].m_startParam0x14 = p_parser->ReadInteger();
				m_animations[i].m_materialTableIndex = p_parser->ReadInteger();
			}

			p_parser->ReadRightCurly();
			break;
		}
		case CutsceneDefinition::c_tokenLocation:
			m_location.m_x = p_parser->ReadFloat();
			m_location.m_y = p_parser->ReadFloat();
			m_location.m_z = p_parser->ReadFloat();
			break;
		case CutsceneDefinition::c_tokenOrientation:
			m_direction.m_x = p_parser->ReadFloat();
			m_direction.m_y = p_parser->ReadFloat();
			m_direction.m_z = p_parser->ReadFloat();
			m_up.m_x = p_parser->ReadFloat();
			m_up.m_y = p_parser->ReadFloat();
			m_up.m_z = p_parser->ReadFloat();
			break;
		default:
			break;
		}
	}

	m_endFrame = m_startFrame + duration;
}

// FUNCTION: LEGORACERS 0x00404c90
void CutsceneDefinition::Frame::ModelEvent::ResolveEntity()
{
	if (!m_entity) {
		LegoChar message[64];

		switch (m_modelRefType) {
		case c_modelRefStaticModel:
			m_entity = m_definition->FindModelEntity(m_modelRef.m_name);
			if (!m_entity) {
				::strncpy(message, m_modelRef.m_name, sizeof(m_modelRef.m_name));
				message[8] = '\0';
				::strcat(message, ": Unable to find model");
				GOL_FATALERROR_MESSAGE(message);
			}
			break;
		case c_modelRefJointedModel:
			m_entity = m_definition->FindJointedEntity(m_modelRef.m_name);
			if (!m_entity) {
				::strncpy(message, m_modelRef.m_name, sizeof(m_modelRef.m_name));
				message[8] = '\0';
				::strcat(message, ": Unable to find jointed model");
				GOL_FATALERROR_MESSAGE(message);
			}
			break;
		case c_modelRefBspModel:
			m_entity = m_definition->FindBspEntity(m_modelRef.m_name);
			if (!m_entity) {
				::strncpy(message, m_modelRef.m_name, sizeof(m_modelRef.m_name));
				message[8] = '\0';
				::strcat(message, ": Unable to find bsp model");
				GOL_FATALERROR_MESSAGE(message);
			}
			break;
		case c_modelRefIndexedModel:
			m_entity = m_definition->GetIndexedEntity(
				m_modelRef.m_indexedRef.m_resourceIndex,
				m_modelRef.m_indexedRef.m_modelIndex
			);
			break;
		default:
			return;
		}
	}

	if (m_animationCount && (m_modelRefType == c_modelRefJointedModel || m_modelRefType == c_modelRefStaticModel ||
							 m_modelRefType == c_modelRefBspModel)) {
		Animation* animation = m_animations;
		Animation* end = animation + m_animationCount;

		for (; animation < end; animation++) {
			animation->m_materialAnimation =
				m_definition->GetMaterialAnimation(animation->m_resourceIndex, animation->m_animationIndex);
			animation->m_item = m_definition->GetMaterialAnimationItem(
				animation->m_resourceIndex,
				animation->m_animationIndex,
				animation->m_itemIndex
			);
		}
	}
}

// FUNCTION: LEGORACERS 0x00404e80
void CutsceneDefinition::Frame::ModelEvent::Destroy()
{
	if (m_animations) {
		delete[] m_animations;
	}

	Reset();
}

// FUNCTION: LEGORACERS 0x00404ea0
void CutsceneDefinition::Frame::ModelEvent::Update(undefined4 p_elapsedMs)
{
	if (m_active) {
		m_entity->Update(p_elapsedMs);

		for (LegoU32 i = 0; i < m_animationCount; i++) {
			m_animations[i].m_item->Update(
				p_elapsedMs,
				m_animations[i].m_materialAnimation->GetFrames(),
				m_animations[i].m_materialAnimation->GetFrameCount()
			);
		}
	}
}

// FUNCTION: LEGORACERS 0x00404f00
void CutsceneDefinition::Frame::ModelEvent::Draw(GolD3DRenderDevice* p_renderer)
{
	if (m_active && !m_transparent) {
		m_entity->Draw(*p_renderer);
	}
}

// FUNCTION: LEGORACERS 0x00404f20
void CutsceneDefinition::Frame::ModelEvent::DrawTransparent(GolD3DRenderDevice* p_renderer)
{
	if (m_active && m_transparent) {
		m_entity->Draw(*p_renderer);
	}
}

// FUNCTION: LEGORACERS 0x00404f40
void CutsceneDefinition::Frame::ModelEvent::Begin(Frame* p_frame, CutsceneEventSink* p_event)
{
	if (m_entity) {
		m_transparent = m_entity->GetKind();
		m_entity->SetPosition(m_location);
		m_entity->SetDirectionUp(m_direction, m_up);

		if (m_animationCount && (m_modelRefType == c_modelRefJointedModel || m_modelRefType == c_modelRefStaticModel ||
								 m_modelRefType == c_modelRefBspModel)) {
			Animation* animation = m_animations;
			Animation* end = animation + m_animationCount;

			for (; animation < end; animation++) {
				MaterialTable* materialTarget =
					static_cast<GolModelEntity*>(m_entity)->GetMaterialTable(animation->m_materialTableIndex);
				if (materialTarget == NULL) {
					materialTarget = static_cast<GolModelEntity*>(m_entity)
										 ->GetModel(animation->m_materialTableIndex)
										 ->GetMaterialTable();
				}

				animation->m_item->Assign(materialTarget, animation->m_startParam0x14, TRUE);
			}
		}

		if (m_modelRefType == c_modelRefJointedModel && m_animationIndex >= 0) {
			static_cast<GolAnimatedEntity*>(m_entity)->PlayPart(m_animationIndex);
			static_cast<GolAnimatedEntity*>(m_entity)->SetPartAnimationEnabled(TRUE);
		}

		Event::Begin(p_frame, p_event);
		if (p_event) {
			p_event->OnModelStarted(p_frame, m_name, this);
		}
	}
}

// FUNCTION: LEGORACERS 0x00405020
void CutsceneDefinition::Frame::ModelEvent::End(Frame* p_frame, CutsceneEventSink* p_event)
{
	if (m_entity) {
		if (m_modelRefType == c_modelRefJointedModel && m_animationIndex >= 0) {
			static_cast<GolAnimatedEntity*>(m_entity)->SetPartAnimationEnabled(FALSE);
		}

		Event::End(p_frame, p_event);
		if (p_event) {
			p_event->OnModelEnded(p_frame, m_name, this);
		}
	}
}

// FUNCTION: LEGORACERS 0x00405070
CutsceneDefinition::Frame::CameraEvent::CameraEvent()
{
	m_camera = NULL;
	m_cameraName[0] = '\0';
	m_definition = NULL;
	m_animationIndex = -1;
}

// FUNCTION: LEGORACERS 0x004050a0
LegoU32 CutsceneDefinition::Frame::CameraEvent::Parse(CutsceneDefinition* p_parent, GolFileParser* p_parser)
{
	LegoU32 duration = 0;
	m_definition = p_parent;

	p_parser->AssertNextTokenIs(static_cast<GolFileParser::ParserTokenType>(CutsceneDefinition::c_tokenCameraBlock));
	::strncpy(m_name, p_parser->ReadStringWithMaxLength(8), sizeof(m_name));
	p_parser->ReadLeftCurly();

	GolFileParser::ParserTokenType token;
	while ((token = p_parser->GetNextToken()) != GolFileParser::e_rightCurly) {
		switch (token) {
		case CutsceneDefinition::c_tokenCameraName:
			::strncpy(m_cameraName, p_parser->ReadStringWithMaxLength(8), sizeof(m_cameraName));
			break;
		case CutsceneDefinition::c_tokenStartFrame:
			m_startFrame = p_parser->ReadInteger();
			break;
		case CutsceneDefinition::c_tokenDuration:
			duration = p_parser->ReadInteger();
			break;
		case CutsceneDefinition::c_tokenAnimationSequence:
			m_animationIndex = p_parser->ReadInteger();
			break;
		default:
			break;
		}
	}

	m_endFrame = duration + m_startFrame;
	return m_endFrame;
}

// FUNCTION: LEGORACERS 0x00405160
void CutsceneDefinition::Frame::CameraEvent::Begin(Frame* p_frame, CutsceneEventSink* p_event)
{
	if (m_definition) {
		if (!m_camera) {
			m_camera = m_definition->FindCamera(m_cameraName);
			if (!m_camera) {
				LegoChar message[64];
				::strncpy(message, m_cameraName, sizeof(m_cameraName));
				message[8] = '\0';
				::strcat(message, ": Unable to find named camera");
				GOL_FATALERROR_MESSAGE(message);
			}
		}

		p_frame->PushCamera(m_camera);
		if (m_animationIndex >= 0 && m_camera->m_trackedEntity) {
			m_camera->m_trackedEntity->PlayPart(m_animationIndex);
		}

		Event::Begin(p_frame, p_event);
		if (p_event) {
			p_event->OnCameraStarted(p_frame, m_name, this);
		}
	}
}

// FUNCTION: LEGORACERS 0x00405230
void CutsceneDefinition::Frame::CameraEvent::End(Frame* p_frame, CutsceneEventSink* p_event)
{
	if (m_camera) {
		p_frame->RemoveCamera(m_camera);
		Event::End(p_frame, p_event);
		if (p_event) {
			p_event->OnCameraEnded(p_frame, m_name, this);
		}
	}
}

// FUNCTION: LEGORACERS 0x00405270
void CutsceneDefinition::Frame::CameraEvent::Update(undefined4)
{
	m_camera->UpdateFromTrackedEntity();
}

// FUNCTION: LEGORACERS 0x00405280
LegoU32 CutsceneDefinition::Frame::DirectionalLightEvent::Parse(GolFileParser* p_parser)
{
	LegoU32 duration = 0;
	m_frame = NULL;
	m_blinkOnMs = 0;
	m_blinkOffMs = 0;
	m_blinkTimerMs = 0;
	m_blinkFlags = 0;

	p_parser->AssertNextTokenIs(
		static_cast<GolFileParser::ParserTokenType>(CutsceneDefinition::c_tokenDirectionalLightBlock)
	);
	::strncpy(m_name, p_parser->ReadStringWithMaxLength(8), sizeof(m_name));
	p_parser->ReadLeftCurly();

	GolFileParser::ParserTokenType token;
	while ((token = p_parser->GetNextToken()) != GolFileParser::e_rightCurly) {
		switch (token) {
		case CutsceneDefinition::c_tokenStartFrame:
			m_startFrame = p_parser->ReadInteger();
			break;
		case CutsceneDefinition::c_tokenDuration:
			duration = p_parser->ReadInteger();
			break;
		case CutsceneDefinition::c_tokenLightColor: {
			ColorRGBA color;
			color.m_red = static_cast<LegoU8>(p_parser->ReadInteger());
			color.m_grn = static_cast<LegoU8>(p_parser->ReadInteger());
			color.m_blu = static_cast<LegoU8>(p_parser->ReadInteger());
			color.m_alp = 0xff;
			m_light.SetColor(color);
			break;
		}
		case CutsceneDefinition::c_tokenLightDirection: {
			GolVec3 direction;
			direction.m_x = p_parser->ReadFloat();
			direction.m_y = p_parser->ReadFloat();
			direction.m_z = p_parser->ReadFloat();
			m_light.SetDirection(direction);
			break;
		}
		case CutsceneDefinition::c_tokenBlinkTiming:
			m_blinkOnMs = static_cast<LegoU32>(static_cast<LegoFloat>(p_parser->ReadInteger()) * 33.333328f);
			m_blinkOffMs = static_cast<LegoU32>(static_cast<LegoFloat>(p_parser->ReadInteger()) * 33.333328f);
			m_blinkFlags |= 1;
			break;
		default:
			break;
		}
	}

	LegoU32 end = m_startFrame;
	end += duration;
	m_endFrame = end;
	return m_endFrame;
}

// FUNCTION: LEGORACERS 0x00405410
void CutsceneDefinition::Frame::DirectionalLightEvent::Begin(Frame* p_frame, CutsceneEventSink* p_event)
{
	m_blinkTimerMs = m_blinkOnMs;
	m_blinkFlags |= 2;
	p_frame->AddLight(&m_light);

	Event::Begin(p_frame, p_event);
	if (p_event) {
		p_event->OnDirectionalLightStarted(p_frame, m_name, this);
	}

	m_frame = p_frame;
}

// FUNCTION: LEGORACERS 0x00405460
void CutsceneDefinition::Frame::DirectionalLightEvent::End(Frame* p_frame, CutsceneEventSink* p_event)
{
	p_frame->RemoveLight(&m_light);
	Event::End(p_frame, p_event);
	if (p_event) {
		p_event->OnDirectionalLightEnded(p_frame, m_name, this);
	}

	m_frame = NULL;
}

// FUNCTION: LEGORACERS 0x004054a0
void CutsceneDefinition::Frame::DirectionalLightEvent::Update(undefined4 p_elapsedMs)
{
	LegoU32 elapsedMs = p_elapsedMs;

	if (m_blinkFlags & 1) {
		if (elapsedMs > m_blinkTimerMs) {
			if (m_blinkFlags & 2) {
				m_blinkFlags &= ~2;
				m_blinkTimerMs = m_blinkOffMs;
				m_frame->RemoveLight(&m_light);
			}
			else {
				m_blinkTimerMs = m_blinkOnMs;
				m_blinkFlags |= 2;
				m_frame->AddLight(&m_light);
			}
		}
		else {
			m_blinkTimerMs -= elapsedMs;
		}
	}

	Event::Update(elapsedMs);
}

// FUNCTION: LEGORACERS 0x00405520
CutsceneDefinition::Frame::Event::Event()
{
	Reset();
}

// FUNCTION: LEGORACERS 0x00405560
CutsceneDefinition::Frame::Event::~Event()
{
	Reset();
}

// FUNCTION: LEGORACERS 0x00405570
void CutsceneDefinition::Frame::Event::Reset()
{
	m_name[0] = '\0';
	m_startFrame = 0;
	m_endFrame = 0;
	m_prev = NULL;
	m_next = NULL;
	m_active = 0;
}

// FUNCTION: LEGORACERS 0x004513d0 FOLDED
void CutsceneDefinition::Frame::Event::Update(undefined4)
{
}

// FUNCTION: LEGORACERS 0x004513d0 FOLDED
void CutsceneDefinition::Frame::Event::Draw(GolD3DRenderDevice*)
{
}

// FUNCTION: LEGORACERS 0x004513d0 FOLDED
void CutsceneDefinition::Frame::Event::DrawTransparent(GolD3DRenderDevice*)
{
}

// FUNCTION: LEGORACERS 0x00405590
void CutsceneDefinition::Frame::Event::Begin(Frame* p_frame, CutsceneEventSink* p_event)
{
	m_active = 1;
	if (p_event) {
		p_event->OnEventStarted(p_frame, m_name, this);
	}
}

// FUNCTION: LEGORACERS 0x004055c0
void CutsceneDefinition::Frame::Event::End(Frame* p_frame, CutsceneEventSink* p_event)
{
	m_active = 0;
	if (p_event) {
		p_event->OnEventEnded(p_frame, m_name, this);
	}
}

// FUNCTION: LEGORACERS 0x004055f0
LegoS32 __cdecl CompareEventStart(const void* p_left, const void* p_right)
{
	CutsceneDefinition::Frame::Event* left = *static_cast<CutsceneDefinition::Frame::Event* const*>(p_left);
	CutsceneDefinition::Frame::Event* right = *static_cast<CutsceneDefinition::Frame::Event* const*>(p_right);

	if (left->m_startFrame > right->m_startFrame) {
		return 1;
	}

	if (left->m_startFrame < right->m_startFrame) {
		return -1;
	}

	return 0;
}

// FUNCTION: LEGORACERS 0x00405610
LegoS32 __cdecl CompareEventEnd(const void* p_left, const void* p_right)
{
	CutsceneDefinition::Frame::Event* left = *static_cast<CutsceneDefinition::Frame::Event* const*>(p_left);
	CutsceneDefinition::Frame::Event* right = *static_cast<CutsceneDefinition::Frame::Event* const*>(p_right);

	if (left->m_endFrame > right->m_endFrame) {
		return 1;
	}

	if (left->m_endFrame < right->m_endFrame) {
		return -1;
	}

	return 0;
}
