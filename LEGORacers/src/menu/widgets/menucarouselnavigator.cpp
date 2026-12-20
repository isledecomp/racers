#include "menu/widgets/menucarouselnavigator.h"

#include "audio/soundgroupbinding.h"
#include "camera/golcamera.h"
#include "core/gol.h"
#include "golerror.h"
#include "menu/widgets/menumodelcarousel.h"
#include "menu/widgets/menuscrollcarousel.h"
#include "render/gold3drenderdevice.h"
#include "surface/golrendertarget.h"

DECOMP_SIZE_ASSERT(MenuCarouselNavigator, 0x94)

// FUNCTION: LEGORACERS 0x0046da80
void MenuCarouselNavigator::LayoutItem(MenuWidget* p_child)
{
	Rect rect = *p_child->GetRect();

	MenuStyleTable::CarouselStyle* style = m_style;
	LegoS32 width = rect.m_right;
	if (style->m_pageMode) {
		width = m_rect.m_right;
		width -= m_rect.m_left;
	}
	else {
		width -= rect.m_left;
	}

	Rect slot;
	MenuWidget* prev = p_child->GetPrevSibling();
	if (prev) {
		slot.m_left = prev->GetRect()->m_right;

		if (style->m_pageMode) {
			slot.m_left = ((slot.m_left + width - 1) / width) * width;
		}
	}
	else {
		slot.m_left = 0;
	}

	slot.m_top = rect.m_top;
	slot.m_bottom = rect.m_bottom;
	slot.m_right = slot.m_left + width;

	if (style->m_pageMode) {
		CenterRectIn(&slot, &rect);
	}
	else {
		rect = slot;
	}

	p_child->SetRect(&rect);
}

// FUNCTION: LEGORACERS 0x0046db40
void MenuCarouselNavigator::StartScroll(undefined4 p_distance)
{
	LegoS32 count = m_style->m_scrollDurationMs;

	m_scrollDurationMs = count;
	LegoFloat divisor = (LegoFloat) count;
	LegoFloat scrollSpeed = (LegoFloat) (LegoS32) p_distance;
	scrollSpeed /= divisor;
	m_animFlags |= 1;
	m_scrolling = 1;
	m_scrollSpeed = scrollSpeed;
	m_scrollPosition = (LegoFloat) m_offsetX;
}

// FUNCTION: LEGORACERS 0x0046db80
LegoS32 MenuCarouselNavigator::ScrollNext()
{
	if (!m_itemCount) {
		return 0;
	}

	if (!m_scrolling) {
		if (m_selectedIndex >= m_itemCount - 1 && !m_style->m_wrap) {
			m_soundGroupBinding->PlaySoundByIndex(m_style->m_soundIds[2]);
			return m_selectedIndex;
		}

		StartScroll(m_rect.m_right - m_rect.m_left);
		SetSelection(WrapIndex(m_selectedIndex + 1));
		m_soundGroupBinding->PlaySoundByIndex(m_style->m_soundIds[0]);
	}

	return m_selectedIndex;
}

// FUNCTION: LEGORACERS 0x0046dbf0
LegoS32 MenuCarouselNavigator::ScrollPrevious()
{
	if (!m_itemCount) {
		return 0;
	}

	if (m_scrolling) {
		return m_selectedIndex;
	}

	if (m_selectedIndex == 0 && !m_style->m_wrap) {
		m_soundGroupBinding->PlaySoundByIndex(m_style->m_soundIds[2]);
		return m_selectedIndex;
	}

	StartScroll(m_rect.m_left - m_rect.m_right);
	SetSelection(WrapIndex(m_selectedIndex - 1));
	m_soundGroupBinding->PlaySoundByIndex(m_style->m_soundIds[1]);

	return m_selectedIndex;
}

// FUNCTION: LEGORACERS 0x0046dc70
MenuWidget* MenuCarouselNavigator::DrawSelf(Rect* p_rect, Rect* p_destRect)
{
	Rect* lastChildRect = m_lastChild->GetRect();
	MenuWidget* child = m_firstChild;

	if (!m_style->m_wrap || !child) {
		return NULL;
	}

	do {
		child->Draw(p_rect, p_destRect);
		child = child->GetNextSibling();
	} while (child);

	LegoS32 width;
	if (m_style->m_pageMode) {
		width = m_rect.m_right - m_rect.m_left;
	}
	else {
		width = lastChildRect->m_right - lastChildRect->m_left;
	}

	LegoS32 savedLeft = m_offsetX;
	LegoS32 roundedExtent = ((lastChildRect->m_right + width - 1) / width) * width;

	if (width + savedLeft > roundedExtent) {
		m_offsetX = 0;

		Rect wrappedRect = *p_rect;
		Rect wrappedDestRect = *p_destRect;
		wrappedDestRect.m_left += roundedExtent - savedLeft;

		wrappedRect.m_left = 0;
		wrappedRect.m_right = wrappedDestRect.m_right - wrappedDestRect.m_left;

		for (child = m_firstChild; child; child = child->GetNextSibling()) {
			child->Draw(&wrappedRect, &wrappedDestRect);
		}

		m_offsetX = savedLeft;
	}

	return this;
}

// FUNCTION: LEGORACERS 0x0046dd80
undefined4 MenuCarouselNavigator::OnEvent(undefined4 p_elapsedMs)
{
	if (m_scrolling) {
		LegoS32 remaining = m_scrollDurationMs;

		if (remaining == 0) {
			m_scrolling = 0;
			m_animFlags &= 0xfe;
			SnapToSelection();

			if (m_notifyHandler) {
				m_notifyHandler->OnCarouselSettled(this);
			}

			return 0;
		}

		if (p_elapsedMs > (undefined4) remaining) {
			p_elapsedMs = remaining;
		}

		LegoFloat step = m_scrollSpeed;
		LegoFloat scaled = (LegoFloat) (LegoS32) p_elapsedMs;
		LegoFloat delta = step * scaled;

		m_scrollDurationMs = remaining - p_elapsedMs;
		m_scrollPosition = m_scrollPosition + delta;

		if (m_scrollPosition < 0.0f) {
			LegoS32 extent;
			if (m_style->m_pageMode) {
				LegoS32 left = m_rect.m_left;
				LegoS32 width = m_rect.m_right - left;
				extent = ((m_lastChild->GetRect()->m_right - left + m_rect.m_right - 1) / width) * width;
			}
			else {
				extent = m_lastChild->GetRect()->m_right;
			}

			m_scrollPosition = m_scrollPosition + (LegoFloat) extent;
		}

		m_offsetX = (LegoS32) m_scrollPosition;
	}

	return 0;
}
