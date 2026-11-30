#include "golfontbase.h"

#include "decomp.h"
#include "golbmpfile.h"
#include "golerror.h"
#include "golpalettedtexture.h"
#include "golstring.h"
#include "golsurface.h"
#include "goltgafile.h"
#include "render/gold3drenderdevice.h"
#include "render/golrenderdevice.h"
#include "render/rectangle.h"
#include "surface/gold3dtexture.h"
#include "surface/golrendertarget.h"

extern GolTgaFile g_tgaFile;
extern GolBmpFile g_bmpFile;

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

DECOMP_SIZE_ASSERT(GolFontBase, 0x40)

// The shared paletted texture is defined at the top of this object in both originals: its
// initializers come before GolFontBase's code (LEGORACERS 0x408b00-0x408bd0, GOLDP 0x1001de20),
// and its .bss sits between g_glyphIndices and g_fontSourceImage (GOLDP 0x10063c50). VC6 orders this
// object's .bss by a hash of each name, and these three names hash in that order.

// GLOBAL: GOLDP 0x10063c50
// GLOBAL: LEGORACERS 0x004c28e0
GolPalettedTexture g_palettedTexture;

// FUNCTION: GOLDP 0x10004f80
// FUNCTION: LEGORACERS 0x00408b90
void GolPalettedTexture::LoadFromImgFile(GolRenderDevice& p_renderer, GolImgFile* p_source)
{
	GolTexture::LoadFromImgFile(p_renderer, p_source);
}

// The characters of a font image, in order. Not referenced by either binary.
// GLOBAL: GOLDP 0x1005cc98
// GLOBAL: LEGORACERS 0x004be1e8
const LegoChar* g_fontCharacterSet = "!\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]_~";

// GLOBAL: GOLDP 0x10063bd0
// GLOBAL: LEGORACERS 0x004c2860
static LegoU8 g_glyphIndices[0x80];

// GLOBAL: GOLDP 0x10063c9c
GolTexture* g_fontSourceImage;

// FUNCTION: GOLDP 0x1001dea0
GolFontBase::GolFontBase()
{
	m_surfaceCount = 0;
	m_fontHeight = 0;
	m_glyphCount = 0;
	m_glyphs = NULL;
	m_spaceWidth = 0;
	m_color.m_red = 0xff;
	m_color.m_grn = 0xff;
	m_color.m_blu = 0xff;
	m_color.m_alp = 0xff;
	m_name[0] = '\0';
	m_flags = 0;
	m_charSpacing = 0;
}

// FUNCTION: GOLDP 0x1001df40
GolFontBase::~GolFontBase()
{
	Clear();
}

// FUNCTION: GOLDP 0x1001df80
void GolFontBase::CreateGlyphs(GolD3DRenderDevice* p_renderer, GolString* p_string, LegoU32 p_count)
{
	if (m_glyphs) {
		Clear();
	}

	m_glyphCount = p_count + 1;
	m_glyphs = new Glyph[m_glyphCount];

	if (!m_glyphs) {
		GOL_FATALERROR(c_golErrorOutOfMemory);
	}

	m_glyphs[0].m_char = ' ';
	for (LegoU32 i = 1; i < m_glyphCount; i++) {
		m_glyphs[i].m_char = *p_string->FromCursor(i - 1);
	}

	LegoChar name[sizeof(m_name) + 1];
	::memcpy(name, m_name, sizeof(m_name));
	name[sizeof(m_name)] = '\0';

	Load(name, p_renderer);
}

// FUNCTION: GOLDP 0x1001e030
void GolFontBase::Clear()
{
	if (m_glyphs != NULL) {
		delete[] m_glyphs;
		m_glyphs = NULL;
	}

	m_surfaceCount = 0;
	m_fontHeight = 0;
	m_glyphCount = 0;
	m_glyphs = NULL;
	m_spaceWidth = 0;
	m_color.m_red = 0xff;
	m_color.m_grn = 0xff;
	m_color.m_blu = 0xff;
	m_color.m_alp = 0xff;
}

// FUNCTION: GOLDP 0x1001e070
void GolFontBase::Load(const LegoChar* p_name, GolD3DRenderDevice* p_renderer)
{
	GolSurfaceFormat textureFormat;

	GolImgFile* imageFile = &g_tgaFile;
	if (!(m_flags & c_flagTgaSource)) {
		imageFile = &g_bmpFile;
	}

	imageFile->Open(p_name);
	m_fontHeight = imageFile->GetHeight();

	g_fontSourceImage = &g_palettedTexture;
	g_palettedTexture.SetTextureFlags(static_cast<LegoU16>(m_flags));
	if (m_flags & c_flagColorKeyed) {
		g_palettedTexture.SetColorKey(m_colorKey);
	}

	g_fontSourceImage->LoadFromImgFile(*p_renderer, imageFile);
	textureFormat = g_fontSourceImage->GetTextureFormat();
	imageFile->Destroy();

	ScanGlyphs(p_name);
	PackGlyphTextures(p_renderer, &textureFormat);
	CreateSurfaces(p_renderer, &textureFormat);
	CopyGlyphsToTextures();

	::qsort(m_glyphs, m_glyphCount, sizeof(Glyph), CompareGlyphChars);

	g_fontSourceImage->SetTextureFlags(0);
	g_fontSourceImage->Destroy();
}

