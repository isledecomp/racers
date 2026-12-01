#include "save/savegame.h"

#include "golbyteorder.h"
#include "golfile.h"
#include "save/persistentgamestate.h"

#include <string.h>

DECOMP_SIZE_ASSERT(SaveGame, 0x4a8)

// GLOBAL: LEGORACERS 0x004c6b38
LegoU8 g_saveFileBlock[SaveGame::c_saveFileBlockSize];

// FUNCTION: LEGORACERS 0x00442660
SaveGame::SaveGame()
{
	::memset(m_fileImage, 0, sizeof(m_fileImage));
	m_fileOffset = 0;
}

// FUNCTION: LEGORACERS 0x00442680
SaveGame::~SaveGame()
{
	Destroy();
}

// FUNCTION: LEGORACERS 0x004426d0
void SaveGame::Initialize(undefined4 p_count, undefined4 p_recordSource, undefined4 p_saveIndex)
{
	if (m_records) {
		Destroy();
	}

	AllocateRecords(p_count, p_recordSource, p_saveIndex);
}

// FUNCTION: LEGORACERS 0x00442700
LegoS32 SaveGame::WriteFileImage(GolFile& p_file)
{
	LegoU32 recordCount = m_recordCount;

	m_fileImage[0] = c_saveFileMagic0;
	m_fileImage[1] = c_saveFileMagic1;
	m_fileImage[2] = static_cast<LegoU8>(recordCount);
	m_fileImage[3] = c_saveFileBlockSize;
	m_fileImage[4] = 4;
	m_fileOffset = 0;

	LegoS32 result = WriteBlocks(&p_file, m_fileImage, c_saveFileHeaderSize);
	if (result) {
		return result;
	}

	for (LegoU32 i = 0; i < recordCount; i++) {
		Record* record = GetRecord(i);
		result = WriteBlocks(&p_file, record->m_data, sizeof(record->m_data));
		if (result) {
			return result;
		}
	}

	m_dirty = 0;
	return GolStream::e_ioSuccess;
}

// FUNCTION: LEGORACERS 0x00442770
LegoS32 SaveGame::LoadFromFile(GolFile& p_file)
{
	m_fileOffset = 0;

	LegoS32 result = ReadBlocks(p_file, m_fileImage, c_saveFileHeaderSize);
	if (result) {
		return result;
	}

	if (m_fileImage[0] != c_saveFileMagic0 || m_fileImage[1] != c_saveFileMagic1) {
		return c_saveFileInvalidStatus;
	}

	LegoU32 recordCount = m_fileImage[2];
	if (recordCount > m_recordCapacity) {
		return c_saveFileInvalidStatus;
	}

	m_recordCount = 0;
	RebuildFreeList();
	m_fileOffset = static_cast<LegoU16>(m_fileImage[3] + (m_fileImage[4] << 8));

	for (LegoU32 i = 0; i < recordCount; i++) {
		Record* record = AllocateRecord();
		record->Initialize(m_recordSource, m_saveIndex, i, NULL);
		result = ReadBlocks(p_file, record->m_data, sizeof(record->m_data));
		if (result) {
			return result;
		}
	}

	m_loadedRecordCount = recordCount;
	m_dirty = 0;
	return GolStream::e_ioSuccess;
}

// FUNCTION: LEGORACERS 0x00442840
LegoS32 SaveGame::WriteBlocks(GolStream* p_file, const LegoU8* p_source, LegoU32 p_size)
{
	SaveGame* saveGame = this;
	const LegoU8* end = p_source + p_size;
	LegoU32 fileOffset;

	while (p_source < end) {
		LegoU32 chunkSize = end - p_source;
		if (chunkSize >= c_saveFileBlockDataSize) {
			chunkSize = c_saveFileBlockDataSize;
		}
		else {
			::memset(&g_saveFileBlock[chunkSize], 0, c_saveFileBlockDataSize - chunkSize);
		}

		::memcpy(g_saveFileBlock, p_source, chunkSize);
		g_saveFileBlock[c_saveFileBlockDataSize] =
			static_cast<LegoU8>(CalculateBlockChecksum(g_saveFileBlock, c_saveFileBlockDataSize));

		LegoS32 result = p_file->BufferedWrite(saveGame->m_fileOffset, g_saveFileBlock, c_saveFileBlockSize);
		if (result) {
			return result;
		}

		fileOffset = saveGame->m_fileOffset;
		fileOffset += c_saveFileBlockSize;
		saveGame->m_fileOffset = fileOffset;
		p_source += chunkSize;
	}

	return GolStream::e_ioSuccess;
}

