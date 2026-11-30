#include "decomp.h"
#include "golfontbase.h"
#include "golmath.h"
#include "golnametable.h"
#include "image/golimage.h"
#include "material/golimagedefinitionlist.h"
#include "race/racecameracontroller.h"
#include "race/raceconstants.h"
#include "race/racehud.h"
#include "race/racer/racersoundsource.h"
#include "race/timeracemanager.h"
#include "render/gold3drenderdevice.h"
#include "surface/golrendertarget.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

// The map, speedometer and time drawing of RaceHud. In the original these are a separate object
// from the rest of RaceHud (racehud.cpp): its .rdata named constants come after this object's
// literals, and its .data font names come after the position digit strings.

// GLOBAL: LEGORACERS 0x004c4814
undefined2 g_textConversionBuffer[42];

// GLOBAL: LEGORACERS 0x004b0270
extern const LegoChar* const g_positionDigits[8] = {"1", "2", "3", "4", "5", "6", "7", "8"};

// GLOBAL: LEGORACERS 0x004b0290
extern const LegoS16 g_positionStringIds[8] = {0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f, 0x20};

// GLOBAL: LEGORACERS 0x004b02a0
extern const LegoFloat g_hudArrowBaseLength = 6.5f;

// GLOBAL: LEGORACERS 0x004b02a4
extern const LegoFloat g_hudArrowHalfWidth = 5.5f;

// GLOBAL: LEGORACERS 0x004b02a8
extern const LegoFloat g_hudArrowTipLength = 9.5f;

// GLOBAL: LEGORACERS 0x004b02ac
extern const LegoFloat g_hudMapSize = 128.0f;

// GLOBAL: LEGORACERS 0x004b02b0
extern const LegoFloat g_hudMapInsetScale = 0.03125f;

// GLOBAL: LEGORACERS 0x004b02b4
extern const LegoFloat g_hudMarkerSize = 16.0f;

// GLOBAL: LEGORACERS 0x004b02b8
extern const LegoFloat g_hudMapDirectionScale = 0.12f;

// FUNCTION: LEGORACERS 0x00423fc0
void RaceHud::ClipTriangleTop(
	const GolRenderDevice::TexturedVertex* p_v0,
	const GolRenderDevice::TexturedVertex* p_v1,
	const GolRenderDevice::TexturedVertex* p_v2
)
{
	const GolRenderDevice::TexturedVertex* temporaryVertex;

	if (p_v1->m_y < m_clipTop) {
		if (p_v0->m_y < m_clipTop) {
			if (p_v2->m_y < m_clipTop) {
				return;
			}
		}
		else {
			temporaryVertex = p_v0;
			p_v0 = p_v1;
			p_v1 = p_v2;
			p_v2 = temporaryVertex;
		}
	}
	else if (p_v2->m_y < m_clipTop) {
		temporaryVertex = p_v2;
		p_v2 = p_v1;
		p_v1 = p_v0;
		p_v0 = temporaryVertex;
	}

	if (p_v0->m_y < m_clipTop) {
		GolRenderDevice::TexturedVertex intersection0;
		GolRenderDevice::TexturedVertex intersection1;
		intersection1.m_y = intersection0.m_y = m_clipTop;
		intersection0.m_z = 0.0f;
		intersection1.m_z = 0.0f;
		intersection0.m_color = p_v0->m_color;
		intersection1.m_color = p_v0->m_color;

		LegoFloat amount = (p_v2->m_y - m_clipTop) / (p_v2->m_y - p_v0->m_y);
		intersection0.m_x = (p_v0->m_x - p_v2->m_x) * amount + p_v2->m_x;
		intersection0.m_u = (p_v0->m_u - p_v2->m_u) * amount + p_v2->m_u;
		intersection0.m_v = (p_v0->m_v - p_v2->m_v) * amount + p_v2->m_v;

		if (p_v1->m_y < m_clipTop) {
			amount = (p_v2->m_y - m_clipTop) / (p_v2->m_y - p_v1->m_y);
			intersection1.m_x = (p_v1->m_x - p_v2->m_x) * amount + p_v2->m_x;
			intersection1.m_u = (p_v1->m_u - p_v2->m_u) * amount + p_v2->m_u;
			intersection1.m_v = (p_v1->m_v - p_v2->m_v) * amount + p_v2->m_v;
		}
		else {
			amount = (p_v1->m_y - m_clipTop) / (p_v1->m_y - p_v0->m_y);
			intersection1.m_x = (p_v0->m_x - p_v1->m_x) * amount + p_v1->m_x;
			intersection1.m_u = (p_v0->m_u - p_v1->m_u) * amount + p_v1->m_u;
			intersection1.m_v = (p_v0->m_v - p_v1->m_v) * amount + p_v1->m_v;

			ClipTriangleLeft(p_v2, &intersection1, p_v1);
		}

		ClipTriangleLeft(&intersection0, &intersection1, p_v2);
		return;
	}

	ClipTriangleLeft(p_v0, p_v1, p_v2);
}

