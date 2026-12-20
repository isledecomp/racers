#include "mabmaterialtrack.h"

#include "mabmaterialframe.h"
#include "material/materialtable.h"

#include <stddef.h>

DECOMP_SIZE_ASSERT(MabMaterialTrack, 0x18)

// FUNCTION: GOLDP 0x10025d20
// FUNCTION: LEGORACERS 0x00410350
MabMaterialTrack::MabMaterialTrack()
{
	m_materialTable = NULL;
	m_materialIndex = 0;
	m_firstFrame = 0;
	m_frameCount = 0;
	m_durationFrames = 0;
	m_framesPerMs = 0.0f;
	m_frameCursor = 0.0f;
	m_flags = 0;
}

// FUNCTION: GOLDP 0x10025d40
// FUNCTION: LEGORACERS 0x00410370
void MabMaterialTrack::Configure(
	undefined2 p_firstFrame,
	undefined2 p_frameCount,
	undefined2 p_durationFrames,
	LegoS32 p_frameRate
)
{
	if (m_flags & c_flagConfigured) {
		Reset();
	}

	LegoFloat framesPerMs = static_cast<LegoFloat>(p_frameRate) / 1000.0f;
	m_firstFrame = p_firstFrame;
	m_frameCount = p_frameCount;
	m_durationFrames = p_durationFrames;
	m_frameCursor = 0.0f;
	m_framesPerMs = framesPerMs;
	m_flags = c_flagConfigured;
}

// FUNCTION: LEGORACERS 0x004103c0
void MabMaterialTrack::ConfigureFrom(const MabMaterialTrack& p_other)
{
	if (m_flags & c_flagConfigured) {
		Reset();
	}

	m_firstFrame = p_other.m_firstFrame;
	m_frameCount = p_other.m_frameCount;
	m_durationFrames = p_other.m_durationFrames;
	m_framesPerMs = p_other.m_framesPerMs;
	m_frameCursor = 0.0f;
	m_flags = c_flagConfigured;
}

// FUNCTION: LEGORACERS 0x00410410
void MabMaterialTrack::Reset()
{
	m_materialTable = NULL;
	m_materialIndex = 0;
	m_firstFrame = 0;
	m_frameCount = 0;
	m_durationFrames = 0;
	m_framesPerMs = 0.0f;
	m_frameCursor = 0.0f;
	m_flags = 0;
}

// FUNCTION: GOLDP 0x10025da0
// FUNCTION: LEGORACERS 0x00410430
void MabMaterialTrack::Assign(MaterialTable* p_materialTable, LegoU32 p_materialIndex, LegoBool32 p_looping)
{
	m_materialTable = p_materialTable;
	m_materialIndex = p_materialIndex;
	if (p_looping) {
		m_flags |= c_flagLooping;
	}
	else {
		m_flags &= ~c_flagLooping;
	}
	m_flags |= c_flagAssigned;
}

// FUNCTION: LEGORACERS 0x00410470
void MabMaterialTrack::Unassign()
{
	m_flags &= ~(c_flagAssigned | c_flagLooping);
}

// FUNCTION: LEGORACERS 0x00410480
void MabMaterialTrack::Rewind()
{
	m_frameCursor = 0.0f;
}

// FUNCTION: LEGORACERS 0x00410490
void MabMaterialTrack::SeekToLastFrame()
{
	if (m_durationFrames > 0) {
		m_frameCursor = static_cast<LegoFloat>(m_durationFrames - 1);
	}
	else {
		m_frameCursor = 0.0f;
	}
}

// FUNCTION: LEGORACERS 0x004104c0
void MabMaterialTrack::Update(LegoS32 p_elapsedMs, MabMaterialFrame* p_items, LegoU32)
{
	if (!(m_flags & c_flagAssigned)) {
		return;
	}

	LegoU32 firstFrame = m_firstFrame;
	LegoU32 frameCount = m_frameCount;
	LegoS32 lastFrame = firstFrame + frameCount - 1;

	LegoFloat secondsPerFrame = m_framesPerMs;
	LegoFloat elapsed = static_cast<LegoFloat>(p_elapsedMs);
	m_frameCursor += secondsPerFrame * elapsed;

	LegoU32 frame = static_cast<LegoU32>(m_frameCursor);
	if (!(m_flags & c_flagLooping) && frame >= m_durationFrames) {
		Unassign();
		Rewind();
		return;
	}

	frame %= m_durationFrames;

	LegoS32 i;
	for (i = lastFrame; i >= static_cast<LegoS32>(firstFrame); i--) {
		if (frame >= p_items[i].GetFrame()) {
			break;
		}
	}

	LegoS32 selectedFrame = i;
	if (selectedFrame < static_cast<LegoS32>(firstFrame)) {
		selectedFrame = lastFrame;
	}

	m_materialTable->SetEntry(m_materialIndex, p_items[selectedFrame].GetMaterial());
}

// FUNCTION: LEGORACERS 0x00410560
GolMaterial* MabMaterialTrack::SampleMaterial(LegoS32 p_elapsedMs, MabMaterialFrame* p_items, LegoU32)
{
	LegoFloat secondsPerFrame = m_framesPerMs;
	LegoFloat elapsed = static_cast<LegoFloat>(p_elapsedMs);
	LegoS32 frame = static_cast<LegoS32>(secondsPerFrame * elapsed);
	frame %= m_durationFrames;

	LegoS32 firstFrame = m_firstFrame;
	LegoS32 lastFrame = firstFrame + m_frameCount - 1;
	LegoS32 i;
	for (i = lastFrame; i >= firstFrame; i--) {
		if (static_cast<LegoU32>(frame) >= p_items[i].GetFrame()) {
			break;
		}
	}

	LegoS32 selectedFrame = i;
	if (selectedFrame < firstFrame) {
		selectedFrame = lastFrame;
	}

	return p_items[selectedFrame].GetMaterial();
}
