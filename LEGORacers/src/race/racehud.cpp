#include "race/racehud.h"

#include "decomp.h"
#include "golfontbase.h"
#include "golmath.h"
#include "golnametable.h"
#include "image/golimage.h"
#include "material/golimagedefinitionlist.h"
#include "race/racecameracontroller.h"
#include "race/racer/racersoundsource.h"
#include "race/timeracemanager.h"
#include "render/gold3drenderdevice.h"
#include "surface/golrendertarget.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

DECOMP_SIZE_ASSERT(RaceHud, 0x140)
DECOMP_SIZE_ASSERT(RaceHud::TimeText, 0x09)

extern const LegoFloat g_ghostAnimationRateScale;

extern const LegoChar* const g_positionDigits[8];
extern const LegoS16 g_positionStringIds[8];

extern const LegoFloat g_hudPositionPulseRate;
extern const LegoFloat g_hudLapLabelPadding;
extern const LegoFloat g_hudLabelPadding;

// GLOBAL: LEGORACERS 0x004b02d4
extern const LegoFloat g_hudTopTextOffset = -7.0f;

// GLOBAL: LEGORACERS 0x004b02d8
extern const LegoFloat g_hudBaseScale = 0.0020833334f;

// GLOBAL: LEGORACERS 0x004b02dc
extern const LegoFloat g_hudSpeedRetainFactor = 0.80000001f;

// GLOBAL: LEGORACERS 0x004be8a8
const LegoChar* g_hudFontName = "font_ths";

// GLOBAL: LEGORACERS 0x004be8ac
const LegoChar* g_hudNumberFontName = "ignum";

// FUNCTION: LEGORACERS 0x00425cc0
void RaceHud::Reset()
{
	m_racer = NULL;
	m_visible = 1;
	m_renderer = NULL;
	m_soundSource = 0;
	m_images = 0;
	m_scratchString = NULL;
	m_font = NULL;
	m_numberFont = NULL;
	m_raceState = 0;
	m_elapsedMs = 0;
	m_layout = c_layoutNone;
	m_hideRaceInfo = 0;
	m_isTimeRace = 0;
	m_mirror = 0;
	m_gadgetMode = 0;
	m_bannerMs = 0;
	m_positionPulseMs = 0;
	m_speedValue = 0;
	m_lastLapIndex = 0;
	m_displayLapCount = 0;
	m_lapTimeMs = 0;
	m_bestLapMs = 0;
	m_finalPosition = 0;
	m_position = 0;
	m_shortTimeWidth = 0;
	m_longTimeWidth = 0;
	m_screenWidth = 0;
	m_screenHeight = 0;
	m_scaleX = 0;
	m_mapMaterial = 0;
	m_mapMaxX = 0;
	m_mapMinY = 0;
	m_mapMinX = 0;
	m_mapMaxY = 0;
	m_clipRight = 0;
	m_clipBottom = 0;
	m_clipLeft = 0;
	m_clipTop = 0;
}

// FUNCTION: LEGORACERS 0x00425d80
void RaceHud::Initialize(
	GolD3DRenderDevice* p_renderer,
	GolNameTable* p_nameTable,
	GolString* p_string,
	GolImageDefinitionList* p_resourceTable,
	RaceState* p_raceState,
	TimeRaceManager* p_timeRaceManager,
	GolStringTable* p_stringTable,
	RacerSoundSource* p_soundSource,
	LegoBool32 p_isTimeRace,
	undefined4 p_hideRaceInfo
)
{
	LegoChar name[8];

	::strncpy(name, g_hudFontName, sizeof(name));
	GolFontBase* font;
	if (!p_nameTable->GetNameEntries()) {
		font = NULL;
	}
	else {
		font = static_cast<GolFontBase*>(p_nameTable->GetName(name));
	}
	m_font = font;

	::strncpy(name, g_hudNumberFontName, sizeof(name));
	if (!p_nameTable->GetNameEntries()) {
		font = NULL;
	}
	else {
		font = static_cast<GolFontBase*>(p_nameTable->GetName(name));
	}
	m_numberFont = font;

	m_racer = NULL;
	m_elapsedMs = 0;
	m_speedValue = 0;
	m_isTimeRace = 0;
	m_gadgetMode = 1;
	m_mapMaterial = 0;
	ResetDisplay(-1);
	m_renderer = p_renderer;
	m_images = p_resourceTable;
	m_scratchString = p_string;
	m_stringTable = p_stringTable;
	m_raceState = p_raceState;
	m_timeRaceManager = p_timeRaceManager;
	m_soundSource = p_soundSource;

	const GolRenderTarget* renderTargetHeight = m_renderer->GetRenderTargetInfo();
	const GolRenderTarget* renderTargetWidth = m_renderer->GetRenderTargetInfo();
	SetResolution(renderTargetWidth->GetWidth(), renderTargetHeight->GetHeight());

	m_hideRaceInfo = p_hideRaceInfo;
	m_isTimeRace = p_isTimeRace;
	m_elapsedMs = 0;
	SetLayout(m_layout);
	m_visible = 1;
}