// FUNCTION: LEGORACERS 0x00424190
void RaceHud::ClipTriangleLeft(
	const GolRenderDevice::TexturedVertex* p_v0,
	const GolRenderDevice::TexturedVertex* p_v1,
	const GolRenderDevice::TexturedVertex* p_v2
)
{
	const GolRenderDevice::TexturedVertex* temporaryVertex;

	if (p_v1->m_x < m_clipLeft) {
		if (p_v0->m_x < m_clipLeft) {
			if (p_v2->m_x < m_clipLeft) {
				return;
			}
		}
		else {
			temporaryVertex = p_v0;
			p_v0 = p_v1;
			p_v1 = p_v2;
			p_v2 = temporaryVertex;
		}
	}
	else if (p_v2->m_x < m_clipLeft) {
		temporaryVertex = p_v2;
		p_v2 = p_v1;
		p_v1 = p_v0;
		p_v0 = temporaryVertex;
	}

	if (p_v0->m_x < m_clipLeft) {
		GolRenderDevice::TexturedVertex intersection0;
		GolRenderDevice::TexturedVertex intersection1;
		LegoFloat clipLeft = m_clipLeft;
		intersection0.m_x = clipLeft;
		intersection1.m_x = clipLeft;
		intersection0.m_z = 0.0f;
		intersection1.m_z = 0.0f;
		intersection0.m_color = p_v0->m_color;
		intersection1.m_color = p_v0->m_color;

		LegoFloat amount = (p_v2->m_x - m_clipLeft) / (p_v2->m_x - p_v0->m_x);
		intersection0.m_y = (p_v0->m_y - p_v2->m_y) * amount + p_v2->m_y;
		intersection0.m_u = (p_v0->m_u - p_v2->m_u) * amount + p_v2->m_u;
		intersection0.m_v = (p_v0->m_v - p_v2->m_v) * amount + p_v2->m_v;

		if (p_v1->m_x < m_clipLeft) {
			amount = (p_v2->m_x - m_clipLeft) / (p_v2->m_x - p_v1->m_x);
			intersection1.m_y = (p_v1->m_y - p_v2->m_y) * amount + p_v2->m_y;
			intersection1.m_u = (p_v1->m_u - p_v2->m_u) * amount + p_v2->m_u;
			intersection1.m_v = (p_v1->m_v - p_v2->m_v) * amount + p_v2->m_v;
		}
		else {
			amount = (p_v1->m_x - m_clipLeft) / (p_v1->m_x - p_v0->m_x);
			intersection1.m_y = (p_v0->m_y - p_v1->m_y) * amount + p_v1->m_y;
			intersection1.m_u = (p_v0->m_u - p_v1->m_u) * amount + p_v1->m_u;
			intersection1.m_v = (p_v0->m_v - p_v1->m_v) * amount + p_v1->m_v;

			ClipTriangleRight(p_v2, &intersection1, p_v1);
		}

		ClipTriangleRight(&intersection0, &intersection1, p_v2);
		return;
	}

	ClipTriangleRight(p_v0, p_v1, p_v2);
}

// FUNCTION: LEGORACERS 0x00424340
void RaceHud::ClipTriangleRight(
	const GolRenderDevice::TexturedVertex* p_v0,
	const GolRenderDevice::TexturedVertex* p_v1,
	const GolRenderDevice::TexturedVertex* p_v2
)
{
	const GolRenderDevice::TexturedVertex* temporaryVertex;

	if (p_v1->m_x > m_clipRight) {
		if (p_v0->m_x > m_clipRight) {
			if (p_v2->m_x > m_clipRight) {
				return;
			}
		}
		else {
			temporaryVertex = p_v0;
			p_v0 = p_v1;
			p_v1 = p_v2;
			p_v2 = temporaryVertex;
		}
	}
	else if (p_v2->m_x > m_clipRight) {
		temporaryVertex = p_v2;
		p_v2 = p_v1;
		p_v1 = p_v0;
		p_v0 = temporaryVertex;
	}

	if (p_v0->m_x > m_clipRight) {
		GolRenderDevice::TexturedVertex intersection0;
		GolRenderDevice::TexturedVertex intersection1;
		LegoFloat clipRight = m_clipRight;
		intersection0.m_x = clipRight;
		intersection1.m_x = clipRight;
		intersection0.m_z = 0.0f;
		intersection1.m_z = 0.0f;
		intersection0.m_color = p_v0->m_color;
		intersection1.m_color = p_v0->m_color;

		LegoFloat amount = (p_v2->m_x - m_clipRight) / (p_v2->m_x - p_v0->m_x);
		intersection0.m_y = (p_v0->m_y - p_v2->m_y) * amount + p_v2->m_y;
		intersection0.m_u = (p_v0->m_u - p_v2->m_u) * amount + p_v2->m_u;
		intersection0.m_v = (p_v0->m_v - p_v2->m_v) * amount + p_v2->m_v;

		if (p_v1->m_x > m_clipRight) {
			amount = (p_v2->m_x - m_clipRight) / (p_v2->m_x - p_v1->m_x);
			intersection1.m_y = (p_v1->m_y - p_v2->m_y) * amount + p_v2->m_y;
			intersection1.m_u = (p_v1->m_u - p_v2->m_u) * amount + p_v2->m_u;
			intersection1.m_v = (p_v1->m_v - p_v2->m_v) * amount + p_v2->m_v;
		}
		else {
			amount = (p_v1->m_x - m_clipRight) / (p_v1->m_x - p_v0->m_x);
			intersection1.m_y = (p_v0->m_y - p_v1->m_y) * amount + p_v1->m_y;
			intersection1.m_u = (p_v0->m_u - p_v1->m_u) * amount + p_v1->m_u;
			intersection1.m_v = (p_v0->m_v - p_v1->m_v) * amount + p_v1->m_v;

			ClipTriangleBottom(p_v2, &intersection1, p_v1);
		}

		ClipTriangleBottom(&intersection0, &intersection1, p_v2);
		return;
	}

	ClipTriangleBottom(p_v0, p_v1, p_v2);
}