inline LegoU32 GolFontBase::SkipSeparatorColumns(
	LegoU32* p_rowSignature,
	LegoU8* p_pixels,
	LegoU32 p_pitch,
	LegoS32 p_x
)
{
	LegoU32 step = g_fontSourceImage->GetTextureFormat().m_bitsPerPixel >> 2;
	LegoU32 pixelOffset = p_x * step;
	LegoU32 x = p_x;
	LegoU8* column = p_pixels + (pixelOffset >> 1);
	while (x < g_fontSourceImage->GetWidth()) {
		if (!IsSeparatorColumn(p_rowSignature, column, p_pitch, pixelOffset & 1)) {
			break;
		}

		pixelOffset += step;
		column = p_pixels + (pixelOffset >> 1);
		x++;
	}

	return x;
}

inline LegoU32 GolFontBase::SkipGlyphColumns(LegoU32* p_rowSignature, LegoU8* p_pixels, LegoU32 p_pitch, LegoS32 p_x)
{
	LegoU32 step = g_fontSourceImage->GetTextureFormat().m_bitsPerPixel >> 2;
	LegoU32 pixelOffset = p_x * step;
	LegoU32 x = p_x;
	LegoU8* column = p_pixels + (pixelOffset >> 1);
	while (x < g_fontSourceImage->GetWidth()) {
		if (IsSeparatorColumn(p_rowSignature, column, p_pitch, pixelOffset & 1)) {
			break;
		}

		pixelOffset += step;
		column = p_pixels + (pixelOffset >> 1);
		x++;
	}

	return x;
}

// FUNCTION: GOLDP 0x1001e190
void GolFontBase::ScanGlyphs(const LegoChar* p_name)
{
	LegoU32* rowSignature = new LegoU32[m_fontHeight];
	if (rowSignature == NULL) {
		GOL_FATALERROR(c_golErrorOutOfMemory);
	}

	LegoU8* pixels;
	LegoU32 pitch;
	g_fontSourceImage->LockPixels(&pixels, &pitch, GolSurface::c_lockRequestRead);
	ReadSeparatorSignature(rowSignature, pixels, pitch);

	LegoU32 spaceWidth = SkipSeparatorColumns(rowSignature, pixels, pitch, 0);
	m_spaceWidth = spaceWidth;
	m_glyphs[0].m_sourceX = 0;
	m_glyphs[0].m_width = static_cast<LegoU16>(m_spaceWidth);

	LegoU32 x = spaceWidth + 1;
	for (LegoU32 i = 1; i < m_glyphCount; i++) {
		if (i != 1) {
			x = SkipSeparatorColumns(rowSignature, pixels, pitch, x);
		}

		m_glyphs[i].m_sourceX = static_cast<undefined2>(x);
		LegoU32 end = SkipGlyphColumns(rowSignature, pixels, pitch, x);
		m_glyphs[i].m_width = static_cast<LegoU16>(end - x);
		if (!m_glyphs[i].m_width) {
			LegoChar message[256];
			::sprintf(message, "Incomplete font image: %s\nmissing character %x\n", p_name, m_glyphs[i].m_char);
			GOL_FATALERROR_MESSAGE(message);
		}

		x += m_glyphs[i].m_width;
	}

	g_fontSourceImage->UnlockPixels();
	delete[] rowSignature;
}

// FUNCTION: GOLDP 0x1001e420
void GolFontBase::ReadSeparatorSignature(LegoU32* p_rowSignature, LegoU8* p_pixels, LegoU32 p_pitch)
{
	GolFontBase* font = this;
	LegoU16 bitsPerPixel = g_fontSourceImage->GetTextureFormat().m_bitsPerPixel;

	if (bitsPerPixel == 4) {
		LegoU32 i = 0;
		while (i < font->m_fontHeight) {
			p_rowSignature[i++] = *p_pixels & 0x0f;
			p_pixels += p_pitch;
		}
	}
	else {
		LegoU32 mask = (1 << bitsPerPixel) - 1;
		LegoU32 i = 0;
		while (i < font->m_fontHeight) {
			LegoU32 pixel = p_pixels[0] | (p_pixels[1] << 8) | (p_pixels[2] << 16) | (p_pixels[3] << 24);
			p_rowSignature[i++] = mask & pixel;
			p_pixels += p_pitch;
		}
	}
}