// FUNCTION: LEGORACERS 0x00425e90
void RaceHud::SetLayout(LegoS32 p_mode)
{
	LegoS32 textHeight;
	LegoS32 timeX;
	LegoS32 rowOffsetSteps;

	m_layout = static_cast<LegoU8>(p_mode);
	m_viewport.m_left = 0;
	m_viewport.m_right = m_screenWidth;
	m_mapScale = 0.8f;
	m_bannerScale = 0.8f;
	LegoU32 width = m_viewport.m_right;
	m_textScale = 0.9f;
	m_imageScale = 1.0f;

	switch (m_layout) {
	case c_layoutSplitTop:
		m_viewport.m_top = 0;
		m_viewport.m_bottom = m_screenHeight >> 1;
		break;
	case c_layoutSplitBottom:
		m_viewport.m_top = m_screenHeight >> 1;
		m_viewport.m_bottom = m_screenHeight;
		break;
	case c_layoutFull:
		m_viewport.m_top = 0;
		m_viewport.m_bottom = m_screenHeight;
		m_bannerScale = 1.0f;
		m_mapScale = 1.0f;
		m_imageScale = 1.0f;
		m_textScale = 1.0f;
		break;
	case c_layoutNone:
		return;
	}

	width -= m_viewport.m_left;

	FormatTime(m_lapTimeText.m_text, 0);
	CopyToGolString(m_lapTimeText.m_text, m_scratchString);
	m_font->MeasureString(m_scratchString, &p_mode, &textHeight);
	p_mode = static_cast<LegoS32>(GOL_MUL((static_cast<LegoFloat>(p_mode)), m_textScale));
	m_shortTimeWidth = static_cast<LegoS32>(GOL_MUL((static_cast<LegoFloat>(p_mode)), m_textScaleX));

	FormatTime(m_lapTimeText.m_text, 0x36ee08);
	CopyToGolString(m_lapTimeText.m_text, m_scratchString);
	m_font->MeasureString(m_scratchString, &p_mode, &textHeight);
	p_mode = static_cast<LegoS32>(GOL_MUL((static_cast<LegoFloat>(p_mode)), m_textScale));
	LegoS32 scaledTextHeight = static_cast<LegoS32>(GOL_MUL((static_cast<LegoFloat>(textHeight)), m_textScale));
	textHeight = scaledTextHeight;
	m_longTimeWidth = static_cast<LegoS32>(GOL_MUL((static_cast<LegoFloat>(p_mode)), m_textScaleX));

	timeX = m_viewport.m_right - ((11 * m_longTimeWidth) >> 3);
	LegoFloat topTextOffset = m_scaleY;
	topTextOffset *= g_hudTopTextOffset;
	m_lapTimeX = timeX;
	LegoS32 topTextY = m_viewport.m_top;
	topTextY -= static_cast<LegoS32>(topTextOffset);
	LegoS32 positionX = m_viewport.m_left + (width / 10);
	if (positionX == 0) {
	}
	rowOffsetSteps = (static_cast<LegoU32>(7 * scaledTextHeight)) >> 3;
	LegoFloat rowOffset = static_cast<LegoFloat>(rowOffsetSteps);
	m_lapTimeY = topTextY;
	m_positionX = positionX;
	m_positionY = topTextY;
	m_bestLapX = timeX;

	rowOffset *= m_scaleY;
	m_bestLapY = topTextY + static_cast<LegoS32>(rowOffset);
	m_totalTimeX = timeX;

	rowOffsetSteps = (static_cast<LegoU32>(14 * scaledTextHeight)) >> 3;
	m_totalTimeY = topTextY + static_cast<LegoS32>(GOL_MUL((static_cast<double>(rowOffsetSteps)), m_scaleY));
	m_timeBehindX = timeX;

	rowOffsetSteps = (static_cast<LegoU32>(21 * scaledTextHeight)) >> 3;
	m_timeBehindY = topTextY + static_cast<LegoS32>(GOL_MUL((static_cast<double>(rowOffsetSteps)), m_scaleY));
	m_bannerY = m_timeBehindY;
	m_centerX = (m_viewport.m_right + m_viewport.m_left) >> 1;

	m_stringTable->CopyStringByIndex(&m_labelString, 0x24);
	m_font->MeasureString(&m_labelString, &p_mode, &textHeight);
	m_wrongWayX = m_centerX - (static_cast<LegoS32>(GOL_MUL((static_cast<LegoFloat>(p_mode)), m_textScaleX)) >> 1);
	m_wrongWayY = m_viewport.m_top + ((m_viewport.m_bottom - m_viewport.m_top) / 5);

	GolImage* resource = m_images->GetItem(11);
	m_powerupX = m_viewport.m_left + (width >> 5);

	p_mode = static_cast<LegoS32>(
		(static_cast<LegoFloat>(static_cast<LegoS32>(resource->GetHeight())) * m_imageScale + 10.0f) * m_scaleY
	);
	m_powerupY = m_viewport.m_bottom - p_mode;
}