// FUNCTION: LEGORACERS 0x004244f0
void RaceHud::ClipTriangleBottom(
	const GolRenderDevice::TexturedVertex* p_v0,
	const GolRenderDevice::TexturedVertex* p_v1,
	const GolRenderDevice::TexturedVertex* p_v2
)
{
	const GolRenderDevice::TexturedVertex* temporaryVertex;

	if ((p_v1->m_y) > m_clipBottom) {
		if (p_v0->m_y > m_clipBottom) {
			if (p_v2->m_y > m_clipBottom) {
				return;
			}
		}
		else {
			temporaryVertex = p_v0;
			p_v0 = p_v1;
			p_v1 = p_v2;
			p_v2 = temporaryVertex;
		}
	}
	else if (p_v2->m_y > m_clipBottom) {
		temporaryVertex = p_v2;
		p_v2 = p_v1;
		p_v1 = p_v0;
		p_v0 = temporaryVertex;
	}

	if (p_v0->m_y > m_clipBottom) {
		GolRenderDevice::TexturedVertex intersection0;
		GolRenderDevice::TexturedVertex intersection1;
		intersection1.m_y = intersection0.m_y = m_clipBottom;
		intersection0.m_z = 0.0f;
		intersection1.m_z = 0.0f;
		intersection0.m_color = p_v0->m_color;
		intersection1.m_color = p_v0->m_color;

		LegoFloat amount = (p_v2->m_y - m_clipBottom) / (p_v2->m_y - p_v0->m_y);
		intersection0.m_x = (p_v0->m_x - p_v2->m_x) * amount + p_v2->m_x;
		intersection0.m_u = (p_v0->m_u - p_v2->m_u) * amount + p_v2->m_u;
		intersection0.m_v = (p_v0->m_v - p_v2->m_v) * amount + p_v2->m_v;

		if (p_v1->m_y > m_clipBottom) {
			amount = (p_v2->m_y - m_clipBottom) / (p_v2->m_y - p_v1->m_y);
			intersection1.m_x = (p_v1->m_x - p_v2->m_x) * amount + p_v2->m_x;
			intersection1.m_u = (p_v1->m_u - p_v2->m_u) * amount + p_v2->m_u;
			intersection1.m_v = (p_v1->m_v - p_v2->m_v) * amount + p_v2->m_v;
		}
		else {
			amount = (p_v1->m_y - m_clipBottom) / (p_v1->m_y - p_v0->m_y);
			intersection1.m_x = (p_v0->m_x - p_v1->m_x) * amount + p_v1->m_x;
			intersection1.m_u = (p_v0->m_u - p_v1->m_u) * amount + p_v1->m_u;
			intersection1.m_v = (p_v0->m_v - p_v1->m_v) * amount + p_v1->m_v;

			m_renderer->DrawTriangle(p_v2, &intersection1, p_v1, m_mapMaterial, 0);
		}

		m_renderer->DrawTriangle(&intersection0, &intersection1, p_v2, m_mapMaterial, 0);
		return;
	}

	m_renderer->DrawTriangle(p_v0, p_v1, p_v2, m_mapMaterial, 0);
}

// FUNCTION: LEGORACERS 0x004246d0 FOLDED
void RaceHud::FormatTime(LegoChar* p_buffer, LegoU32 p_time)
{
	LegoU32 millisecondsPerHour = 3600000;
	LegoS32 divisor = 10;
	LegoS32 digitOffset;

	p_buffer[8] = '\0';
	LegoU32 time = p_time % millisecondsPerHour;
	if (time >= 600000) {
		digitOffset = 7;
		p_buffer[5] = ':';
		p_buffer[2] = ':';
	}
	else {
		digitOffset = 6;
		p_buffer[4] = ':';
		p_buffer[1] = ':';
		p_buffer[7] = '\0';
	}

	LegoU32 centiseconds = time / divisor;
	p_buffer[digitOffset] = static_cast<LegoChar>(centiseconds % divisor + '0');
	centiseconds /= divisor;
	p_buffer[digitOffset - 1] = static_cast<LegoChar>(centiseconds % divisor + '0');

	LegoU32 seconds = centiseconds / divisor;
	LegoS32 secondsWithinMinute = static_cast<LegoS32>(seconds % 60);
	LegoU32 minutes = seconds / 60;
	p_buffer[digitOffset - 3] = static_cast<LegoChar>(secondsWithinMinute % divisor + '0');
	p_buffer[digitOffset - 4] = static_cast<LegoChar>((secondsWithinMinute / divisor) % divisor + '0');

	p_buffer[digitOffset - 6] = static_cast<LegoChar>(minutes % divisor + '0');
	LegoU32 extraMinutes = minutes / divisor;
	if (extraMinutes) {
		p_buffer[digitOffset - 7] = static_cast<LegoChar>(extraMinutes % divisor + '0');
	}
}

// FUNCTION: LEGORACERS 0x004247d0
void RaceHud::DrawMapArrow(LegoS32 p_x, LegoS32 p_y, LegoFloat p_directionX, LegoFloat p_directionY)
{
	const LegoFloat tailEndLength = 8.0f;

	LegoU8 colorAlpha = 0xff;
	GolRenderDevice::TexturedVertex vertices[6];

	LegoFloat tipX = p_directionX;
	tipX *= g_hudArrowTipLength;
	vertices[0].m_x = tipX;
	LegoFloat tipY = p_directionY;
	tipY *= g_hudArrowTipLength;
	vertices[0].m_y = tipY;

	LegoFloat baseSide = p_directionY;
	baseSide *= g_hudArrowHalfWidth;
	LegoFloat baseForward = p_directionX;
	baseForward *= g_hudArrowBaseLength;
	vertices[1].m_x = baseSide - baseForward;

	LegoFloat baseForwardY = p_directionY;
	baseForwardY *= g_hudArrowBaseLength;
	LegoFloat baseSideX = p_directionX;
	baseSideX *= g_hudArrowHalfWidth;
	vertices[1].m_y = -baseForwardY - baseSideX;
	vertices[2].m_x = -baseForward - baseSide;
	vertices[2].m_y = baseSideX - baseForwardY;

	vertices[3].m_x = p_directionX * tailEndLength;
	vertices[3].m_y = p_directionY * tailEndLength;
	LegoFloat tailSide = p_directionY * 4.0f;
	LegoFloat tailForward = p_directionX * 5.0f;
	vertices[4].m_x = tailSide - tailForward;

	LegoFloat tailForwardY = p_directionY * 5.0f;
	LegoFloat tailSideX = p_directionX * 4.0f;
	vertices[4].m_y = -tailForwardY - tailSideX;
	vertices[5].m_x = -tailForward - tailSide;
	vertices[5].m_y = tailSideX - tailForwardY;

	LegoFloat originX = static_cast<LegoFloat>(p_x);
	LegoFloat originY = static_cast<LegoFloat>(p_y);
	for (LegoS32 i = 0; i < sizeOfArray(vertices); i++) {
		vertices[i].m_color.m_red = 0;
		vertices[i].m_color.m_grn = 0;
		vertices[i].m_color.m_blu = 0;
		vertices[i].m_color.m_alp = colorAlpha;
		vertices[i].m_z = 0.0f;
		LegoFloat scaledX = vertices[i].m_x;
		scaledX *= m_scaleX;
		vertices[i].m_x = scaledX + originX;
		vertices[i].m_y = m_scaleY * vertices[i].m_y + originY;
	}

	GolMaterial* material = m_mapMaterial;
	m_mapMaterial = NULL;
	vertices[3].m_color.m_grn = colorAlpha;
	vertices[4].m_color.m_grn = colorAlpha;
	vertices[5].m_color.m_grn = colorAlpha;
	ClipTriangleTop(&vertices[1], &vertices[0], &vertices[2]);
	ClipTriangleTop(&vertices[4], &vertices[3], &vertices[5]);
	m_mapMaterial = material;
}