// FUNCTION: GOLDP 0x1001e4c0
LegoBool32 GolFontBase::IsSeparatorColumn(
	LegoU32* p_rowSignature,
	LegoU8* p_pixels,
	LegoU32 p_pitch,
	LegoBool32 p_highNibble
)
{
	GolFontBase* font = this;
	LegoU16 bitsPerPixel = g_fontSourceImage->GetTextureFormat().m_bitsPerPixel;

	if (bitsPerPixel == 4) {
		if (!p_highNibble) {
			for (LegoU32 i = 0; i < font->m_fontHeight; i++) {
				LegoU32 pixel = *p_pixels & 0x0f;
				if (pixel != p_rowSignature[i]) {
					return FALSE;
				}

				p_pixels += p_pitch;
			}

			return TRUE;
		}

		for (LegoU32 i = 0; i < font->m_fontHeight; i++) {
			LegoU32 pixel = *p_pixels >> 4;
			if (pixel != p_rowSignature[i]) {
				return FALSE;
			}

			p_pixels += p_pitch;
		}

		return TRUE;
	}

	LegoU32 bytesPerPixel = bitsPerPixel >> 3;
	for (LegoU32 i = 0; i < font->m_fontHeight; i++) {
		LegoU32 shift = 0;
		LegoU32 j = 0;
		while (j < bytesPerPixel) {
			if (p_pixels[j] != static_cast<LegoU8>(p_rowSignature[i] >> shift)) {
				return FALSE;
			}

			shift += 8;
			j++;
		}

		p_pixels += p_pitch;
	}

	return TRUE;
}

// FUNCTION: GOLDP 0x1001e5e0
LegoU32 GolFontBase::PackGlyphTextures(GolD3DRenderDevice* p_renderer, GolSurfaceFormat* p_textureFormat)
{
	LegoU32 bitsPerPixel = p_textureFormat->m_bitsPerPixel;

	m_maxTextureHeight = p_renderer->GetMaximumTextureHeight(bitsPerPixel);
	if (m_maxTextureHeight > 0x100) {
		m_maxTextureHeight = 0x100;
	}

	if (p_renderer->TexturesMustBeSquare()) {
		m_maxTextureWidth = p_renderer->GetMaximumTextureWidth(bitsPerPixel);
		if (m_maxTextureWidth > 0x100) {
			m_maxTextureWidth = 0x100;
		}
	}
	else {
		m_maxTextureWidth = m_maxTextureHeight;
	}

	if (m_fontHeight > m_maxTextureHeight) {
		GOL_FATALERROR_MESSAGE("Font too tall for tallest texture height");
	}

	LegoU32 y = 0;
	m_surfaceCount = 0;
	LegoU32 lastTextureCount = 0;
	LegoU32 x = 0;

	for (LegoU32 i = 0; i < m_glyphCount; i++) {
		if (m_glyphs[i].m_width > m_maxTextureWidth) {
			GOL_FATALERROR_MESSAGE("Font char too wide for widest texture width");
		}

		if (x + m_glyphs[i].m_width > m_maxTextureWidth) {
			y += m_fontHeight;
			x = 0;

			if (y + m_fontHeight > m_maxTextureHeight) {
				lastTextureCount = 0;
				m_surfaceCount++;
				y = 0;
			}
		}

		m_glyphs[i].m_textureX = static_cast<undefined2>(x);
		m_glyphs[i].m_textureY = static_cast<undefined2>(y);
		x += m_glyphs[i].m_width;
		m_glyphs[i].m_surfaceIndex = static_cast<undefined2>(m_surfaceCount);
		lastTextureCount++;
	}

	y = 0;
	m_surfaceCount++;

	LegoU32 power = 0;
	LegoU32 hasRemainder = 0;
	m_textureHeight = m_fontHeight;
	while (m_textureHeight > 1) {
		power++;
		hasRemainder |= m_textureHeight & 1;
		m_textureHeight >>= 1;
	}

	m_textureHeight = 1 << (power + hasRemainder);

	if (m_textureHeight < p_renderer->GetMinimumTextureHeight(bitsPerPixel)) {
		m_textureHeight = p_renderer->GetMinimumTextureHeight(bitsPerPixel);
	}

	LegoU32 packedCount = 0;
	m_textureWidth = m_textureHeight;
	for (;;) {
		y = 0;
		x = 0;

		LegoU32 startIndex = m_glyphCount - lastTextureCount;
		for (LegoU32 i = startIndex; i < m_glyphCount; i++) {
			if (m_glyphs[i].m_width > m_textureWidth) {
				break;
			}

			if (x + m_glyphs[i].m_width > m_textureWidth) {
				x = 0;
				y += m_fontHeight;

				if (y + m_fontHeight > m_textureHeight) {
					break;
				}
			}

			m_glyphs[i].m_textureX = static_cast<undefined2>(x);
			m_glyphs[i].m_textureY = static_cast<undefined2>(y);
			x += m_glyphs[i].m_width;
			packedCount++;
		}

		if (packedCount >= lastTextureCount) {
			return lastTextureCount;
		}

		m_textureHeight *= 2;
		if (m_textureHeight > p_renderer->GetMaximumTextureHeight(bitsPerPixel)) {
			m_textureHeight = p_renderer->GetMaximumTextureHeight(bitsPerPixel);
		}

		m_textureWidth = m_textureWidth << 1;
		if (m_textureWidth > p_renderer->GetMaximumTextureWidth(bitsPerPixel)) {
			m_textureWidth = p_renderer->GetMaximumTextureWidth(bitsPerPixel);
		}

		packedCount = 0;
	}
}

