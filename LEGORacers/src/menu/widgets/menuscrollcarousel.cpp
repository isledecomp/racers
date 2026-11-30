#include "menu/widgets/menuscrollcarousel.h"

#include "audio/soundgroupbinding.h"
#include "camera/golcamera.h"
#include "core/gol.h"
#include "golerror.h"
#include "menu/widgets/menucarouselnavigator.h"
#include "menu/widgets/menumodelcarousel.h"
#include "render/gold3drenderdevice.h"
#include "surface/golrendertarget.h"

DECOMP_SIZE_ASSERT(MenuScrollCarousel, 0x94)

// FUNCTION: LEGORACERS 0x0046d820
MenuScrollCarousel::MenuScrollCarousel()
{
	Reset();
}

// FUNCTION: LEGORACERS 0x0046d890
MenuScrollCarousel::~MenuScrollCarousel()
{
	Destroy();
	Reset();
}

// FUNCTION: LEGORACERS 0x0046d8f0
void MenuScrollCarousel::Reset()
{
	MenuCarousel::Reset();
	m_slotCount = 1;
	m_selectedChild = NULL;
	m_scrollPosition = 0.0f;
	m_scrollSpeed = 0.0f;
}

// FUNCTION: LEGORACERS 0x0046d920
void MenuScrollCarousel::SelectChild(MenuWidget* p_child)
{
	MenuWidget* child = m_firstChild;
	MenuWidget* current = m_selectedChild;
	LegoS32 index = 0;

	if (p_child != current) {
		m_selectedChild = NULL;

		while (child) {
			if (child == p_child) {
				m_selectedChild = child;
				m_selectedIndex = index;
				break;
			}

			child = child->GetNextSibling();
			index++;
		}

		if (!m_scrolling) {
			SnapToSelection();
		}
	}
}

// FUNCTION: LEGORACERS 0x0046d960
void MenuScrollCarousel::SetSelection(undefined4 p_index)
{
	m_selectedChild = GetChildByIndex(p_index);
	m_selectedIndex = p_index;
	if (!m_scrolling) {
		SnapToSelection();
	}
}

// FUNCTION: LEGORACERS 0x0046d990
void MenuScrollCarousel::SnapToSelection()
{
	m_offsetX = m_selectedChild->GetRect()->m_left;

	if (m_style->m_pageMode) {
		LegoS32 width = m_rect.m_right - m_rect.m_left;
		m_offsetX = (m_offsetX / width) * width;
	}
}

// FUNCTION: LEGORACERS 0x0046d9c0
void MenuScrollCarousel::AddItem(MenuWidget* p_item)
{
	p_item->SetParent(this);
	p_item->SetColor(&m_visualState);
	m_itemCount++;
	LayoutItem(p_item);

	if (m_itemCount == 1) {
		SetSelection(m_selectedIndex);
	}
}

// FUNCTION: LEGORACERS 0x0046da00
void MenuScrollCarousel::RemoveItem(MenuWidget* p_child)
{
	MenuWidget* child = p_child->GetNextSibling();
	p_child->RemoveFromParent();
	m_itemCount--;

	while (child) {
		LayoutItem(child);
		if (child == m_selectedChild) {
			SetSelection(m_selectedIndex - 1);
		}

		child = child->GetNextSibling();
	}
}

// FUNCTION: LEGORACERS 0x0046da40
MenuWidget* MenuScrollCarousel::RemoveItemByIndex(LegoS32 p_index)
{
	MenuWidget* child = GetChildByIndex(p_index);
	RemoveItem(child);

	return child;
}

// FUNCTION: LEGORACERS 0x0046da60
void MenuScrollCarousel::RemoveAllItems()
{
	while (m_itemCount) {
		RemoveItemByIndex(0);
	}
}