// FUNCTION: LEGORACERS 0x004261f0
void RaceHud::SetResolution(LegoS32 p_width, LegoS32 p_height)
{
	m_screenWidth = p_width;
	m_screenHeight = p_height;

	double scaledWidth = 3 * p_width;
	LegoFloat ratio = static_cast<LegoFloat>(scaledWidth / static_cast<double>(4 * p_height));
	m_aspectRatio = ratio;

	LegoS32 scaledHeight = p_height << 2;
	LegoFloat scale = GOL_MUL(static_cast<LegoFloat>(p_height), g_hudBaseScale);
	m_scaleY = scale;
	m_textScaleX = GOL_MUL(scale, ratio);

	LegoFloat aspect = static_cast<LegoFloat>(scaledWidth / static_cast<double>(scaledHeight));
	m_aspectScale = aspect;
	m_scaleX = GOL_MUL(aspect, scale);

	SetLayout(m_layout);
}

// FUNCTION: LEGORACERS 0x00426280
void RaceHud::SetMapInfo(
	GolMaterial* p_material,
	LegoFloat p_minX,
	LegoFloat p_maxY,
	LegoFloat p_maxX,
	LegoFloat p_minY,
	LegoBool p_mirror
)
{
	m_mapMaterial = p_material;
	m_mapMaxY = p_maxY;
	m_mapMinX = p_minX;
	m_mapMinY = p_minY;
	m_mapMaxX = p_maxX;
	m_mirror = p_mirror;
}

// FUNCTION: LEGORACERS 0x004262c0
Racer* RaceHud::SetRacer(Racer* p_racer)
{
	m_racer = p_racer;
	p_racer->m_hud = this;

	return p_racer;
}

// FUNCTION: LEGORACERS 0x004262d0
void RaceHud::ResetDisplay(LegoS32 p_lapCount)
{
	m_lastLapIndex = -1;
	m_finalPosition = -1;
	m_displayLapCount = p_lapCount;
	m_position = 8;
	m_positionPulseMs = 0;
	m_bannerMs = 0;
	m_bestLapMs = 0;
	m_lapText[0] = 0;

	FormatTime(m_lapTimeText.m_text, 0);
	m_bestLapText = m_lapTimeText;
	m_timeBehindText = m_lapTimeText;
	m_totalTimeText = m_lapTimeText;
}