// FUNCTION: GOLDP 0x1001e870
void GolFontBase::CopyGlyphsToTextures()
{
	LegoU32 currentSurface = 0;
	GolD3DTexture* texture = GetTexture(currentSurface);
	Rect sourceRect;
	sourceRect.m_top = 0;
	sourceRect.m_bottom = m_fontHeight;

	LegoU8* pixels;
	LegoU32 pitch;
	g_fontSourceImage->LockPixels(&pixels, &pitch, GolSurface::c_lockRequestRead);
	texture->LockPixels(&pixels, &pitch, GolSurface::c_lockRequestWrite);

	for (LegoU32 i = 0; i < m_glyphCount; i++) {
		if (m_glyphs[i].m_surfaceIndex != currentSurface) {
			texture->UnlockPixels();
			currentSurface = m_glyphs[i].m_surfaceIndex;
			texture = GetTexture(currentSurface);
			texture->LockPixels(&pixels, &pitch, GolSurface::c_lockRequestWrite);
		}

		sourceRect.m_left = m_glyphs[i].m_sourceX;
		sourceRect.m_right = sourceRect.m_left + m_glyphs[i].m_width;
		texture->Blit(m_glyphs[i].m_textureX, m_glyphs[i].m_textureY, &g_palettedTexture, &sourceRect);
	}

	texture->UnlockPixels();
	g_fontSourceImage->UnlockPixels();
}

// FUNCTION: GOLDP 0x1001e970
// FUNCTION: LEGORACERS 0x00408be0
void GolFontBase::MeasureString(GolString* p_string, LegoS32* p_width, LegoS32* p_height) const
{
	const GolFontBase* font = this;

	if (p_string == NULL) {
		if (p_width != NULL) {
			*p_width = 0;
		}

		if (p_height != NULL) {
			*p_height = 0;
		}

		return;
	}

	if (p_height != NULL) {
		*p_height = font->m_fontHeight;
	}

	if (p_width != NULL) {
		LegoS32 width = 0;
		LegoU32 length = p_string->SelectionLength();

		for (LegoU32 i = 0; i < length; i++) {
			if (*p_string->FromCursor(i) == ' ') {
				width += font->m_charSpacing + font->m_spaceWidth;
			}
			else {
				LegoU16 textChar = *p_string->FromCursor(i);
				LegoU32 glyphIndex = FindGlyphIndex(textChar);
				width += font->m_glyphs[glyphIndex].m_width + font->m_charSpacing;
			}
		}

		width -= font->m_charSpacing;

		*p_width = width < 0 ? 0 : width;
	}
}

// FUNCTION: LEGORACERS 0x00408ca0
void GolFontBase::MeasureString(const LegoChar* p_string, LegoS32* p_width, LegoS32* p_height)
{
	GolFontBase* font = this;

	if (p_string == NULL) {
		if (p_width != NULL) {
			*p_width = 0;
		}

		if (p_height != NULL) {
			*p_height = 0;
		}

		return;
	}

	if (p_height != NULL) {
		*p_height = font->m_fontHeight;
	}

	if (p_width != NULL) {
		LegoS32 width = 0;
		LegoU32 length = ::strlen(p_string);

		for (LegoU32 i = 0; i < length; i++) {
			if (p_string[i] == ' ') {
				width += font->m_charSpacing + font->m_spaceWidth;
			}
			else {
				LegoS16 textChar = p_string[i];
				LegoU32 glyphIndex = FindGlyphIndex(textChar);
				width += font->m_glyphs[glyphIndex].m_width + font->m_charSpacing;
			}
		}

		width -= font->m_charSpacing;

		*p_width = width < 0 ? 0 : width;
	}
}