// FUNCTION: LEGORACERS 0x004249b0
void RaceHud::DrawFixedMap()
{
	const LegoFloat maxTextureCoordinate = 0.9990000129f;

	LegoFloat markerWidthScale = m_scaleX;
	markerWidthScale *= g_hudMarkerSize;
	LegoS32 markerWidth = static_cast<LegoS32>(markerWidthScale);

	LegoFloat markerHeightScale = m_scaleY;
	markerHeightScale *= g_hudMarkerSize;
	LegoS32 markerHeight = static_cast<LegoS32>(markerHeightScale);
	m_clipTop = static_cast<LegoFloat>(m_viewport.m_top);
	m_clipLeft = static_cast<LegoFloat>(m_viewport.m_left);
	m_clipBottom = static_cast<LegoFloat>(m_viewport.m_bottom);
	m_clipRight = static_cast<LegoFloat>(m_viewport.m_right);

	GolRenderDevice::TexturedVertex vertices[4];
	for (LegoS32 i = 0; i < sizeOfArray(vertices); i++) {
		vertices[i].m_color.m_red = 0xff;
		vertices[i].m_color.m_grn = 0xff;
		vertices[i].m_color.m_blu = 0xff;
		vertices[i].m_color.m_alp = 0xc8;
		vertices[i].m_z = 0.0f;
	}

	double inset = static_cast<double>(m_screenHeight) * g_hudMapInsetScale;
	LegoS32 mapOriginY = m_viewport.m_bottom - static_cast<LegoS32>(m_scaleY * inset);
	LegoS32 mapOriginX = m_viewport.m_right - static_cast<LegoS32>(m_scaleX * inset);
	LegoBool mirror = m_mirror;
	LegoFloat referenceX = m_mapMaxX;

	LegoFloat referenceY;
	if (mirror) {
		referenceY = -m_mapMaxY;
	}
	else {
		referenceY = m_mapMinY;
	}

	LegoFloat rangeX = m_mapMaxX - m_mapMinX;
	LegoFloat rangeY = m_mapMaxY - m_mapMinY;
	double scale = GOL_MUL(rangeX > rangeY ? g_hudMapSize / rangeX : g_hudMapSize / rangeY, m_mapScale);
	LegoFloat scaleX = static_cast<LegoFloat>(m_scaleX * scale);
	LegoFloat scaleY = static_cast<LegoFloat>(m_scaleY * scale);

	if (m_mapMaterial) {
		if (mirror) {
			vertices[0].m_v = vertices[1].m_v = 0.0f;
			vertices[2].m_v = vertices[3].m_v = maxTextureCoordinate;
		}
		else {
			vertices[0].m_v = vertices[1].m_v = maxTextureCoordinate;
			vertices[2].m_v = vertices[3].m_v = 0.0f;
		}

		vertices[1].m_x = vertices[2].m_x = static_cast<LegoFloat>(mapOriginX);
		vertices[2].m_y = vertices[3].m_y = static_cast<LegoFloat>(mapOriginY);
		vertices[3].m_u = 0.0f;
		vertices[0].m_u = 0.0f;
		vertices[2].m_u = maxTextureCoordinate;
		vertices[1].m_u = maxTextureCoordinate;
		vertices[0].m_x = vertices[3].m_x = static_cast<LegoFloat>(mapOriginX) + (m_mapMinX - m_mapMaxX) * scaleX;
		vertices[0].m_y = vertices[1].m_y = static_cast<LegoFloat>(mapOriginY) + (m_mapMinY - m_mapMaxY) * scaleY;

		ClipTriangleTop(&vertices[0], &vertices[1], &vertices[3]);
		ClipTriangleTop(&vertices[3], &vertices[1], &vertices[2]);
	}

	GolImage* markerResource = m_images->GetItem(10);
	LegoS32 halfMarkerWidth = markerWidth >> 1;
	mapOriginX -= halfMarkerWidth;
	LegoS32 halfMarkerHeight = markerHeight >> 1;
	mapOriginY -= halfMarkerHeight;
	GolVec3 position;
	Rect destRect;
	Rect sourceRect;

	LegoS32 racerIndex = static_cast<LegoS32>(m_raceState->GetRacerCount());
	while (racerIndex > 0) {
		racerIndex--;

		Racer* racer = &m_raceState->GetRacers()[racerIndex];
		if (racer != m_racer) {
			racer->m_visuals.m_carEntity->GetPosition(&position);

			destRect.m_top = mapOriginY + static_cast<LegoS32>((referenceY - position.m_y) * scaleY);
			destRect.m_left = mapOriginX + static_cast<LegoS32>((position.m_x - referenceX) * scaleX);
			destRect.m_bottom = destRect.m_top + markerHeight;
			destRect.m_right = destRect.m_left + markerWidth;

			if (racer->m_controlMode == Racer::c_controlAi && racerIndex == 1) {
				sourceRect.m_left = 0x10;
			}
			else {
				sourceRect.m_left = 0;
			}
			if (m_layout == c_layoutSplitTop || m_layout == c_layoutSplitBottom) {
				sourceRect.m_top = 0x10;
			}
			else {
				sourceRect.m_top = 0;
			}
			sourceRect.m_right = sourceRect.m_left + 0x10;
			sourceRect.m_bottom = sourceRect.m_top + 0x10;

			m_renderer->DrawImageClipped(markerResource, 0, &destRect, &sourceRect, &m_viewport);
		}
	}

	if (m_timeRaceManager && m_timeRaceManager->HasRecordGhostMarker()) {
		m_timeRaceManager->GetRecordGhostMarkerEntity()->GetPosition(&position);

		destRect.m_top = mapOriginY + static_cast<LegoS32>((referenceY - position.m_y) * scaleY);
		destRect.m_left = mapOriginX + static_cast<LegoS32>((position.m_x - referenceX) * scaleX);
		destRect.m_bottom = destRect.m_top + markerHeight;
		destRect.m_right = destRect.m_left + markerWidth;

		sourceRect.m_left = 0x10;
		if (m_layout == c_layoutSplitTop || m_layout == c_layoutSplitBottom) {
			sourceRect.m_top = 0x10;
		}
		else {
			sourceRect.m_top = 0;
		}
		sourceRect.m_right = sourceRect.m_left + 0x10;
		sourceRect.m_bottom = sourceRect.m_top + 0x10;

		m_renderer->DrawImageClipped(markerResource, 0, &destRect, &sourceRect, &m_viewport);
	}

	if (m_timeRaceManager && m_timeRaceManager->HasBestGhostMarker()) {
		m_timeRaceManager->GetBestGhostMarkerEntity()->GetPosition(&position);

		destRect.m_top = mapOriginY + static_cast<LegoS32>((referenceY - position.m_y) * scaleY);
		destRect.m_left = mapOriginX + static_cast<LegoS32>((position.m_x - referenceX) * scaleX);
		destRect.m_bottom = destRect.m_top + markerHeight;
		destRect.m_right = destRect.m_left + markerWidth;

		sourceRect.m_left = 0;
		if (m_layout == c_layoutSplitTop || m_layout == c_layoutSplitBottom) {
			sourceRect.m_top = 0x10;
		}
		else {
			sourceRect.m_top = 0;
		}
		sourceRect.m_right = sourceRect.m_left + 0x10;
		sourceRect.m_bottom = sourceRect.m_top + 0x10;

		m_renderer->DrawImageClipped(markerResource, 0, &destRect, &sourceRect, &m_viewport);
	}

	m_racer->m_visuals.m_carEntity->GetPosition(&position);

	GolVec3 direction;
	m_racer->m_visuals.m_carEntity->GetOrientationRow0(&direction);
	LegoFloat directionScale =
		1.0f / static_cast<LegoFloat>(sqrt(direction.m_x * direction.m_x + direction.m_y * direction.m_y));
	direction.m_x *= directionScale;
	direction.m_y *= directionScale;
	direction.m_y = -direction.m_y;

	DrawMapArrow(
		mapOriginX + (halfMarkerWidth + static_cast<LegoS32>((position.m_x - referenceX) * scaleX)),
		mapOriginY + (halfMarkerHeight + static_cast<LegoS32>((referenceY - position.m_y) * scaleY)),
		direction.m_x,
		direction.m_y
	);
}