// FUNCTION: LEGORACERS 0x00426360
void RaceHud::StartCountdown()
{
	m_bannerMs = 1;
}

// FUNCTION: LEGORACERS 0x00426370
void RaceHud::ShowFinish()
{
	m_finalPosition = m_racer->m_standingsPosition - 1;
	m_bannerMs = -1;
}

// FUNCTION: LEGORACERS 0x00426390
void RaceHud::Update(LegoU32 p_elapsedMs)
{
	m_elapsedMs += p_elapsedMs;
}

// FUNCTION: LEGORACERS 0x004263a0
void RaceHud::Draw()
{
	LegoBool32 drawLapTime = TRUE;
	LegoU32 elapsedMs = m_elapsedMs;
	LegoS32 textWidth;
	FourBytes color;
	LegoS32 textHeight;
	LegoFloat scaleX;
	LegoFloat scaleY;
	m_elapsedMs = 0;

	if (m_racer == NULL || !m_layout) {
		return;
	}

	if (m_bannerMs > 0) {
		LegoS32 previousState = m_bannerMs;
		m_bannerMs += elapsedMs;
		LegoS32 countdownState = m_bannerMs / 1000;
		LegoFloat pulseScale =
			static_cast<LegoFloat>(200 * (5 * countdownState + 5) - m_bannerMs) * g_ghostAnimationRateScale * 0.001f;

		if (countdownState < 3) {
			CopyToGolString(g_positionDigits[2 - countdownState], m_scratchString);

			m_numberFont->MeasureString(m_scratchString, &textWidth, &textHeight);

			LegoFloat scale = GOL_MUL(m_bannerScale, pulseScale);
			scaleX = GOL_MUL(m_textScaleX, scale);
			scaleY = GOL_MUL(m_scaleY, scale);
			textWidth = static_cast<LegoS32>(GOL_MUL(static_cast<LegoFloat>(textWidth), scaleX));
			textHeight = static_cast<LegoS32>(GOL_MUL(static_cast<LegoFloat>(textHeight), scaleY));

			color.m_uBytes[1] = 0xff;
			color.m_uBytes[0] = 0xff;
			color.m_uBytes[3] = 0xff;
			color.m_uBytes[2] = 0;
			m_numberFont->SetColor(color.m_u32);
			if (m_visible) {
				m_renderer->DrawString(
					m_scratchString,
					m_numberFont,
					m_centerX - (static_cast<LegoU32>(textWidth) >> 1),
					m_bannerY - (static_cast<LegoU32>(textHeight) >> 2),
					scaleX,
					scaleY,
					NULL,
					0
				);
			}
			color.m_uBytes[2] = 0xff;
			m_numberFont->SetColor(color.m_u32);

			if ((previousState == 1 || previousState / 1000 != countdownState) && m_soundSource) {
				m_soundSource->PlaySoundById(0);
			}
		}
		else if (countdownState < 5) {
			if (countdownState < 4) {
				pulseScale = 1.8f;
			}

			m_stringTable->CopyStringByIndex(&m_labelString, 0x29);

			m_numberFont->MeasureString(&m_labelString, &textWidth, &textHeight);

			LegoFloat scale = m_bannerScale;
			scale *= pulseScale;
			scaleX = m_textScaleX;
			scaleX *= scale;
			scaleY = m_scaleY;
			scaleY *= scale;
			textWidth = static_cast<LegoS32>(static_cast<LegoFloat>(textWidth) * scaleX);
			textHeight = static_cast<LegoS32>(static_cast<LegoFloat>(textHeight) * scaleY);

			color.m_uBytes[1] = 0xff;
			color.m_uBytes[0] = 0xff;
			color.m_uBytes[3] = 0xff;
			color.m_uBytes[2] = 0;
			m_numberFont->SetColor(color.m_u32);
			if (m_visible) {
				m_renderer->DrawString(
					&m_labelString,
					m_numberFont,
					m_centerX - (static_cast<LegoU32>(textWidth) >> 1),
					m_bannerY - (static_cast<LegoU32>(textHeight) >> 2),
					scaleX,
					scaleY,
					NULL,
					0
				);
			}
			color.m_uBytes[2] = 0xff;
			m_numberFont->SetColor(color.m_u32);

			if (m_soundSource && countdownState == 3 && previousState / 1000 != 3) {
				m_soundSource->PlaySoundById(c_soundCountdown);
			}
		}
		else {
			m_bannerMs = 0;
		}
	}
	else if (m_bannerMs < 0) {
		m_stringTable->CopyStringByIndex(&m_labelString, 0x28);

		m_numberFont->MeasureString(&m_labelString, &textWidth, &textHeight);

		scaleX = m_textScaleX * m_bannerScale;
		scaleY = m_scaleY * m_bannerScale;
		textWidth = static_cast<LegoS32>(static_cast<LegoFloat>(textWidth) * scaleX);
		textHeight = static_cast<LegoS32>(static_cast<LegoFloat>(textHeight) * scaleY);

		if (m_visible) {
			m_renderer->DrawString(
				&m_labelString,
				m_numberFont,
				m_centerX - (static_cast<LegoU32>(textWidth) >> 1),
				m_bannerY - (static_cast<LegoU32>(textHeight) >> 2),
				scaleX,
				scaleY,
				NULL,
				0
			);
		}

		m_bannerMs -= elapsedMs;
		if (m_bannerMs < -60000) {
			m_bannerMs = -60000;
		}
	}

	Racer* racer = m_racer;
	if (racer->m_flags & 0x10) {
		return;
	}

	LegoS32 positionIndex;
	if (!m_positionPulseMs) {
		positionIndex = m_finalPosition < 0 ? racer->m_standingsPosition - 1 : m_finalPosition;
		if (positionIndex > 8) {
			positionIndex = 8;
		}
		if (positionIndex != m_position) {
			m_position = positionIndex;
			m_positionPulseMs = 1;
		}
	}
	else {
		positionIndex = m_position;
	}

	LegoS32 lapIndex = racer->m_lapsCompleted;
	LegoS32 lapCount = racer->m_lapCount;
	LegoU32 totalTime = 0;

	if (lapIndex < lapCount) {
		m_lapTimeMs = racer->m_lapTimes[lapIndex];
		if (lapIndex && m_lapTimeMs < 3000) {
			if ((m_lapTimeMs / 250) & 1) {
				drawLapTime = FALSE;
			}
			else {
				m_lapTimeMs = racer->m_lapTimes[lapIndex - 1];
				FormatTime(m_lapTimeText.m_text, m_lapTimeMs);
			}
		}
		else {
			FormatTime(m_lapTimeText.m_text, m_lapTimeMs);
		}

		for (LegoS32 i = 0; i <= lapIndex; i++) {
			totalTime += m_racer->m_lapTimes[i];
		}
	}
	else {
		LegoS32 hiddenTime = -m_bannerMs;
		if (hiddenTime < 3000 && ((hiddenTime / 250) & 1)) {
			drawLapTime = FALSE;
		}
		else {
			m_lapTimeMs = racer->m_lapTimes[lapCount - 1];
			FormatTime(m_lapTimeText.m_text, m_lapTimeMs);
		}

		for (LegoS32 i = 0; i < lapIndex; i++) {
			totalTime += m_racer->m_lapTimes[i];
		}
	}

	FormatTime(m_totalTimeText.m_text, totalTime);
	if (m_racer->m_timeBehindDisplayMs) {
		FormatTime(m_timeBehindText.m_text, m_racer->m_timeBehind);
	}

	if (lapIndex != m_lastLapIndex) {
		if (m_lastLapIndex != -1 && m_lastLapIndex < m_racer->m_lapCount) {
			LegoU32 completedLapTime = m_racer->m_lapTimes[m_lastLapIndex];
			if (completedLapTime <= m_bestLapMs || !m_bestLapMs) {
				m_bestLapMs = completedLapTime;
				FormatTime(m_bestLapText.m_text, completedLapTime);
			}
		}

		m_lastLapIndex = lapIndex;
		lapIndex++;
		if (m_displayLapCount > 0) {
			if (lapIndex > static_cast<LegoS32>(m_displayLapCount)) {
				lapIndex = m_displayLapCount;
			}
			::sprintf(m_lapText, "%d/%d", lapIndex, m_displayLapCount);
		}
		else {
			if (lapIndex > m_racer->m_lapCount) {
				lapIndex = m_racer->m_lapCount;
			}
			::sprintf(m_lapText, "%d", lapIndex);
		}
	}

	if (!m_hideRaceInfo) {
		CopyToGolString(m_lapText, m_scratchString);

		m_font->MeasureString(m_scratchString, &textWidth, &textHeight);

		textWidth = static_cast<LegoS32>(GOL_MUL((static_cast<LegoFloat>(textWidth)), m_textScale));
		LegoFloat paddingScale = m_textScale;
		paddingScale *= g_hudLabelPadding;
		LegoS32 labelPadding = static_cast<LegoS32>(paddingScale);
		LegoS32 labelOffset =
			static_cast<LegoS32>(GOL_MUL(static_cast<LegoFloat>(textWidth - labelPadding), m_textScaleX));
		LegoS32 lapLabelX = m_lapTimeX - labelOffset;
		scaleY = (m_scaleY);
		scaleY *= m_textScale;
		scaleX = GOL_MUL((m_textScale), m_textScaleX);
		m_renderer->DrawString(m_scratchString, m_font, lapLabelX, m_lapTimeY, scaleX, scaleY, NULL, 0);

		m_stringTable->CopyStringByIndex(&m_labelString, 0x27);
		m_font->MeasureString(&m_labelString, &textWidth, &textHeight);
		textWidth = static_cast<LegoS32>(GOL_MUL(static_cast<LegoFloat>(textWidth), m_textScale));
		paddingScale = m_textScale;
		paddingScale *= g_hudLapLabelPadding;
		labelPadding = static_cast<LegoS32>(paddingScale);
		labelOffset = static_cast<LegoS32>(static_cast<LegoFloat>(textWidth - labelPadding) * m_textScaleX);
		lapLabelX -= labelOffset;
		scaleY = m_scaleY;
		scaleY *= m_textScale;
		scaleX = GOL_MUL(m_textScale, m_textScaleX);
		m_renderer->DrawString(&m_labelString, m_font, lapLabelX, m_lapTimeY, scaleX, scaleY, NULL, 0);

		if (drawLapTime) {
			DrawTime(m_lapTimeText.m_text, m_lapTimeX, m_lapTimeY);
		}

		if (m_bestLapMs) {
			m_stringTable->CopyStringByIndex(&m_labelString, 0x25);
			m_font->MeasureString(&m_labelString, &textWidth, &textHeight);
			textWidth = static_cast<LegoS32>(static_cast<LegoFloat>(textWidth) * m_textScale);
			paddingScale = m_textScale;
			paddingScale *= g_hudLabelPadding;
			labelPadding = static_cast<LegoS32>(paddingScale);
			labelOffset = static_cast<LegoS32>(static_cast<LegoFloat>(textWidth - labelPadding) * m_textScaleX);
			scaleY = m_scaleY;
			scaleY *= m_textScale;
			scaleX = m_textScale;
			scaleX *= m_textScaleX;
			m_renderer
				->DrawString(&m_labelString, m_font, m_bestLapX - labelOffset, m_bestLapY, scaleX, scaleY, NULL, 0);
			DrawTime(m_bestLapText.m_text, m_bestLapX, m_bestLapY);
		}

		if (m_isTimeRace) {
			m_stringTable->CopyStringByIndex(&m_labelString, 0x26);
			m_font->MeasureString(&m_labelString, &textWidth, &textHeight);
			labelOffset = static_cast<LegoS32>(GOL_MUL((static_cast<double>(textWidth + 14)), m_textScaleX));
			m_renderer->DrawString(
				&m_labelString,
				m_font,
				m_totalTimeX - labelOffset,
				m_totalTimeY,
				m_textScaleX,
				m_scaleY,
				NULL,
				0
			);
			DrawTime(m_totalTimeText.m_text, m_totalTimeX, m_totalTimeY);
		}
		else if (positionIndex != 8) {
			m_stringTable->CopyStringByIndex(&m_labelString, g_positionStringIds[positionIndex]);
			textWidth = static_cast<LegoS32>(m_textScaleX * 5.0f);
			scaleY = m_scaleY;
			scaleY *= m_textScale;
			scaleX = m_textScale;
			scaleX *= m_textScaleX;
			m_renderer
				->DrawString(&m_labelString, m_font, m_positionX + textWidth, m_positionY, scaleX, scaleY, NULL, 0);

			CopyToGolString(g_positionDigits[positionIndex], m_scratchString);
			m_numberFont->MeasureString(m_scratchString, &textWidth, &textHeight);
			textWidth = static_cast<LegoS32>(static_cast<LegoFloat>(textWidth) * m_textScaleX);
			textWidth = static_cast<LegoS32>(static_cast<double>(textWidth) * m_textScale);

			if (m_positionPulseMs) {
				m_positionPulseMs += elapsedMs;
				LegoFloat positionScale;
				if (m_positionPulseMs > 350) {
					if (m_positionPulseMs > 1050) {
						m_positionPulseMs = 0;
					}
					positionScale = 1.0f;
				}
				else if (m_positionPulseMs > 175) {
					LegoU32 timer = m_positionPulseMs - 175;
					positionScale = 2.0f - static_cast<LegoFloat>(static_cast<LegoS32>(timer)) * g_hudPositionPulseRate;
				}
				else {
					positionScale =
						static_cast<LegoFloat>(static_cast<LegoS32>(m_positionPulseMs)) * g_hudPositionPulseRate + 1.0f;
				}
				positionScale *= m_textScale;

				scaleY = m_scaleY;
				scaleY *= positionScale;
				scaleX = m_textScaleX;
				scaleX *= positionScale;
				m_renderer->DrawString(
					m_scratchString,
					m_numberFont,
					m_positionX - textWidth,
					m_positionY,
					scaleX,
					scaleY,
					NULL,
					0
				);
			}
			else {
				scaleY = m_scaleY;
				scaleY *= m_textScale;
				scaleX = m_textScale;
				scaleX *= m_textScaleX;
				m_renderer->DrawString(
					m_scratchString,
					m_numberFont,
					m_positionX - textWidth,
					m_positionY,
					scaleX,
					scaleY,
					NULL,
					0
				);
			}
		}
		else {
			m_positionPulseMs = 0;
		}

		if (m_racer->m_timeBehindDisplayMs) {
			LegoS32 medalX = DrawTime(m_timeBehindText.m_text, m_timeBehindX, m_timeBehindY);
			m_stringTable->CopyStringByIndex(&m_labelString, 0x21);
			m_font->MeasureString(&m_labelString, &textWidth, &textHeight);
			if (m_visible) {
				m_renderer->DrawString(
					&m_labelString,
					m_font,
					medalX - static_cast<LegoS32>(GOL_MUL((static_cast<double>(textWidth + 4)), m_textScaleX)),
					m_timeBehindY,
					m_textScaleX,
					m_scaleY,
					NULL,
					0
				);
			}
		}

		if (m_racer->m_flags & 0x4000) {
			m_stringTable->CopyStringByIndex(&m_labelString, 0x24);
			if (m_visible) {
				m_renderer
					->DrawString(&m_labelString, m_font, m_wrongWayX, m_wrongWayY, m_textScaleX, m_scaleY, NULL, 0);
			}
		}
	}

	LegoS32 itemLevel = m_racer->m_whiteBrickCount;
	LegoS32 itemType = m_racer->m_heldPowerupColor - 1;
	GolImage* itemResource;
	color.m_uBytes[3] = 0xff;

	switch (itemType) {
	case 0:
		color.m_uBytes[0] = 0xff;
		color.m_uBytes[1] = 0;
		color.m_uBytes[2] = 0;
		itemResource = m_images->GetItem(itemLevel + 2);
		break;
	case 3:
		color.m_uBytes[0] = 0xff;
		color.m_uBytes[1] = 0xff;
		color.m_uBytes[2] = 0;
		itemResource = m_images->GetItem(itemLevel + 6);
		break;
	case 1:
		color.m_uBytes[0] = 0x50;
		color.m_uBytes[1] = 0x50;
		color.m_uBytes[2] = 0xff;
		itemResource = m_images->GetItem(itemLevel + 16);
		break;
	case 2:
		color.m_uBytes[0] = 0;
		color.m_uBytes[1] = 0xff;
		color.m_uBytes[2] = 0;
		itemResource = m_images->GetItem(itemLevel + 20);
		break;
	default:
		color.m_uBytes[0] = 0xff;
		color.m_uBytes[1] = 0xff;
		color.m_uBytes[2] = 0xff;
		itemResource = NULL;
		break;
	}

	if (itemResource || itemLevel) {
		GolImage* background = m_images->GetItem(11);
		double backgroundWidthPixels = static_cast<LegoS32>(background->GetWidth());
		backgroundWidthPixels *= m_imageScale;
		backgroundWidthPixels *= m_textScaleX;
		LegoS32 width = static_cast<LegoS32>(backgroundWidthPixels);
		double backgroundHeightPixels = static_cast<LegoS32>(background->GetHeight());
		backgroundHeightPixels = GOL_MUL(backgroundHeightPixels, m_imageScale);
		backgroundHeightPixels *= m_scaleY;
		LegoS32 height = static_cast<LegoS32>(backgroundHeightPixels);
		m_renderer->DrawImage(background, 0, m_powerupX, m_powerupY, width, height);

		GolImage* colorResource = m_images->GetItem(12);
		colorResource->m_tintColor = color;
		m_renderer->DrawImage(colorResource, 0, m_powerupX, m_powerupY, width, height);

		if (itemResource) {
			double itemWidthPixels = static_cast<LegoS32>(itemResource->GetWidth());
			itemWidthPixels *= m_imageScale;
			itemWidthPixels *= m_textScaleX;
			textWidth = static_cast<LegoS32>(itemWidthPixels);
			double itemHeightPixels = static_cast<LegoS32>(itemResource->GetHeight());
			itemHeightPixels *= m_imageScale;
			itemHeightPixels *= m_scaleY;
			textHeight = static_cast<LegoS32>(itemHeightPixels);
			m_renderer->DrawImage(
				itemResource,
				0,
				m_powerupX + (static_cast<LegoU32>(31 * width) >> 6) - (static_cast<LegoU32>(textWidth) >> 1),
				m_powerupY + (static_cast<LegoU32>(38 * height) >> 6) - (static_cast<LegoU32>(textHeight) >> 1),
				textWidth,
				textHeight
			);
		}

		if (itemLevel) {
			GolImage* levelResource = m_images->GetItem(itemLevel + 12);
			double levelWidthPixels = static_cast<LegoS32>(levelResource->GetWidth());
			levelWidthPixels *= m_imageScale;
			levelWidthPixels *= m_textScaleX;
			textWidth = static_cast<LegoS32>(levelWidthPixels);
			double levelHeightPixels = static_cast<LegoS32>(levelResource->GetHeight());
			levelHeightPixels *= m_imageScale;
			levelHeightPixels *= m_scaleY;
			textHeight = static_cast<LegoS32>(levelHeightPixels);
			m_renderer->DrawImage(
				levelResource,
				0,
				m_powerupX + (static_cast<LegoU32>(24 * width) >> 6),
				m_powerupY,
				textWidth,
				textHeight
			);
		}
	}

	LegoFloat newSpeed = m_racer->m_physics.m_forwardSpeed;
	newSpeed *= 0.2f;
	LegoFloat retainedSpeed = m_speedValue;
	retainedSpeed *= g_hudSpeedRetainFactor;
	m_speedValue = newSpeed + retainedSpeed;

	switch (m_gadgetMode) {
	case 1:
		DrawFixedMap();
		break;
	case 2:
		DrawSpeedometer();
		break;
	case 3:
		DrawRotatingMap();
		break;
	}
}

// FUNCTION: LEGORACERS 0x00427140
RaceHud::RaceHud()
{
	Reset();
}