// FUNCTION: LEGORACERS 0x00408d50
void GolFontBase::MeasureString(
	GolString* p_string,
	LegoS32 p_wrapWidth,
	LegoS32 p_lineSpacing,
	LegoFloat p_scaleX,
	LegoFloat p_scaleY,
	LegoS32* p_width,
	LegoS32* p_height
)
{
	*p_height = 0;
	*p_width = 0;
	LegoU8 lineBreak = TRUE;

	if (p_string == NULL) {
		return;
	}

	LegoU32 length = p_string->SelectionLength();
	if (length == 0) {
		return;
	}

	if (p_lineSpacing < 0) {
		*p_height = static_cast<LegoS32>(::ceil(static_cast<LegoFloat>(-p_lineSpacing) * p_scaleY));
	}

	p_wrapWidth = static_cast<LegoS32>(::floor(static_cast<LegoFloat>(p_wrapWidth) / p_scaleX));
	LegoS32 fontHeight = m_fontHeight;
	p_lineSpacing += fontHeight;
	p_lineSpacing = static_cast<LegoS32>(::ceil(static_cast<LegoFloat>(p_lineSpacing) * p_scaleY));
	*p_height += p_lineSpacing;

	LegoU32 i = 0;
	while (i < length) {
		LegoU32 lineWidth = 0;
		if (!lineBreak) {
			while (*p_string->FromCursor(i) == ' ') {
				i++;
			}
		}

		lineBreak = FALSE;
		LegoU32 breakIndex = i;
		LegoU32 wordWidth = 0;
		LegoU32 lastIndex = i - 1;

		while (lineWidth <= static_cast<LegoU32>(p_wrapWidth)) {
			if (i >= length) {
				break;
			}

			if (*p_string->FromCursor(i) == '\n') {
				break;
			}

			if (*p_string->FromCursor(i) == '\r') {
				break;
			}

			LegoU16 textChar = *p_string->FromCursor(i);
			LegoU32 charWidth;
			if (textChar == ' ') {
				if (wordWidth != 0 && *p_string->FromCursor(lastIndex) != ' ') {
					breakIndex = i;
					wordWidth = 0;
				}

				charWidth = m_charSpacing + m_spaceWidth;
			}
			else {
				LegoU32 glyphIndex = FindGlyphIndex(textChar);
				charWidth = m_glyphs[glyphIndex].m_width + m_charSpacing;
			}

			wordWidth += charWidth;
			lineWidth += charWidth;
			i++;
			lastIndex++;
		}

		if (lineWidth > static_cast<LegoU32>(p_wrapWidth)) {
			if (wordWidth == lineWidth) {
				breakIndex++;

				while (lineWidth > static_cast<LegoU32>(p_wrapWidth) && i > breakIndex) {
					i--;
					LegoU16 textChar = *p_string->FromCursor(i);

					if (textChar == ' ') {
						lineWidth -= m_charSpacing + m_spaceWidth;
					}
					else {
						LegoU32 glyphIndex = FindGlyphIndex(textChar);
						lineWidth -= m_glyphs[glyphIndex].m_width + m_charSpacing;
					}
				}
			}
			else {
				i = breakIndex;
				lineWidth -= wordWidth;
			}
		}

		lineWidth -= m_charSpacing;
		if (static_cast<LegoU32>(*p_width) < lineWidth) {
			*p_width = lineWidth;
		}

		if (*p_string->FromCursor(i) == '\r') {
			i++;
			lineBreak = TRUE;
		}

		if (*p_string->FromCursor(i) == '\n') {
			i++;
			lineBreak = TRUE;
		}

		if (i < length) {
			*p_height += p_lineSpacing;
		}
	}

	if (m_charSpacing < 0) {
		*p_width -= m_charSpacing;
	}

	*p_width = static_cast<LegoS32>(::ceil(static_cast<LegoFloat>(*p_width) * p_scaleX));
}

