#include "race/racertriggerlist.h"

#include "decomp.h"
#include "golbinparser.h"
#include "golboundedentity.h"
#include "golerror.h"
#include "race/powerups/racepowerupmanager.h"
#include "race/raceconstants.h"
#include "race/raceeventtable.h"
#include "race/racercollisionworlds.h"
#include "world/golworlddatabase.h"

#include <string.h>

DECOMP_SIZE_ASSERT(RacerTriggerList, 0x18)

// FUNCTION: LEGORACERS 0x00463d30
RacerTriggerList::RacerTriggerList()
{
	m_racerEntries = NULL;
}

// FUNCTION: LEGORACERS 0x00463d70
RacerTriggerList::~RacerTriggerList()
{
	Destroy();
}

// FUNCTION: LEGORACERS 0x00463dc0
void RacerTriggerList::Load(
	RaceState* p_raceState,
	RaceEventTable* p_eventTable,
	RacePowerupManager* p_powerupManager,
	GolWorldDatabase* p_worldDatabase,
	RacerCollisionWorlds* p_collisionWorlds,
	const LegoChar* p_name,
	LegoBool32 p_binary,
	LegoBool32 p_mirror
)
{
	if (m_eventQueue) {
		Destroy();
	}

	m_eventQueue = p_raceState->GetEventQueue();
	m_eventTable = p_eventTable;

	EntryParams params;
	GolFileParser* parser = CreateParser(p_name, p_binary);
	if (parser) {
		m_racerEntries = new Entry[m_count];
		if (m_racerEntries == NULL) {
			GOL_FATALERROR(c_golErrorOutOfMemory);
		}

		for (LegoU32 i = 0; i < m_count; i++) {
			parser->AssertNextTokenIs(static_cast<GolFileParser::ParserTokenType>(RacerTriggerList::e_triggers));
			parser->ReadLeftCurly();

			params.m_eventTable = m_eventTable;
			params.m_position.m_x = 0.0f;
			params.m_position.m_y = 0.0f;
			params.m_position.m_z = 0.0f;
			params.m_radius = 0.0f;
			params.m_eventId = 0;
			params.m_mirror = FALSE;
			params.m_raceState = p_raceState;
			params.m_powerupManager = p_powerupManager;
			params.m_collisionWorlds = p_collisionWorlds;
			params.m_triggerOnProjectiles = FALSE;
			params.m_hasCollisionWorld = FALSE;
			params.m_hasLapNumber = FALSE;
			params.m_lapNumber = 0;
			params.m_collisionWorldIndex = 0;

			GolFileParser::ParserTokenType token = parser->GetNextToken();
			while (token != GolFileParser::e_rightCurly) {
				switch (token) {
				case RacerTriggerList::e_projectiles:
					params.m_triggerOnProjectiles = TRUE;
					break;
				case RacerTriggerList::e_entity: {
					LegoChar name[8];
					strncpy(name, parser->ReadStringWithMaxLength(sizeof(name)), sizeof(name));

					GolBoundedEntity* entry = p_worldDatabase->FindBoundedEntity(name);

					params.m_collisionWorldIndex = p_worldDatabase->GetBoundedEntityCount();
					for (LegoU32 j = 0; j < params.m_collisionWorldIndex; j++) {
						if (&p_worldDatabase->GetBoundedEntities()[j] == entry) {
							params.m_collisionWorldIndex = j;
						}
					}

					params.m_hasCollisionWorld = TRUE;
					break;
				}
				case RacerTriggerList::e_lap:
					params.m_lapNumber = parser->ReadInteger();
					params.m_hasLapNumber = TRUE;
					break;
				default:
					ParseTrigger(parser, &params);
					break;
				}

				token = parser->GetNextToken();
			}

			if (p_mirror) {
				params.m_position.m_y = -params.m_position.m_y;
			}

			m_racerEntries[i].Initialize(&params);
			RegisterTrigger(&m_racerEntries[i], params.m_triggerOnProjectiles);
		}

		DestroyParser(parser);
	}
}

// FUNCTION: LEGORACERS 0x004640a0
void RacerTriggerList::Destroy()
{
	if (m_racerEntries) {
		delete[] m_racerEntries;
		m_racerEntries = NULL;
	}
}

// FUNCTION: LEGORACERS 0x004640c0
LegoU32 RacerTriggerList::Update(LegoU32 p_elapsedMs)
{
	LegoU32 i;
	LegoU32 result = m_count;

	for (i = 0; i < result; i++) {
		m_racerEntries[i].Update(p_elapsedMs);
		result = m_count;
	}

	return result;
}

// FUNCTION: LEGORACERS 0x00464100
LegoU32 RacerTriggerList::Reset()
{
	LegoU32 i;
	LegoU32 result = m_count;

	for (i = 0; i < result; i++) {
		m_racerEntries[i].Reset();
		result = m_count;
	}

	return result;
}