#define LABEL_PAD8(p)                                                                                                  \
	p##0 :;                                                                                                            \
	p##1 :;                                                                                                            \
	p##2 :;                                                                                                            \
	p##3 :;                                                                                                            \
	p##4 :;                                                                                                            \
	p##5 :;                                                                                                            \
	p##6 :;                                                                                                            \
	p##7 :;

// FUNCTION: LEGORACERS 0x00424fb0
void RaceHud::DrawRotatingMap()
{
	const LegoFloat maxTextureCoordinate = 0.9990000129f;

	LegoS32 racerIndex = 0;
	LegoFloat markerWidthScale = m_scaleX;
	markerWidthScale *= g_hudMarkerSize;
	LegoS32 markerWidth = static_cast<LegoS32>(markerWidthScale);

	LegoFloat markerHeightScale = m_scaleY;
	markerHeightScale *= g_hudMarkerSize;
	LegoS32 markerHeight = static_cast<LegoS32>(markerHeightScale);

	GolRenderDevice::TexturedVertex vertices[8];
	for (LegoS32 i = 0; i < sizeOfArray(vertices); i++) {
		vertices[i].m_color.m_red = 0xff;
		vertices[i].m_color.m_grn = 0xff;
		vertices[i].m_color.m_blu = 0xff;
		vertices[i].m_color.m_alp = 0xc8;
		vertices[i].m_z = 0.0f;
	}

	Rect mapRect;
	LegoFloat directionLengthScale = m_mapScale;
	directionLengthScale *= g_hudMapDirectionScale;
	directionLengthScale *= m_scaleY;
	double inset = static_cast<double>(m_screenHeight) * g_hudMapInsetScale;
	LegoS32 verticalInset = static_cast<LegoS32>(m_scaleY * inset);
	mapRect.m_bottom = m_viewport.m_bottom - verticalInset;
	LegoS32 horizontalInset = static_cast<LegoS32>(m_scaleX * inset);
	mapRect.m_right = m_viewport.m_right - horizontalInset;

	LegoFloat mapSize = m_mapScale;
	mapSize *= g_hudMapSize;
	LegoFloat mapHeightScale = m_scaleY;
	mapHeightScale *= mapSize;
	LegoS32 mapHeight = static_cast<LegoS32>(mapHeightScale);
	mapRect.m_top = mapRect.m_bottom - mapHeight;
	LegoFloat mapWidthScale = m_scaleX;
	mapWidthScale *= mapSize;
	LegoS32 mapWidth = static_cast<LegoS32>(mapWidthScale);
	mapRect.m_left = mapRect.m_right - mapWidth;
	LegoS32 mapCenterX = (mapRect.m_left + mapRect.m_right) >> 1;
	LegoS32 mapCenterY = (mapRect.m_top + mapRect.m_bottom) >> 1;

	m_clipTop = static_cast<LegoFloat>(mapRect.m_top);
	m_clipLeft = static_cast<LegoFloat>(mapRect.m_left);
	m_clipBottom = static_cast<LegoFloat>(mapRect.m_bottom);
	m_clipRight = static_cast<LegoFloat>(mapRect.m_right);

	GolImage* markerResource = m_images->GetItem(10);

	GolVec3 currentPosition;
	m_racer->m_visuals.m_carEntity->GetPosition(&currentPosition);

	GolVec3 cameraDirection;
	m_racer->m_cameraController->GetViewDirection(&cameraDirection);

	LegoFloat directionScale =
		directionLengthScale / static_cast<LegoFloat>(sqrt(
								   ((((((GOL_MUL(cameraDirection.m_y, cameraDirection.m_y))))))) +
								   (GOL_MUL(cameraDirection.m_x, cameraDirection.m_x))
							   ));
	cameraDirection.m_x *= directionScale;
	cameraDirection.m_y *= directionScale;

	if (m_mapMaterial) {
		LegoFloat deltaY0;
		LegoFloat deltaY1;
		if (m_mirror) {
			deltaY0 = -m_mapMinY - currentPosition.m_y;
			deltaY1 = -m_mapMaxY - currentPosition.m_y;
			vertices[1].m_v = 0.0f;
			vertices[0].m_v = 0.0f;
			vertices[3].m_v = maxTextureCoordinate;
			vertices[2].m_v = maxTextureCoordinate;
		}
		else {
			deltaY0 = m_mapMaxY - currentPosition.m_y;
			vertices[1].m_v = maxTextureCoordinate;
			vertices[0].m_v = maxTextureCoordinate;
			vertices[3].m_v = 0.0f;
			vertices[2].m_v = 0.0f;
			deltaY1 = m_mapMinY - currentPosition.m_y;
		}

		LegoFloat deltaX0 = m_mapMinX - currentPosition.m_x;
		LegoFloat deltaX1 = m_mapMaxX - currentPosition.m_x;
		vertices[3].m_u = 0.0f;
		vertices[0].m_u = 0.0f;
		vertices[2].m_u = maxTextureCoordinate;
		vertices[1].m_u = maxTextureCoordinate;
		LABEL_PAD8(pad)

		LegoFloat baseY0 = static_cast<LegoFloat>(mapCenterY) - deltaX0 * cameraDirection.m_x;
		LegoFloat offsetY0 = deltaY0 * cameraDirection.m_y;
		vertices[0].m_y = baseY0 - offsetY0;
		LegoFloat baseY1 = static_cast<LegoFloat>(mapCenterY) - deltaX1 * cameraDirection.m_x;
		vertices[1].m_y = baseY1 - offsetY0;
		LegoFloat offsetY1 = deltaY1 * cameraDirection.m_y;
		vertices[2].m_y = baseY1 - offsetY1;
		vertices[3].m_y = baseY0 - offsetY1;

		GolVec3 scaledDirection;
		LegoFloat& scaledDirectionX = scaledDirection.m_x;
		scaledDirectionX = m_aspectScale;
		scaledDirection.m_x *= cameraDirection.m_x;
		LegoFloat& scaledDirectionY = scaledDirection.m_y;
		scaledDirectionY = m_aspectScale;
		scaledDirection.m_y *= cameraDirection.m_y;
		LegoFloat baseX0 = scaledDirection.m_y * deltaX0 + static_cast<LegoFloat>(mapCenterX);
		LegoFloat offsetX0 = deltaY0 * scaledDirection.m_x;
		vertices[0].m_x = baseX0 - offsetX0;
		LegoFloat baseX1 = scaledDirection.m_y * deltaX1 + static_cast<LegoFloat>(mapCenterX);
		vertices[1].m_x = baseX1 - offsetX0;
		LegoFloat offsetX1 = scaledDirection.m_x * deltaY1;
		vertices[2].m_x = baseX1 - offsetX1;
		vertices[3].m_x = baseX0 - offsetX1;

		ClipTriangleTop(&vertices[0], &vertices[1], &vertices[3]);
		ClipTriangleTop(&vertices[3], &vertices[1], &vertices[2]);
	}

	LegoS32 halfMarkerWidth = markerWidth >> 1;
	mapCenterX -= halfMarkerWidth;
	LegoS32 halfMarkerHeight = markerHeight >> 1;
	mapCenterY -= halfMarkerHeight;
	GolVec3 position;
	Rect destRect;
	Rect sourceRect;

	racerIndex = static_cast<LegoS32>(m_raceState->GetRacerCount());
	while (racerIndex > 0) {
		racerIndex--;

		Racer* racer = &m_raceState->GetRacers()[racerIndex];
		if (racer != m_racer) {
			racer->m_visuals.m_carEntity->GetPosition(&position);

			position.m_x -= currentPosition.m_x;
			position.m_y -= currentPosition.m_y;

			destRect.m_top =
				mapCenterY -
				static_cast<LegoS32>(position.m_y * cameraDirection.m_y + position.m_x * cameraDirection.m_x);
			destRect.m_left =
				mapCenterX +
				static_cast<LegoS32>(
					(GOL_MUL(position.m_x, cameraDirection.m_y) - position.m_y * cameraDirection.m_x) * m_aspectScale
				);
			destRect.m_bottom = destRect.m_top + markerHeight;
			destRect.m_right = destRect.m_left + markerWidth;

			if (racer->m_controlMode == Racer::c_controlAi && racerIndex == 1) {
				sourceRect.m_left = 0x10;
			}
			else {
				sourceRect.m_left = 0;
			}
			if (m_layout == c_layoutSplitTop || m_layout == c_layoutSplitBottom) {
				sourceRect.m_top = 0x10;
			}
			else {
				sourceRect.m_top = 0;
			}
			sourceRect.m_right = sourceRect.m_left + 0x10;
			sourceRect.m_bottom = sourceRect.m_top + 0x10;

			m_renderer->DrawImageClipped(markerResource, 0, &destRect, &sourceRect, &mapRect);
		}
	}

	if (m_timeRaceManager && m_timeRaceManager->HasRecordGhostMarker()) {
		m_timeRaceManager->GetRecordGhostMarkerEntity()->GetPosition(&position);

		position.m_x -= currentPosition.m_x;
		position.m_y -= currentPosition.m_y;

		destRect.m_top =
			mapCenterY - static_cast<LegoS32>(position.m_y * cameraDirection.m_y + position.m_x * cameraDirection.m_x);
		destRect.m_left =
			mapCenterX +
			static_cast<LegoS32>(
				(GOL_MUL(position.m_x, cameraDirection.m_y) - position.m_y * cameraDirection.m_x) * m_aspectScale
			);
		destRect.m_bottom = destRect.m_top + markerHeight;
		destRect.m_right = destRect.m_left + markerWidth;

		sourceRect.m_left = 0x10;
		if (m_layout == c_layoutSplitTop || m_layout == c_layoutSplitBottom) {
			sourceRect.m_top = 0x10;
		}
		else {
			sourceRect.m_top = 0;
		}
		sourceRect.m_bottom = sourceRect.m_top + 0x10;
		sourceRect.m_right = sourceRect.m_left + 0x10;

		m_renderer->DrawImageClipped(markerResource, 0, &destRect, &sourceRect, &mapRect);
	}

	if (m_timeRaceManager && m_timeRaceManager->HasBestGhostMarker()) {
		m_timeRaceManager->GetBestGhostMarkerEntity()->GetPosition(&position);

		position.m_x -= currentPosition.m_x;
		position.m_y -= currentPosition.m_y;

		destRect.m_top =
			mapCenterY - static_cast<LegoS32>(position.m_y * cameraDirection.m_y + position.m_x * cameraDirection.m_x);
		destRect.m_left =
			mapCenterX +
			static_cast<LegoS32>(
				(GOL_MUL(position.m_x, cameraDirection.m_y) - position.m_y * cameraDirection.m_x) * m_aspectScale
			);
		destRect.m_bottom = destRect.m_top + markerHeight;
		destRect.m_right = destRect.m_left + markerWidth;

		sourceRect.m_left = 0;
		if (m_layout == c_layoutSplitTop || m_layout == c_layoutSplitBottom) {
			sourceRect.m_top = 0x10;
		}
		else {
			sourceRect.m_top = 0;
		}
		sourceRect.m_bottom = sourceRect.m_top + 0x10;
		sourceRect.m_right = sourceRect.m_left + 0x10;

		m_renderer->DrawImageClipped(markerResource, 0, &destRect, &sourceRect, &mapRect);
	}

	DrawMapArrow(mapCenterX + halfMarkerWidth, mapCenterY + halfMarkerHeight, 0.0f, -1.0f);

	for (LegoS32 j = 0; j < sizeOfArray(vertices); j++) {
		vertices[j].m_color.m_alp = 0xff;
	}

	vertices[0].m_x = static_cast<LegoFloat>(mapRect.m_left);
	vertices[0].m_y = static_cast<LegoFloat>(mapRect.m_top);
	double value = static_cast<LegoFloat>(mapRect.m_right);
	vertices[1].m_x = value;
	vertices[1].m_y = static_cast<LegoFloat>(mapRect.m_top);
	vertices[2].m_x = value;
	double value2 = static_cast<LegoFloat>(mapRect.m_bottom);
	vertices[2].m_y = value2;
	vertices[3].m_x = static_cast<LegoFloat>(mapRect.m_left);
	vertices[3].m_y = value2;
	vertices[4].m_x = vertices[0].m_x + 1.0f;
	vertices[4].m_y = vertices[0].m_y + 1.0f;
	vertices[5].m_x = vertices[1].m_x - 1.0f;
	vertices[5].m_y = vertices[1].m_y + 1.0f;
	vertices[6].m_x = vertices[2].m_x - 1.0f;
	vertices[6].m_y = vertices[2].m_y - 1.0f;
	vertices[7].m_x = vertices[3].m_x + 1.0f;
	vertices[7].m_y = vertices[3].m_y - 1.0f;

	m_renderer->DrawTriangle(&vertices[0], &vertices[1], &vertices[4], NULL, 0);
	m_renderer->DrawTriangle(&vertices[4], &vertices[1], &vertices[5], NULL, 0);
	m_renderer->DrawTriangle(&vertices[0], &vertices[4], &vertices[3], NULL, 0);
	m_renderer->DrawTriangle(&vertices[3], &vertices[4], &vertices[7], NULL, 0);
	m_renderer->DrawTriangle(&vertices[3], &vertices[7], &vertices[2], NULL, 0);
	m_renderer->DrawTriangle(&vertices[2], &vertices[7], &vertices[6], NULL, 0);
	m_renderer->DrawTriangle(&vertices[5], &vertices[1], &vertices[6], NULL, 0);
	m_renderer->DrawTriangle(&vertices[6], &vertices[1], &vertices[2], NULL, 0);
}