// FUNCTION: LEGORACERS 0x00408fe0
void GolFontBase::DrawString(
	GolString* p_string,
	GolRenderDevice* p_renderer,
	LegoS32 p_x,
	LegoS32 p_y,
	LegoS32 p_wrapWidth,
	LegoS32 p_lineSpacing,
	LegoFloat p_scaleX,
	LegoFloat p_scaleY,
	Rect* p_rect,
	ColorRGBA* p_color,
	LegoS32 p_centered
)
{
	GolFontBase* font = this;
	LegoU8 lineBreak = TRUE;

	if (p_string->SelectionLength()) {
		p_wrapWidth = static_cast<LegoS32>(::floor(static_cast<LegoFloat>(p_wrapWidth) / p_scaleX));
		LegoS32 fontHeight = font->m_fontHeight;
		p_lineSpacing += fontHeight;
		p_lineSpacing = static_cast<LegoS32>(::ceil(static_cast<LegoFloat>(p_lineSpacing) * p_scaleY));
		LegoU32 length = p_string->SelectionLength();

		if (length) {
			LegoU32 i = 0;
			while (i < length) {
				LegoU32 lineWidth = 0;
				if (!lineBreak) {
					while (*p_string->FromCursor(i) == ' ') {
						i++;
					}
				}

				lineBreak = FALSE;
				LegoU32 lineStart = i;
				LegoU32 breakIndex = i;
				LegoU32 wordWidth = 0;
				LegoU32 lastIndex = i - 1;
				while (lineWidth <= static_cast<LegoU32>(p_wrapWidth)) {
					if (i >= length) {
						break;
					}

					if (*p_string->FromCursor(i) == '\n') {
						break;
					}

					if (*p_string->FromCursor(i) == '\r') {
						break;
					}

					LegoU16 textChar = *p_string->FromCursor(i);
					LegoU32 charWidth;
					if (textChar == ' ') {
						if (wordWidth != 0 && *p_string->FromCursor(lastIndex) != ' ') {
							breakIndex = i;
							wordWidth = 0;
						}

						charWidth = font->m_charSpacing + font->m_spaceWidth;
					}
					else {
						LegoU32 glyphIndex = font->FindGlyphIndex(textChar);
						charWidth = font->m_glyphs[glyphIndex].m_width + font->m_charSpacing;
					}

					wordWidth += charWidth;
					lineWidth += charWidth;
					i++;
					lastIndex++;
				}

				if (lineWidth > static_cast<LegoU32>(p_wrapWidth)) {
					if (wordWidth == lineWidth) {
						breakIndex++;

						while (lineWidth > static_cast<LegoU32>(p_wrapWidth) && i > breakIndex) {
							i--;
							LegoU16 textChar = *p_string->FromCursor(i);

							if (textChar == ' ') {
								lineWidth -= font->m_charSpacing + font->m_spaceWidth;
							}
							else {
								LegoU32 glyphIndex = font->FindGlyphIndex(textChar);
								lineWidth -= font->m_glyphs[glyphIndex].m_width + font->m_charSpacing;
							}
						}
					}
					else {
						i = breakIndex;
						lineWidth -= wordWidth;
					}
				}

				LegoS32 drawX = p_x;
				if (p_centered == 1 && static_cast<LegoU32>(p_wrapWidth) > lineWidth) {
					drawX += (p_wrapWidth - lineWidth) >> 1;
				}

				while (lineStart < i) {
					LegoU32 count = i - lineStart;
					if (count > sizeOfArray(g_glyphIndices)) {
						count = sizeOfArray(g_glyphIndices);
					}

					for (LegoU32 j = 0; j < count; j++) {
						g_glyphIndices[j] = static_cast<LegoU8>(FindGlyphIndex(*p_string->FromCursor(lineStart)));
						lineStart++;
					}

					drawX = DrawGlyphRun(
						count,
						p_renderer,
						drawX,
						p_y,
						p_scaleX,
						p_scaleY,
						p_rect,
						reinterpret_cast<undefined4>(p_color)
					);
				}

				p_y += p_lineSpacing;

				if (*p_string->FromCursor(i) == '\r') {
					i++;
					lineBreak = TRUE;
				}

				if (*p_string->FromCursor(i) == '\n') {
					i++;
					lineBreak = TRUE;
				}
			}
		}
	}
}

// FUNCTION: LEGORACERS 0x004092b0
LegoU32 GolFontBase::FindGlyphIndex(LegoU16 p_char) const
{
	LegoS32 low = 0;
	LegoS32 high = m_glyphCount - 1;
	LegoS32 mid = static_cast<LegoU32>(m_glyphCount) >> 1;

	while (low <= high) {
		LegoU16 glyphChar = m_glyphs[mid].m_char;
		if (glyphChar == p_char) {
			break;
		}

		if (glyphChar > p_char) {
			high = mid - 1;
		}
		else {
			low = mid + 1;
		}

		mid = (high + low) >> 1;
	}

	if (low > high) {
		mid = 0;
	}

	return mid;
}

// FUNCTION: GOLDP 0x1001eaa0
void GolFontBase::DrawString(
	const LegoChar* p_string,
	GolRenderDevice* p_renderer,
	LegoS32 p_x,
	LegoS32 p_y,
	LegoFloat p_scaleX,
	LegoFloat p_scaleY,
	Rect* p_rect,
	undefined4 p_centered
)
{
	GolFontBase* font = this;
	const LegoChar* cursor = p_string;

	if (*cursor) {
		for (; *cursor;) {
			LegoU32 count = 0;

			for (; *cursor && count < sizeOfArray(g_glyphIndices); count++, cursor++) {
				LegoS16 textChar = *cursor;
				LegoS32 low = 0;
				LegoS32 high = font->m_glyphCount - 1;
				LegoS32 mid = static_cast<LegoU32>(font->m_glyphCount) >> 1;

				while (low <= high) {
					LegoU16 glyphChar = font->m_glyphs[mid].m_char;
					if (glyphChar == static_cast<LegoU16>(textChar)) {
						break;
					}

					if (glyphChar > static_cast<LegoU16>(textChar)) {
						high = mid - 1;
					}
					else {
						low = mid + 1;
					}

					mid = (high + low) >> 1;
				}

				if (low > high) {
					mid = 0;
				}

				g_glyphIndices[count] = static_cast<LegoU8>(mid);
			}

			p_x = font->DrawGlyphRun(count, p_renderer, p_x, p_y, p_scaleX, p_scaleY, p_rect, p_centered);

			if (!*cursor) {
				return;
			}
		}
	}
}

