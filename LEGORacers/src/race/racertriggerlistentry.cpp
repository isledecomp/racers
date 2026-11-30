#include "decomp.h"
#include "golbinparser.h"
#include "golboundedentity.h"
#include "golerror.h"
#include "race/powerups/racepowerupmanager.h"
#include "race/raceconstants.h"
#include "race/raceeventtable.h"
#include "race/racercollisionworlds.h"
#include "race/racertriggerlist.h"
#include "world/golworlddatabase.h"

#include <string.h>

DECOMP_SIZE_ASSERT(RacerTriggerList::Entry, 0x58)
DECOMP_SIZE_ASSERT(RacerTriggerList::EntryParams, 0x3c)

// FUNCTION: LEGORACERS 0x00463ae0
RacerTriggerList::Entry::Entry()
{
	m_insideMask = 0;
	m_previousInsideMask = 0;
	m_raceState = NULL;
	m_powerupManager = 0;
	m_collisionWorlds = 0;
	m_collisionWorldIndex = 0;
	m_lapNumber = 0;
}

// FUNCTION: LEGORACERS 0x00463b10
RacerTriggerList::Entry::~Entry()
{
	Destroy();
}

// FUNCTION: LEGORACERS 0x00463b60
void RacerTriggerList::Entry::Initialize(const EntryParams* p_params)
{
	CallBaseInitialize(p_params);
	m_raceState = p_params->m_raceState;
	m_powerupManager = p_params->m_powerupManager;
	m_collisionWorlds = p_params->m_collisionWorlds;
	m_collisionWorldIndex = p_params->m_collisionWorldIndex;
	m_lapNumber = p_params->m_lapNumber;

	if (p_params->m_triggerOnProjectiles) {
		m_flags |= c_triggerOnProjectiles;
	}

	if (p_params->m_hasCollisionWorld) {
		m_flags |= c_activatesCollisionWorld;
	}

	if (p_params->m_hasLapNumber) {
		m_flags |= c_lapGated;
	}
}

// FUNCTION: LEGORACERS 0x00463bd0
void RacerTriggerList::Entry::Destroy()
{
	CallBaseDestroy();
	m_insideMask = 0;
	m_previousInsideMask = 0;
	m_eventTable = 0;
	m_raceState = NULL;
	m_powerupManager = 0;
	m_collisionWorldIndex = 0;
	m_lapNumber = 0;
}

// FUNCTION: LEGORACERS 0x00463c00
void RacerTriggerList::Entry::Update(LegoU32 p_elapsedMs)
{
	CallBaseUpdate(p_elapsedMs);
	if (m_eventId != -1 && m_previousInsideMask) {
		LegoU32 bit = 1;
		LegoU32 racerIndex;
		for (racerIndex = 0; racerIndex < 6; racerIndex++) {
			if ((bit & m_previousInsideMask) && !(bit & m_insideMask)) {
				m_eventTable->EndEventsForRacer(m_eventId, m_raceState->GetRacer(racerIndex));
			}

			bit <<= 1;
		}
	}

	m_previousInsideMask = m_insideMask;
	m_insideMask = 0;
}

// FUNCTION: LEGORACERS 0x00463c70
void RacerTriggerList::Entry::OnEvent(LegoEventQueue::CallbackData* p_data)
{
	Racer* racer = NULL;
	if (p_data->m_type == LegoEventQueue::Descriptor::c_typeProximity) {
		if (!m_powerupManager->IsProjectileEntity(static_cast<GolWorldEntity*>(p_data->m_data))) {
			return;
		}
	}
	else if (p_data->m_type == LegoEventQueue::Descriptor::c_typeRacerTrigger) {
		racer = static_cast<Racer*>(p_data->m_data);
		if ((m_flags & c_lapGated) && racer->m_lapsCompleted != m_lapNumber) {
			return;
		}

		if (m_flags & c_activatesCollisionWorld) {
			m_collisionWorlds->ActivateWorld(racer, m_collisionWorldIndex);
		}
	}

	CallBaseOnEvent(p_data);
	if (racer) {
		LegoU32 bit = 1 << racer->m_materialIndex;
		LegoU32 previousFlags = m_previousInsideMask;
		m_insideMask |= bit;
		if (!(previousFlags & bit) && m_eventId != -1) {
			m_eventTable->StartEventsForRacer(m_eventId, racer);
		}
	}
}

// FUNCTION: LEGORACERS 0x00463d10
void RacerTriggerList::Entry::Reset()
{
	CallBaseReset();
	m_insideMask = 0;
	m_previousInsideMask = 0;
}
