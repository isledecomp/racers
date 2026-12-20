#include "font/golfont.h"
#include "golerror.h"
#include "menu/menudialog.h"
#include "menu/menuinputdispatcher.h"

DECOMP_SIZE_ASSERT(MenuDialog::TextLine, 0x78)

// FUNCTION: LEGORACERS 0x0046f810
MenuDialog::TextLine::TextLine()
{
	Reset();
}

// FUNCTION: LEGORACERS 0x0046f880
MenuDialog::TextLine::~TextLine()
{
	Destroy();
}

// FUNCTION: LEGORACERS 0x0046f8d0
void MenuDialog::TextLine::SetString(GolString* p_string, LegoBool32 p_remeasure)
{
	GolString* originalString = p_string;
	LegoS32 width;
	LegoS32 height;
	LegoFloat heightFloat;

	m_string.CopyFromGolString(originalString);
	if (m_rect.m_right) {
		m_font->MeasureString(&m_string, &width, &height);

		if (width < m_rect.m_right - m_rect.m_left) {
			m_wrapped = FALSE;
			MenuTextLabel::SetString(originalString, p_remeasure);
			return;
		}
	}

	m_wrapped = TRUE;
	m_font->MeasureString(&m_string, m_wrapWidth, 0, m_scaleX, m_scaleY, &width, &height);

	if (m_rect.m_right && m_rect.m_bottom && !p_remeasure) {
		LegoS32 bottom = m_rect.m_bottom - m_rect.m_top;
		if (static_cast<LegoU32>(height) > static_cast<LegoU32>(bottom)) {
			heightFloat = static_cast<LegoFloat>(height);
			m_scaleY = ((static_cast<LegoFloat>(bottom))) / heightFloat;
		}
	}
	else {
		m_rect.m_right = width + m_rect.m_left;
		m_rect.m_bottom = height + m_rect.m_top;
	}
}

// FUNCTION: LEGORACERS 0x0046f9b0
MenuWidget* MenuDialog::TextLine::DrawSelf(Rect* p_rect, Rect* p_destRect)
{
	if (!m_wrapped) {
		return MenuTextLabel::DrawSelf(p_rect, p_destRect);
	}

	LegoS32 xOffset = p_destRect->m_left - p_rect->m_left;
	LegoS32 yOffset = p_destRect->m_top - p_rect->m_top;

	m_string.FirstLine();

	Rect source;
	source.m_bottom = yOffset + m_rect.m_bottom - m_rect.m_top;
	source.m_top = yOffset;
	source.m_right = xOffset + m_rect.m_right - m_rect.m_left;
	source.m_left = xOffset;

	DrawString(&source, p_destRect, m_font, &m_string, m_wrapWidth, m_style->m_centered);
	return NULL;
}