// FUNCTION: GOLDP 0x1001eb70
void GolFontBase::DrawString(
	GolString* p_string,
	GolRenderDevice* p_renderer,
	LegoS32 p_x,
	LegoS32 p_y,
	LegoFloat p_scaleX,
	LegoFloat p_scaleY,
	Rect* p_rect,
	undefined4 p_centered
)
{
	GolFontBase* font = this;
	GolString* string = p_string;
	if (string->SelectionLength()) {
		LegoU32 length = string->SelectionLength();
		LegoU32 offset = 0;

		while (length > 0) {
			LegoU32 count;
			if (length > sizeOfArray(g_glyphIndices)) {
				count = sizeOfArray(g_glyphIndices);
				length -= count;
			}
			else {
				count = length;
				length = 0;
			}

			for (LegoU32 i = 0; i < count; i++) {
				LegoU16 textChar = *string->FromCursor(offset + i);
				LegoS32 low = 0;
				LegoS32 high = font->m_glyphCount - 1;
				LegoS32 mid = static_cast<LegoU32>(font->m_glyphCount) >> 1;

				while (low <= high) {
					LegoU16 glyphChar = font->m_glyphs[mid].m_char;
					if (glyphChar == textChar) {
						break;
					}

					if (glyphChar > textChar) {
						high = mid - 1;
					}
					else {
						low = mid + 1;
					}

					mid = (high + low) >> 1;
				}

				if (low > high) {
					mid = 0;
				}

				g_glyphIndices[i] = static_cast<LegoU8>(mid);
			}

			p_x = font->DrawGlyphRun(count, p_renderer, p_x, p_y, p_scaleX, p_scaleY, p_rect, p_centered);
			offset += count;
		}
	}
}

// FUNCTION: GOLDP 0x1001eca0
void GolFontBase::DrawStringFitted(
	GolString* p_string,
	GolRenderDevice* p_renderer,
	LegoS32 p_x,
	LegoS32 p_y,
	LegoFloat p_scaleX,
	LegoFloat p_scaleY,
	Rect* p_rect,
	undefined4 p_centered
)
{
	if (p_string->SelectionLength()) {
		LegoS32 width;
		MeasureString(p_string, &width, NULL);

		DrawString(
			p_string,
			p_renderer,
			p_x,
			p_y,
			p_scaleX / static_cast<LegoFloat>(width),
			p_scaleY / static_cast<LegoFloat>(m_fontHeight),
			p_rect,
			p_centered
		);
	}
}

// FUNCTION: GOLDP 0x1001ed00
// FUNCTION: LEGORACERS 0x00409300
LegoS32 GolFontBase::DrawGlyphRun(
	LegoU32 p_count,
	GolRenderDevice* p_renderer,
	LegoS32 p_x,
	LegoS32 p_y,
	LegoFloat p_scaleX,
	LegoFloat p_scaleY,
	Rect* p_rect,
	undefined4 p_centered
)
{
	LegoS32 result = 0;
	GolFontBase* font = this;

	if (p_scaleX <= 0.0f) {
		return p_x;
	}

	if (p_scaleY <= 0.0f) {
		return p_x;
	}

	Rect clipRect;
	if (!font->ComputeClipRect(p_renderer, p_rect, &clipRect)) {
		return p_x;
	}

	if (p_x > clipRect.m_right) {
		return p_x;
	}

	if (p_y > clipRect.m_bottom) {
		return p_x;
	}

	LegoS32 bottom = p_y + static_cast<LegoS32>(static_cast<LegoFloat>(font->m_fontHeight) * p_scaleY);
	if (bottom < clipRect.m_top) {
		return p_x;
	}

	LegoFloat spacing = static_cast<LegoFloat>(font->m_charSpacing) * p_scaleX;
	LegoFloat inverseScaleX = 1.0f / p_scaleX;
	LegoFloat inverseScaleY = 1.0f / p_scaleY;

	font->BeginDrawing(p_renderer, p_count);

	for (LegoU32 surface = 0; surface < font->m_surfaceCount; surface++) {
		LegoFloat currentFloatX = static_cast<LegoFloat>(p_x);
		LegoBool32 selectedSurface = FALSE;
		result = p_x;

		for (LegoU32 i = 0; i < p_count; i++) {
			LegoU32 glyphIndex = g_glyphIndices[i];
			Rect destRect;
			Rect sourceRect;
			destRect.m_left = result;

			if (result >= clipRect.m_right) {
				break;
			}

			LegoS32 glyphWidth = font->m_glyphs[glyphIndex].m_width;
			Glyph* glyph = &font->m_glyphs[glyphIndex];
			LegoFloat scaledWidth = static_cast<LegoFloat>(glyphWidth) * p_scaleX;
			LegoS32 right = result + static_cast<LegoS32>(scaledWidth);
			destRect.m_right = right;

			currentFloatX += scaledWidth;
			currentFloatX += spacing;
			result = static_cast<LegoS32>(currentFloatX);

			if (glyph->m_surfaceIndex == surface && right >= clipRect.m_left) {
				destRect.m_top = p_y;
				destRect.m_bottom = bottom;

				sourceRect.m_left = glyph->m_textureX;
				sourceRect.m_top = glyph->m_textureY;
				sourceRect.m_right = sourceRect.m_left + glyph->m_width;
				sourceRect.m_bottom = sourceRect.m_top + font->m_fontHeight;

				font->ClipRects(&clipRect, &sourceRect, &destRect, inverseScaleX, inverseScaleY);

				if (!selectedSurface) {
					font->SelectSurface(surface);
					selectedSurface = TRUE;
				}

				font->DrawGlyph(&sourceRect, &destRect);
			}
		}
	}

	font->EndDrawing();
	return result;
}