// FUNCTION: LEGORACERS 0x004258e0
void RaceHud::DrawSpeedometer()
{
	GolImage* resource0 = m_images->GetItem(0);
	LegoS32 resource0Width = resource0->GetWidth();
	LegoS32 width0 = static_cast<LegoS32>(
		static_cast<double>(resource0Width) * static_cast<double>(m_mapScale) * static_cast<double>(m_textScaleX)
	);
	LegoS32 resource0Height = resource0->GetHeight();
	double scaledHeight0 = static_cast<double>(resource0Height) * static_cast<double>(m_mapScale);
	LegoS32 height0 = static_cast<LegoS32>(scaledHeight0 * static_cast<double>(m_scaleY));
	m_renderer
		->DrawImage(resource0, 0, m_viewport.m_right - width0 - 2, m_viewport.m_bottom - height0 - 2, width0, height0);

	LegoFloat centerXValue = static_cast<LegoFloat>(m_viewport.m_right - ((52 * width0) >> 7) - 2);
	LegoS32 centerYPosition = m_viewport.m_bottom - ((52 * height0) >> 7) - 2;
	LegoFloat centerX = centerXValue;
	LegoFloat centerY = static_cast<LegoFloat>(centerYPosition);
	LegoFloat angle = m_speedValue;
	angle *= 18.0f;
	if (angle < 0.0f) {
		angle = 0.0f;
	}
	else if (angle > 3.4000001f) {
		angle = 3.4000001f;
	}

	GolRenderDevice::TexturedVertex vertices[5];
	LegoS32 i;
	for (i = 0; i < sizeOfArray(vertices); i++) {
		vertices[i].m_z = 0.0f;
		vertices[i].m_color.m_alp = 0xff;
	}

	LegoFloat angle0 = angle;
	angle0 += 2.25f;
	GolMath::SinCos(angle0, &vertices[0].m_y, &vertices[0].m_x);

	LegoFloat angle1 = angle0;
	angle1 += 2.0943952f;
	GolMath::SinCos(angle1, &vertices[2].m_y, &vertices[2].m_x);

	angle1 += 2.0943952f;
	GolMath::SinCos(angle1, &vertices[1].m_y, &vertices[1].m_x);

	LegoFloat needleX = vertices[0].m_x * 45.0f;
	vertices[1].m_color.m_red = 0x96;
	vertices[0].m_color.m_red = 0x96;
	vertices[0].m_x = needleX;

	LegoFloat needleY = vertices[0].m_y * 45.0f;
	vertices[1].m_color.m_grn = 0x96;
	vertices[0].m_color.m_grn = 0x96;
	vertices[1].m_color.m_blu = 0x96;
	vertices[0].m_color.m_blu = 0x96;
	vertices[0].m_y = needleY;

	LegoFloat leftBaseX = vertices[1].m_x * 7.0f;
	vertices[3].m_x = 0.0f;
	vertices[3].m_color.m_red = 0xc8;
	vertices[3].m_color.m_grn = 0xc8;
	vertices[1].m_x = leftBaseX;

	LegoFloat leftBaseY = vertices[1].m_y * 7.0f;
	vertices[3].m_color.m_blu = 0xc8;
	vertices[3].m_y = 0.0f;
	vertices[4].m_color.m_red = 0xff;
	vertices[2].m_color.m_red = 0xff;
	vertices[1].m_y = leftBaseY;

	LegoFloat rightBaseX = vertices[2].m_x * 7.0f;
	vertices[4].m_color.m_grn = 0xff;
	vertices[2].m_color.m_grn = 0xff;
	vertices[4].m_color.m_blu = 0xff;
	vertices[2].m_color.m_blu = 0xff;
	vertices[2].m_x = rightBaseX;

	LegoFloat rightBaseY = vertices[2].m_y * 7.0f;
	vertices[2].m_y = rightBaseY;

	for (i = 0; i < 4; i++) {
		LegoFloat x = vertices[i].m_x;
		x *= m_mapScale;
		x *= m_scaleX;
		vertices[i].m_x = x + centerX;

		LegoFloat y = vertices[i].m_y;
		y *= m_mapScale;
		y *= m_scaleY;
		vertices[i].m_y = y + centerY;
	}
	vertices[4].m_x = vertices[0].m_x;
	vertices[4].m_y = vertices[0].m_y;

	m_renderer->DrawTriangle(&vertices[1], &vertices[0], &vertices[3], NULL, 0);
	m_renderer->DrawTriangle(&vertices[2], &vertices[3], &vertices[4], NULL, 0);

	GolImage* resource1 = m_images->GetItem(1);
	LegoS32 resource1Width = resource1->GetWidth();
	LegoS32 width1 = static_cast<LegoS32>(
		static_cast<double>(resource1Width) * static_cast<double>(m_mapScale) * static_cast<double>(m_textScaleX)
	);
	LegoS32 resource1Height = resource1->GetHeight();
	double scaledHeight1 = static_cast<double>(resource1Height) * static_cast<double>(m_mapScale);
	LegoS32 height1 = static_cast<LegoS32>(scaledHeight1 * static_cast<double>(m_scaleY));
	m_renderer->DrawImage(
		resource1,
		0,
		static_cast<LegoS32>(centerX) - (width1 >> 1),
		static_cast<LegoS32>(centerY) - (height1 >> 1),
		width1,
		height1
	);
}

// FUNCTION: LEGORACERS 0x00425bf0
LegoS32 RaceHud::DrawTime(const LegoChar* p_text, LegoS32 p_x, LegoS32 p_y)
{
	CopyToGolString(p_text, m_scratchString);

	if (m_scratchString->SelectionLength() == 7) {
		p_x += m_longTimeWidth - m_shortTimeWidth;
	}

	LegoFloat scaleY = m_scaleY * m_textScale;
	LegoFloat scaleX = m_textScaleX * m_textScale;
	m_renderer->DrawString(m_scratchString, m_font, p_x, p_y, scaleX, scaleY, NULL, 0);

	return p_x;
}

// FUNCTION: LEGORACERS 0x00425c70
undefined4 RaceHud::CopyToGolString(const LegoChar* p_text, GolString* p_string)
{
	LegoU32 length = ::strlen(p_text);
	LegoU32 i = 0;

	if (length) {
		undefined2* dest = g_textConversionBuffer;
		do {
			*dest = p_text[i++];
			dest++;
		} while (i < length);
	}

	g_textConversionBuffer[length] = 0;
	return p_string->GolStrcpy(g_textConversionBuffer);
}