// FUNCTION: LEGORACERS 0x00442910
LegoS32 SaveGame::ReadBlocks(GolStream& p_file, LegoU8* p_dest, LegoU32 p_size)
{
	SaveGame* saveGame = this;
	LegoU8* end = p_dest + p_size;
	LegoU32 fileOffset;

	while (p_dest < end) {
		LegoS32 bytesRead;
		LegoS32 result = p_file.BufferedRead(saveGame->m_fileOffset, g_saveFileBlock, c_saveFileBlockSize, &bytesRead);
		if (result) {
			return result;
		}

		if (bytesRead != c_saveFileBlockSize ||
			g_saveFileBlock[c_saveFileBlockDataSize] !=
				static_cast<LegoU8>(CalculateBlockChecksum(g_saveFileBlock, c_saveFileBlockDataSize))) {
			return c_saveFileInvalidStatus;
		}

		LegoU32 chunkSize = end - p_dest;
		if (chunkSize >= c_saveFileBlockDataSize) {
			chunkSize = c_saveFileBlockDataSize;
		}

		::memcpy(p_dest, g_saveFileBlock, chunkSize);
		fileOffset = saveGame->m_fileOffset;
		fileOffset += c_saveFileBlockSize;
		saveGame->m_fileOffset = fileOffset;
		p_dest += chunkSize;
	}

	return GolStream::e_ioSuccess;
}

// FUNCTION: LEGORACERS 0x004429d0
LegoU32 SaveGame::CalculateBlockChecksum(const LegoU8* p_source, LegoU32 p_size)
{
	LegoU32 result = 0;

	for (LegoU32 i = 0; i < p_size; i++) {
		result += p_source[i];
	}

	return result;
}

// FUNCTION: LEGORACERS 0x00442a00
void SaveGame::ReadPersistentGameState(PersistentGameState* p_state)
{
	LegoU32 i;
	LegoU32 j;

	p_state->m_racerCount = m_fileImage[c_persistentHeaderOffset];
	for (i = 0; i < sizeof(p_state->m_displayDriverGuid.m_bytes); i++) {
		p_state->m_displayDriverGuid.m_bytes[i] = m_fileImage[c_persistentHeaderOffset + 1 + i];
	}

	p_state->m_unk0x1d = m_fileImage[c_persistentHeaderOffset + 0x11];
	p_state->m_unk0x1e = m_fileImage[c_persistentHeaderOffset + 0x12];
	p_state->m_musicVolume = m_fileImage[c_persistentHeaderOffset + 0x13];
	p_state->m_soundVolume = m_fileImage[c_persistentHeaderOffset + 0x14];
	p_state->m_stereo = m_fileImage[c_persistentHeaderOffset + 0x15];
	p_state->m_languageIndex = m_fileImage[c_persistentHeaderOffset + 0x16];
	p_state->m_lapCount = m_fileImage[c_persistentHeaderOffset + 0x17];

	for (i = 0; i < sizeOfArray(p_state->m_inputBindings.m_players); i++) {
		p_state->m_inputBindings.m_players[i].m_selectedRecordId =
			m_fileImage[c_inputBindingHeaderOffset + i * sizeof(InputBindingState::PlayerState)];
		p_state->m_inputBindings.m_players[i].m_selectedRecordSource =
			m_fileImage[c_inputBindingHeaderOffset + 1 + i * sizeof(InputBindingState::PlayerState)];
		p_state->m_inputBindings.m_players[i].m_selectedSaveIndex =
			m_fileImage[c_inputBindingHeaderOffset + 2 + i * sizeof(InputBindingState::PlayerState)];
		p_state->m_inputBindings.m_players[i].m_selectedEntryIndex =
			m_fileImage[c_inputBindingHeaderOffset + 3 + i * sizeof(InputBindingState::PlayerState)];
	}

	for (i = 0; i < sizeOfArray(p_state->m_inputBindings.m_entries); i++) {
		LegoU32 offset = c_inputBindingEntryOffset + i * c_inputBindingEntrySize;
		p_state->m_inputBindings.m_entries[i].m_deviceType = m_fileImage[offset];
		p_state->m_inputBindings.m_entries[i].m_deviceSubType = m_fileImage[offset + 1];
		p_state->m_inputBindings.m_entries[i].m_deviceId = m_fileImage[offset + 2];

		for (j = 0; j < sizeOfArray(p_state->m_inputBindings.m_entries[i].m_events); j++) {
			LegoU32 eventOffset = offset + 3 + j * sizeof(LegoU32);
			LegoU32 event = m_fileImage[eventOffset + 3];
			event <<= 8;
			event += m_fileImage[eventOffset + 2];
			event <<= 8;
			event += m_fileImage[eventOffset + 1];
			event <<= 8;
			event += m_fileImage[eventOffset];
			p_state->m_inputBindings.m_entries[i].m_events[j] = event;
		}
	}

	p_state->m_partUnlockFlags = m_fileImage[c_unlockStateOffset];
	p_state->m_unlockedCircuits = m_fileImage[c_unlockStateOffset + 1];
	p_state->m_unlockedRaces = ReadLittleEndianU16(&m_fileImage[c_unlockStateOffset + 2]);

	for (i = 0; i < c_scoreRecordCount; i++) {
		LegoU32 time = m_fileImage[c_scoreRecordsOffset + i * c_scoreRecordSize + c_scoreRecordLapTimeOffset + 3];
		time <<= 8;
		time += m_fileImage[c_scoreRecordsOffset + i * c_scoreRecordSize + c_scoreRecordLapTimeOffset + 2];
		time <<= 8;
		time += m_fileImage[c_scoreRecordsOffset + i * c_scoreRecordSize + c_scoreRecordLapTimeOffset + 1];
		time <<= 8;
		time += m_fileImage[c_scoreRecordsOffset + i * c_scoreRecordSize + c_scoreRecordLapTimeOffset];
		p_state->m_bestLapTimes[i] = time;

		for (j = 0; j < c_scoreHolderNameSize; j++) {
			p_state->m_bestLapHolderNames[i][j] =
				m_fileImage[c_scoreRecordsOffset + i * c_scoreRecordSize + c_scoreRecordLapHolderNameOffset + j];
		}

		time = m_fileImage[c_scoreRecordsOffset + i * c_scoreRecordSize + c_scoreRecordRaceTimeOffset + 3];
		time <<= 8;
		time += m_fileImage[c_scoreRecordsOffset + i * c_scoreRecordSize + c_scoreRecordRaceTimeOffset + 2];
		time <<= 8;
		time += m_fileImage[c_scoreRecordsOffset + i * c_scoreRecordSize + c_scoreRecordRaceTimeOffset + 1];
		time <<= 8;
		time += m_fileImage[c_scoreRecordsOffset + i * c_scoreRecordSize + c_scoreRecordRaceTimeOffset];
		p_state->m_bestRaceTimes[i] = time;

		for (j = 0; j < c_scoreHolderNameSize; j++) {
			p_state->m_bestRaceHolderNames[i][j] =
				m_fileImage[c_scoreRecordsOffset + i * c_scoreRecordSize + c_scoreRecordRaceHolderNameOffset + j];
		}
	}
}