// FUNCTION: GOLDP 0x1001ef60
// FUNCTION: LEGORACERS 0x00409560
LegoBool32 GolFontBase::ComputeClipRect(GolRenderDevice* p_renderer, Rect* p_rect, Rect* p_result)
{
	if (p_rect == NULL) {
		p_result->m_left = 0;
		p_result->m_right = p_renderer->GetRenderTargetInfo()->GetWidth();
		p_result->m_top = 0;
		p_result->m_bottom = p_renderer->GetRenderTargetInfo()->GetHeight();
	}
	else {
		if (p_rect->m_right <= 0) {
			return FALSE;
		}

		if (p_rect->m_left >= p_renderer->GetRenderTargetInfo()->GetWidth()) {
			return FALSE;
		}

		if (p_rect->m_bottom <= 0) {
			return FALSE;
		}

		if (p_rect->m_top >= p_renderer->GetRenderTargetInfo()->GetHeight()) {
			return FALSE;
		}

		LegoS32 left = p_rect->m_left;
		p_result->m_left = left < 0 ? 0 : left;

		if (p_rect->m_top < 0) {
			p_result->m_top = 0;
		}
		else {
			p_result->m_top = p_rect->m_top;
		}

		if (p_rect->m_right > p_renderer->GetRenderTargetInfo()->GetWidth()) {
			p_result->m_right = p_renderer->GetRenderTargetInfo()->GetWidth();
		}
		else {
			p_result->m_right = p_rect->m_right;
		}

		if (p_rect->m_bottom > p_renderer->GetRenderTargetInfo()->GetHeight()) {
			p_result->m_bottom = p_renderer->GetRenderTargetInfo()->GetHeight();
		}
		else {
			p_result->m_bottom = p_rect->m_bottom;
		}
	}

	return TRUE;
}

// FUNCTION: GOLDP 0x1001f090
// FUNCTION: LEGORACERS 0x00409690
void GolFontBase::ClipRects(
	Rect* p_clipRect,
	Rect* p_sourceRect,
	Rect* p_destRect,
	LegoFloat p_inverseScaleX,
	LegoFloat p_inverseScaleY
)
{
	LegoS32 delta;

	if (p_clipRect->m_bottom < p_destRect->m_bottom) {
		delta = p_destRect->m_bottom - p_clipRect->m_bottom;
		p_destRect->m_bottom -= delta;
		p_sourceRect->m_bottom -= static_cast<LegoS32>(static_cast<LegoFloat>(delta) * p_inverseScaleY);
	}

	if (p_clipRect->m_top > p_destRect->m_top) {
		delta = p_clipRect->m_top - p_destRect->m_top;
		p_destRect->m_top += delta;
		p_sourceRect->m_top += static_cast<LegoS32>(static_cast<LegoFloat>(delta) * p_inverseScaleY);
	}

	if (p_clipRect->m_right < p_destRect->m_right) {
		delta = p_destRect->m_right - p_clipRect->m_right;
		p_destRect->m_right -= delta;
		p_sourceRect->m_right -= static_cast<LegoS32>(static_cast<LegoFloat>(delta) * p_inverseScaleX);
	}

	if (p_clipRect->m_left > p_destRect->m_left) {
		delta = p_clipRect->m_left - p_destRect->m_left;
		p_destRect->m_left += delta;
		p_sourceRect->m_left += static_cast<LegoS32>(static_cast<LegoFloat>(delta) * p_inverseScaleX);
	}
}

// FUNCTION: GOLDP 0x1001f140
LegoS32 __cdecl GolFontBase::CompareGlyphChars(const void* p_left, const void* p_right)
{
	LegoU16 left = *static_cast<const LegoU16*>(p_left);
	LegoU16 right = *static_cast<const LegoU16*>(p_right);

	if (left > right) {
		return 1;
	}

	return left != right ? -1 : 0;
}
