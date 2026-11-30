#include "menu/runtime/cutsceneeventlink.h"

#include "camera/golcamera.h"
#include "golanimatedentity.h"
#include "golworldentity.h"
#include "menu/runtime/cutscenedefinition.h"
#include "menu/runtime/cutsceneplayer.h"

DECOMP_SIZE_ASSERT(CutsceneEventLink, 0x0c)

// FUNCTION: LEGORACERS 0x004a00b0 FOLDED
CutsceneEventLink::CutsceneEventLink()
{
	m_isStart = 0;
	m_event = NULL;
	m_next = NULL;
}

// FUNCTION: LEGORACERS 0x004a00c0
void CutsceneEventLink::Bind(undefined4 p_isStart, CutsceneEvent* p_event)
{
	m_isStart = p_isStart;
	m_event = p_event;
}

// FUNCTION: LEGORACERS 0x004a00d0
void CutsceneEventLink::Fire()
{
	if (m_isStart) {
		m_event->Start();
	}
	else {
		m_event->Stop();
	}
}

// FUNCTION: LEGORACERS 0x004a00f0
void CutsceneEventLink::Fire(CutsceneDefinition::Frame::CameraEvent* p_payload)
{
	GolWorldEntity* value = p_payload->GetCamera()->m_trackedEntity;
	if (value) {
		if (m_isStart) {
			m_event->StartOnJointed(value);
		}
		else {
			m_event->Stop();
		}
	}
	else {
		Fire();
	}
}

// FUNCTION: LEGORACERS 0x004a0120
void CutsceneEventLink::Fire(CutsceneDefinition::Frame::ModelEvent* p_payload)
{
	if (p_payload->GetModelRefType() == 2) {
		if (m_isStart) {
			m_event->StartOnJointed(p_payload->GetEntity());
		}
		else {
			m_event->Stop();
		}
	}
	else if (p_payload->GetModelRefType() == 3 || p_payload->GetModelRefType() == 1) {
		if (m_isStart) {
			m_event->StartOnModel(p_payload->GetEntity());
		}
		else {
			m_event->Stop();
		}
	}
	else {
		if (m_isStart) {
			m_event->StartOnBsp(p_payload->GetEntity());
		}
		else {
			m_event->Stop();
		}
	}
}

// FUNCTION: LEGORACERS 0x004a0180
void CutsceneEventLink::Fire(CutsceneDefinition::Frame::TransformEvent* p_payload)
{
	GolVec3 vector0 = p_payload->GetPosition();
	GolVec3 vector1 = p_payload->GetDirection();
	GolVec3 vector2 = p_payload->GetUp();

	if (m_isStart) {
		m_event->StartAt(&vector0, &vector1, &vector2);
	}
	else {
		m_event->Stop();
	}
}

// FUNCTION: LEGORACERS 0x004a0200
void CutsceneEventLink::Fire(void*)
{
	Fire();
}