// FUNCTION: LEGORACERS 0x00442c20
void SaveGame::WritePersistentGameState(PersistentGameState* p_state)
{
	LegoU32 i;
	LegoU32 j;

	m_fileImage[c_persistentHeaderOffset] = p_state->m_racerCount;
	for (i = 0; i < sizeof(p_state->m_displayDriverGuid.m_bytes); i++) {
		m_fileImage[c_persistentHeaderOffset + 1 + i] = p_state->m_displayDriverGuid.m_bytes[i];
	}
	m_fileImage[c_persistentHeaderOffset + 0x11] = p_state->m_unk0x1d;
	m_fileImage[c_persistentHeaderOffset + 0x12] = p_state->m_unk0x1e;
	m_fileImage[c_persistentHeaderOffset + 0x13] = p_state->m_musicVolume;
	m_fileImage[c_persistentHeaderOffset + 0x14] = p_state->m_soundVolume;
	m_fileImage[c_persistentHeaderOffset + 0x15] = p_state->m_stereo;
	m_fileImage[c_persistentHeaderOffset + 0x16] = p_state->m_languageIndex;
	m_fileImage[c_persistentHeaderOffset + 0x17] = p_state->m_lapCount;

	for (i = 0; i < sizeOfArray(p_state->m_inputBindings.m_players); i++) {
		m_fileImage[c_inputBindingHeaderOffset + i * sizeof(InputBindingState::PlayerState)] =
			p_state->m_inputBindings.m_players[i].m_selectedRecordId;
		m_fileImage[c_inputBindingHeaderOffset + 1 + i * sizeof(InputBindingState::PlayerState)] =
			p_state->m_inputBindings.m_players[i].m_selectedRecordSource;
		m_fileImage[c_inputBindingHeaderOffset + 2 + i * sizeof(InputBindingState::PlayerState)] =
			p_state->m_inputBindings.m_players[i].m_selectedSaveIndex;
		m_fileImage[c_inputBindingHeaderOffset + 3 + i * sizeof(InputBindingState::PlayerState)] =
			p_state->m_inputBindings.m_players[i].m_selectedEntryIndex;
	}

	for (i = 0; i < sizeOfArray(p_state->m_inputBindings.m_entries); i++) {
		LegoU32 offset = c_inputBindingEntryOffset + i * c_inputBindingEntrySize;
		m_fileImage[offset] = p_state->m_inputBindings.m_entries[i].m_deviceType;
		m_fileImage[offset + 1] = p_state->m_inputBindings.m_entries[i].m_deviceSubType;
		m_fileImage[offset + 2] = p_state->m_inputBindings.m_entries[i].m_deviceId;

		for (j = 0; j < sizeOfArray(p_state->m_inputBindings.m_entries[i].m_events); j++) {
			LegoU32 eventOffset = offset + 3 + j * sizeof(LegoU32);
			m_fileImage[eventOffset] = static_cast<LegoU8>(p_state->m_inputBindings.m_entries[i].m_events[j]);
			m_fileImage[eventOffset + 1] = static_cast<LegoU8>(p_state->m_inputBindings.m_entries[i].m_events[j] >> 8);
			m_fileImage[eventOffset + 2] = static_cast<LegoU8>(p_state->m_inputBindings.m_entries[i].m_events[j] >> 16);
			m_fileImage[eventOffset + 3] = static_cast<LegoU8>(p_state->m_inputBindings.m_entries[i].m_events[j] >> 24);
		}
	}

	m_fileImage[c_unlockStateOffset] = p_state->m_partUnlockFlags;
	m_fileImage[c_unlockStateOffset + 1] = p_state->m_unlockedCircuits;
	m_fileImage[c_unlockStateOffset + 2] = static_cast<LegoU8>(p_state->m_unlockedRaces);
	m_fileImage[c_unlockStateOffset + 3] = static_cast<LegoU8>(p_state->m_unlockedRaces >> 8);

	for (i = 0; i < c_scoreRecordCount; i++) {
		m_fileImage
			[c_scoreRecordsOffset + c_scoreRecordCursorOffset + i * c_scoreRecordSize + c_scoreRecordLapTimeOffset + 2 -
			 c_scoreRecordCursorOffset] |= 0;
		m_fileImage
			[c_scoreRecordsOffset + c_scoreRecordCursorOffset + i * c_scoreRecordSize + c_scoreRecordLapTimeOffset -
			 c_scoreRecordCursorOffset] = static_cast<LegoU8>(p_state->m_bestLapTimes[i]);
		m_fileImage
			[c_scoreRecordsOffset + c_scoreRecordCursorOffset + i * c_scoreRecordSize + c_scoreRecordLapTimeOffset + 1 -
			 c_scoreRecordCursorOffset] = static_cast<LegoU8>(p_state->m_bestLapTimes[i] >> 8);
		m_fileImage
			[c_scoreRecordsOffset + c_scoreRecordCursorOffset + i * c_scoreRecordSize + c_scoreRecordLapTimeOffset + 2 -
			 c_scoreRecordCursorOffset] = static_cast<LegoU8>(p_state->m_bestLapTimes[i] >> 16);
		m_fileImage
			[c_scoreRecordsOffset + c_scoreRecordCursorOffset + i * c_scoreRecordSize + c_scoreRecordLapTimeOffset + 3 -
			 c_scoreRecordCursorOffset] = static_cast<LegoU8>(p_state->m_bestLapTimes[i] >> 24);

		for (j = 0; j < c_scoreHolderNameSize; j++) {
			m_fileImage
				[c_scoreRecordsOffset + c_scoreRecordCursorOffset + i * c_scoreRecordSize +
				 c_scoreRecordLapHolderNameOffset - c_scoreRecordCursorOffset + j] =
					p_state->m_bestLapHolderNames[i][j];
		}

		m_fileImage
			[c_scoreRecordsOffset + c_scoreRecordCursorOffset + i * c_scoreRecordSize + c_scoreRecordRaceTimeOffset -
			 c_scoreRecordCursorOffset] = static_cast<LegoU8>(p_state->m_bestRaceTimes[i]);
		m_fileImage
			[c_scoreRecordsOffset + c_scoreRecordCursorOffset + i * c_scoreRecordSize + c_scoreRecordRaceTimeOffset +
			 1 - c_scoreRecordCursorOffset] = static_cast<LegoU8>(p_state->m_bestRaceTimes[i] >> 8);
		m_fileImage
			[c_scoreRecordsOffset + c_scoreRecordCursorOffset + i * c_scoreRecordSize + c_scoreRecordRaceTimeOffset +
			 2 - c_scoreRecordCursorOffset] = static_cast<LegoU8>(p_state->m_bestRaceTimes[i] >> 16);
		m_fileImage
			[c_scoreRecordsOffset + c_scoreRecordCursorOffset + i * c_scoreRecordSize + c_scoreRecordRaceTimeOffset +
			 3 - c_scoreRecordCursorOffset] = static_cast<LegoU8>(p_state->m_bestRaceTimes[i] >> 24);

		LegoU8* dstRace = &m_fileImage
							  [c_scoreRecordsOffset + c_scoreRecordCursorOffset + i * c_scoreRecordSize +
							   c_scoreRecordRaceHolderNameOffset - c_scoreRecordCursorOffset];
		for (j = 0; j < c_scoreHolderNameSize; j++) {
			dstRace[j] = p_state->m_bestRaceHolderNames[i][j];
		}
	}
}
