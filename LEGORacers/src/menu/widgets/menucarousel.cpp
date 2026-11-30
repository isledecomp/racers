#include "menu/widgets/menucarousel.h"

#include "audio/soundgroupbinding.h"
#include "camera/golcamera.h"
#include "core/gol.h"
#include "golerror.h"
#include "menu/widgets/menucarouselnavigator.h"
#include "menu/widgets/menumodelcarousel.h"
#include "menu/widgets/menuscrollcarousel.h"
#include "render/gold3drenderdevice.h"
#include "surface/golrendertarget.h"

DECOMP_SIZE_ASSERT(MenuCarousel, 0x78)
DECOMP_SIZE_ASSERT(MenuCarousel::CreateParams, 0x38)

// 28 zero bytes nothing references, first in this object's .rdata in the original.
// GLOBAL: LEGORACERS 0x004b23d4
extern const LegoU32 g_unk0x004b23d4[7] = {0};

// FUNCTION: LEGORACERS 0x0046c880
MenuCarousel::MenuCarousel()
{
	Reset();
}

// FUNCTION: LEGORACERS 0x0046c8f0
MenuCarousel::~MenuCarousel()
{
	Destroy();
	Reset();
}

// FUNCTION: LEGORACERS 0x0046c950
void MenuCarousel::Reset()
{
	m_selectedIndex = 0;
	m_itemCount = 0;
	m_slotCount = 0;
	m_style = NULL;
	m_scrolling = 0;
	m_scrollDurationMs = 0;
	MenuWidget::Reset();
}

// FUNCTION: LEGORACERS 0x0046c970
LegoBool32 MenuCarousel::Create(CreateParams* p_createParams, MenuStyleTable::CarouselStyle* p_styleEntry)
{
	Destroy();
	m_style = p_styleEntry;
	m_soundGroupBinding = p_createParams->m_soundGroupBinding;

	return CreateWidget(p_createParams);
}

// FUNCTION: LEGORACERS 0x0046c9a0
LegoS32 MenuCarousel::WrapIndex(LegoS32 p_index)
{
	if (p_index >= 0) {
		return p_index % m_itemCount;
	}

	return m_itemCount + p_index;
}

// FUNCTION: LEGORACERS 0x0046c9c0
void MenuCarousel::SetColor(VisualStateColor* p_visualState)
{
	for (MenuWidget* child = m_firstChild; child; child = child->GetNextSibling()) {
		child->SetColor(p_visualState);
	}

	MenuWidget::SetColor(p_visualState);
}

// FUNCTION: LEGORACERS 0x0046c9f0 FOLDED
void MenuCarousel::SetItemColors(VisualStateColor*, VisualStateColor*)
{
}

// FUNCTION: LEGORACERS 0x0046c9f0 FOLDED
void MenuCarousel::SetFocusedItemColors(VisualStateColor*, VisualStateColor*)
{
}
