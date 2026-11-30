#include "render/golrenderdevice.h"

#include "font/golfontlibrary.h"
#include "golmateriallibrary.h"
#include "golmath.h"
#include "golmodelentity.h"
#include "golscenenode.h"
#include "golsurfaceformat.h"
#include "goltransformbase.h"
#include "material/golimagelist.h"
#include "material/goltexturelist.h"

#include <float.h>
#include <string.h>

inline LegoFloat DotVectors(const GolVec3& p_left, const GolVec3& p_right)
{
	LegoFloat result = p_left.m_z;
	result *= p_right.m_z;
	LegoFloat y = p_left.m_y;
	y *= p_right.m_y;
	result += y;
	result += p_left.m_x * p_right.m_x;

	return result;
}

DECOMP_SIZE_ASSERT(GolRenderDevice::TexturedVertex, 0x18)
DECOMP_SIZE_ASSERT(GolRenderDevice::MaterialColor, 0x04)
DECOMP_SIZE_ASSERT(GolRenderDevice::Light, 0x10)
DECOMP_SIZE_ASSERT(GolViewFrustum::Plane, 0x10)
DECOMP_SIZE_ASSERT(GolViewFrustum, 0xcc)
DECOMP_SIZE_ASSERT(GolRenderDevice, 0x140)

#ifdef BUILDING_GOL
// GolDP's copy of this object starts its .rdata with a FLT_MAX nothing references (before the
// vtable); LEGORacers' copy has none (its .rdata starts with -511.5, 0x4af870).
// GLOBAL: GOLDP 0x10057334
extern const LegoFloat g_unk0x10057334 = FLT_MAX;
#endif

// FUNCTION: GOLDP 0x10028840
GolRenderDevice::GolRenderDevice()
{
	m_textureFormatIndex = 0;
	m_requestedRedBitCount = 0;
	m_requestedGrnBitCount = 0;
	m_requestedBluBitCount = 0;
	m_requestedAlpBitCount = 0;
	m_requestedIntensityBitCount = 0;
	m_requestedPaletteBitCount = 0;
	m_countTextureFormats = 0;
	m_textureFormats = NULL;
	m_textureLists = NULL;
	m_materialLists = NULL;
	m_imageLists = NULL;
	m_fontLists = NULL;
	m_nextDrawStateRenderer = NULL;
	m_currentCamera = NULL;
	m_flags = 0;
	m_alphaOverride = 0;
	::memset(&m_viewFrustum, 0, sizeof(m_viewFrustum));
	m_lightCount = 0;
	m_ambientColor = 0;
	::memset(&m_lights, 0, sizeof(m_lights));
	m_lights[0] = 0;
}

// FUNCTION: GOLDP 0x100288e0
GolRenderDevice::~GolRenderDevice()
{
	Destroy();
}

// FUNCTION: GOLDP 0x100288f0
void GolRenderDevice::Destroy()
{
	if (m_textureFormats != NULL) {
		delete[] m_textureFormats;
		m_textureFormats = NULL;
	}

	GolMaterialLibrary* amberHaze = m_materialLists;
	m_countTextureFormats = 0;
	m_textureFormatIndex = 0;
	m_requestedRedBitCount = 0;
	m_requestedGrnBitCount = 0;
	m_requestedBluBitCount = 0;
	m_requestedAlpBitCount = 0;
	m_requestedIntensityBitCount = 0;
	m_requestedPaletteBitCount = 0;

	while (amberHaze != NULL) {
		GolMaterialLibrary* next = amberHaze->GetNext();
		amberHaze->Clear();
		amberHaze = next;
	}

	GolTextureList* magentaRibbon = m_textureLists;
	while (magentaRibbon != NULL) {
		GolTextureList* next = magentaRibbon->GetNext();
		magentaRibbon->Clear();
		magentaRibbon = next;
	}

	GolImageList* hypnoticNoise = m_imageLists;
	while (hypnoticNoise != NULL) {
		GolImageList* next = hypnoticNoise->GetNext();
		hypnoticNoise->Clear();
		hypnoticNoise = next;
	}

	GolFontLibrary* cinderBasin = m_fontLists;
	while (cinderBasin != NULL) {
		GolFontLibrary* next = cinderBasin->GetNext();
		cinderBasin->Clear();
		cinderBasin = next;
	}
}

// FUNCTION: GOLDP 0x10028980
void GolRenderDevice::ReleaseResources()
{
	if (m_textureFormats != NULL) {
		delete[] m_textureFormats;
		m_textureFormats = NULL;
	}

	GolMaterialLibrary* materialList = m_materialLists;
	m_countTextureFormats = 0;
	while (materialList != NULL) {
		materialList->ReleaseMaterials();
		materialList = materialList->GetNext();
	}

	GolTextureList* textureList = m_textureLists;
	while (textureList != NULL) {
		textureList->ReleaseTextures();
		textureList = textureList->GetNext();
	}

	GolImageList* imageList = m_imageLists;
	while (imageList != NULL) {
		imageList->ReleaseImages();
		imageList = imageList->GetNext();
	}

	GolFontLibrary* fontList = m_fontLists;
	while (fontList != NULL) {
		fontList->ReleaseFontSurfaces();
		fontList = fontList->GetNext();
	}

	m_textureFormatIndex = 0;
	m_requestedRedBitCount = 0;
	m_requestedGrnBitCount = 0;
	m_requestedBluBitCount = 0;
	m_requestedAlpBitCount = 0;
	m_requestedIntensityBitCount = 0;
	m_requestedPaletteBitCount = 0;
}

// FUNCTION: GOLDP 0x10028a10
LegoS32 GolRenderDevice::RestoreResources()
{
	GolImageList* imageList = m_imageLists;
	while (imageList != NULL) {
		imageList->RestoreImages();
		imageList = imageList->GetNext();
	}

	GolTextureList* textureList = m_textureLists;
	while (textureList != NULL) {
		textureList->RestoreTextures();
		textureList = textureList->GetNext();
	}

	GolMaterialLibrary* materialList = m_materialLists;
	while (materialList != NULL) {
		materialList->RestoreMaterials();
		materialList = materialList->GetNext();
	}

	GolFontLibrary* fontList = m_fontLists;
	while (fontList != NULL) {
		fontList->RefreshFontSurfaces();
		fontList = fontList->GetNext();
	}

	return 0;
}

// FUNCTION: GOLDP 0x10028a70
void GolRenderDevice::AddFontList(GolFontLibrary* p_param)
{
	p_param->SetNext(m_fontLists);
	m_fontLists = p_param;
}

// FUNCTION: GOLDP 0x10028a80
void GolRenderDevice::RemoveFontList(GolFontLibrary* p_param)
{
	GolFontLibrary* node = m_fontLists;

	if (node != NULL) {
		if (p_param == node) {
			m_fontLists = node->GetNext();
			return;
		}

		GolFontLibrary* previous = node;
		node = node->GetNext();

		while (node != NULL) {
			if (node == p_param) {
				previous->SetNext(node->GetNext());
				node->SetNext(NULL);
				return;
			}

			previous = node;
			node = node->GetNext();
		}
	}
}

// FUNCTION: GOLDP 0x10028ad0
void GolRenderDevice::AddImageList(GolImageList* p_param)
{
	p_param->SetNext(m_imageLists);
	m_imageLists = p_param;
}

// FUNCTION: GOLDP 0x10028ae0
void GolRenderDevice::RemoveImageList(GolImageList* p_param)
{
	GolImageList* node = m_imageLists;

	if (node != NULL) {
		if (p_param == node) {
			m_imageLists = node->GetNext();
			return;
		}

		GolImageList* previous = node;
		node = node->GetNext();

		while (node != NULL) {
			if (node == p_param) {
				previous->SetNext(node->GetNext());
				node->SetNext(NULL);
				return;
			}

			previous = node;
			node = node->GetNext();
		}
	}
}

// FUNCTION: GOLDP 0x10028b30
void GolRenderDevice::AddTextureList(GolTextureList* p_param)
{
	p_param->SetNext(m_textureLists);
	m_textureLists = p_param;
}

// FUNCTION: GOLDP 0x10028b40
void GolRenderDevice::RemoveTextureList(GolTextureList* p_param)
{
	GolTextureList* node = m_textureLists;

	if (node != NULL) {
		if (p_param == node) {
			m_textureLists = node->GetNext();
			return;
		}

		GolTextureList* previous = node;
		node = node->GetNext();

		while (node != NULL) {
			if (node == p_param) {
				previous->SetNext(node->GetNext());
				node->SetNext(NULL);
				return;
			}

			previous = node;
			node = node->GetNext();
		}
	}
}

// FUNCTION: LEGORACERS 0x00413170
GolFont* GolRenderDevice::FindFontByName(const LegoChar* p_name)
{
	GolFontLibrary* node = m_fontLists;

	while (node != NULL) {
		if (node->GetNameEntries() != NULL) {
			GolFont* value = static_cast<GolFont*>(node->GetName(p_name));
			if (value != NULL) {
				return value;
			}
		}

		node = node->GetNext();
	}

	return NULL;
}

// FUNCTION: LEGORACERS 0x004131a0
GolImage* GolRenderDevice::FindImageByName(const LegoChar* p_name)
{
	GolImageList* node = m_imageLists;

	while (node != NULL) {
		if (node->GetNameEntries() != NULL) {
			GolImage* value = static_cast<GolImage*>(node->GetName(p_name));
			if (value != NULL) {
				return value;
			}
		}

		node = node->GetNext();
	}

	return NULL;
}

// FUNCTION: GOLDP 0x10028b90
// FUNCTION: LEGORACERS 0x004131d0
GolTexture* GolRenderDevice::FindTextureByName(const LegoChar* p_name)
{
	GolTextureList* node = m_textureLists;

	while (node != NULL) {
		if (node->GetNameEntries() != NULL) {
			GolTexture* value = static_cast<GolTexture*>(node->GetName(p_name));
			if (value != NULL) {
				return value;
			}
		}

		node = node->GetNext();
	}

	return NULL;
}

// FUNCTION: GOLDP 0x10028bc0
void GolRenderDevice::AddMaterialList(GolMaterialLibrary* p_param)
{
	p_param->SetNext(m_materialLists);
	m_materialLists = p_param;
}

// FUNCTION: GOLDP 0x10028bd0
void GolRenderDevice::RemoveMaterialList(GolMaterialLibrary* p_param)
{
	GolMaterialLibrary* node = m_materialLists;

	if (node != NULL) {
		if (p_param == node) {
			m_materialLists = node->GetNext();
			return;
		}

		GolMaterialLibrary* previous = node;
		node = node->GetNext();

		while (node != NULL) {
			if (node == p_param) {
				previous->SetNext(node->GetNext());
				node->SetNext(NULL);
				return;
			}

			previous = node;
			node = node->GetNext();
		}
	}
}

// FUNCTION: GOLDP 0x10028c20
// FUNCTION: LEGORACERS 0x00413200
GolMaterial* GolRenderDevice::FindMaterialByName(const LegoChar* p_name)
{
	GolMaterialLibrary* node = m_materialLists;

	while (node != NULL) {
		if (node->GetNameEntries() != NULL) {
			GolMaterial* value = static_cast<GolMaterial*>(node->GetName(p_name));
			if (value != NULL) {
				return value;
			}
		}

		node = node->GetNext();
	}

	return NULL;
}

// FUNCTION: GOLDP 0x10028c50
void GolRenderDevice::SelectTextureFormat(
	const GolSurfaceFormat& p_requestedTextureFormat,
	GolSurfaceFormat* p_actualTextureFormat,
	LegoBool32
)
{
	struct ChannelBitCounts {
		LegoU32 m_intensity; // 0x00
		LegoU32 m_alpha;     // 0x04
		LegoU32 m_red;       // 0x08
		LegoU32 m_green;     // 0x0c
		LegoU32 m_blue;      // 0x10
		LegoU32 m_palette;   // 0x14
	} bits;

	LegoU32 i;

	bits.m_red = p_requestedTextureFormat.GetRedBitCount();
	bits.m_green = p_requestedTextureFormat.GetGreenBitCount();
	bits.m_blue = p_requestedTextureFormat.GetBlueBitCount();
	bits.m_alpha = p_requestedTextureFormat.GetAlphaBitCount();
	bits.m_intensity = p_requestedTextureFormat.GetIntensityBitCount();
	bits.m_palette = p_requestedTextureFormat.GetPaletteBitCount();
	LegoU32 bpp = p_requestedTextureFormat.m_bitsPerPixel;

	if (m_requestedRedBitCount == bits.m_red && m_requestedGrnBitCount == bits.m_green &&
		m_requestedBluBitCount == bits.m_blue && m_requestedAlpBitCount == bits.m_alpha &&
		m_requestedIntensityBitCount == bits.m_intensity && m_requestedPaletteBitCount == bits.m_palette) {
		*p_actualTextureFormat = m_textureFormats[m_textureFormatIndex];
		return;
	}

	m_requestedRedBitCount = bits.m_red;
	m_requestedGrnBitCount = bits.m_green;
	m_requestedBluBitCount = bits.m_blue;
	m_requestedAlpBitCount = bits.m_alpha;
	m_requestedIntensityBitCount = bits.m_intensity;
	m_requestedPaletteBitCount = bits.m_palette;

	if (bits.m_alpha != 0) {
		if (bits.m_palette != 0) {
			for (i = 0; i < m_countTextureFormats; i++) {
				if (m_textureFormats[i].m_bitsPerPixel == bpp &&
					m_textureFormats[i].GetPaletteBitCount() == bits.m_palette &&
					m_textureFormats[i].GetAlphaBitCount() == bits.m_alpha) {
					*p_actualTextureFormat = m_textureFormats[i];
					m_textureFormatIndex = i;
					return;
				}
			}
		}
		else if (bits.m_intensity != 0) {
			for (i = 0; i < m_countTextureFormats; i++) {
				if (m_textureFormats[i].m_bitsPerPixel == bpp &&
					m_textureFormats[i].GetIntensityBitCount() == bits.m_intensity &&
					m_textureFormats[i].GetAlphaBitCount() == bits.m_alpha) {
					*p_actualTextureFormat = m_textureFormats[i];
					m_textureFormatIndex = i;
					return;
				}
			}
		}
		else {
			for (i = 0; i < m_countTextureFormats; i++) {
				if (m_textureFormats[i].m_bitsPerPixel == bpp && m_textureFormats[i].GetRedBitCount() == bits.m_red &&
					m_textureFormats[i].GetGreenBitCount() == bits.m_green &&
					m_textureFormats[i].GetBlueBitCount() == bits.m_blue &&
					m_textureFormats[i].GetAlphaBitCount() == bits.m_alpha) {
					*p_actualTextureFormat = m_textureFormats[i];
					m_textureFormatIndex = i;
					return;
				}
			}
		}
	}
	else {
		if (bits.m_palette != 0) {
			for (i = 0; i < m_countTextureFormats; i++) {
				if (m_textureFormats[i].m_bitsPerPixel == bpp &&
					m_textureFormats[i].GetPaletteBitCount() == bits.m_palette) {
					*p_actualTextureFormat = m_textureFormats[i];
					m_textureFormatIndex = i;
					return;
				}
			}
		}
		else if (bits.m_intensity != 0) {
			for (i = 0; i < m_countTextureFormats; i++) {
				if (m_textureFormats[i].m_bitsPerPixel == bpp &&
					m_textureFormats[i].GetIntensityBitCount() == bits.m_intensity) {
					*p_actualTextureFormat = m_textureFormats[i];
					m_textureFormatIndex = i;
					return;
				}
			}
		}
		else {
			for (i = 0; i < m_countTextureFormats; i++) {
				if (m_textureFormats[i].m_bitsPerPixel == bpp &&
					m_textureFormats[i].m_redBitMask == p_requestedTextureFormat.m_redBitMask &&
					m_textureFormats[i].m_grnBitMask == p_requestedTextureFormat.m_grnBitMask &&
					m_textureFormats[i].m_bluBitMask == p_requestedTextureFormat.m_bluBitMask) {
					*p_actualTextureFormat = m_textureFormats[i];
					m_textureFormatIndex = i;
					return;
				}
			}

			for (i = 0; i < m_countTextureFormats; i++) {
				if (m_textureFormats[i].m_bitsPerPixel == bpp && m_textureFormats[i].GetRedBitCount() == bits.m_red &&
					m_textureFormats[i].GetGreenBitCount() == bits.m_green &&
					m_textureFormats[i].GetBlueBitCount() == bits.m_blue) {
					*p_actualTextureFormat = m_textureFormats[i];
					m_textureFormatIndex = i;
					return;
				}
			}
		}
	}

	if (bits.m_alpha != 0) {
		if (bits.m_palette != 0) {
			for (i = 0; i < m_countTextureFormats; i++) {
				if (m_textureFormats[i].m_bitsPerPixel > bpp &&
					m_textureFormats[i].GetPaletteBitCount() >= bits.m_palette &&
					m_textureFormats[i].GetAlphaBitCount() >= bits.m_alpha) {
					*p_actualTextureFormat = m_textureFormats[i];
					m_textureFormatIndex = i;
					return;
				}
			}

			for (i = 0; i < m_countTextureFormats; i++) {
				if (m_textureFormats[i].m_bitsPerPixel >= 16 && m_textureFormats[i].GetRedBitCount() >= 5 &&
					m_textureFormats[i].GetGreenBitCount() >= 5 && m_textureFormats[i].GetBlueBitCount() >= 5 &&
					m_textureFormats[i].GetAlphaBitCount() >= bits.m_alpha) {
					*p_actualTextureFormat = m_textureFormats[i];
					m_textureFormatIndex = i;
					return;
				}
			}
		}
		else if (bits.m_intensity != 0) {
			for (i = 0; i < m_countTextureFormats; i++) {
				if (m_textureFormats[i].m_bitsPerPixel > bpp &&
					m_textureFormats[i].GetIntensityBitCount() >= bits.m_intensity &&
					m_textureFormats[i].GetAlphaBitCount() >= bits.m_alpha) {
					*p_actualTextureFormat = m_textureFormats[i];
					m_textureFormatIndex = i;
					return;
				}
			}

			for (i = 0; i < m_countTextureFormats; i++) {
				if (m_textureFormats[i].m_bitsPerPixel > bpp) {
					LegoU32 intensity = bits.m_intensity;
					if (m_textureFormats[i].GetRedBitCount() >= intensity &&
						m_textureFormats[i].GetGreenBitCount() >= intensity &&
						m_textureFormats[i].GetBlueBitCount() >= intensity &&
						m_textureFormats[i].GetAlphaBitCount() >= bits.m_alpha) {
						*p_actualTextureFormat = m_textureFormats[i];
						m_textureFormatIndex = i;
						return;
					}
				}
			}
		}
		else {
			for (i = 0; i < m_countTextureFormats; i++) {
				if (m_textureFormats[i].m_bitsPerPixel > bpp && m_textureFormats[i].GetRedBitCount() >= bits.m_red &&
					m_textureFormats[i].GetGreenBitCount() >= bits.m_green &&
					m_textureFormats[i].GetBlueBitCount() >= bits.m_blue &&
					m_textureFormats[i].GetAlphaBitCount() >= bits.m_alpha) {
					*p_actualTextureFormat = m_textureFormats[i];
					m_textureFormatIndex = i;
					return;
				}
			}
		}
	}
	else {
		if (bits.m_palette != 0) {
			if (bits.m_palette < 8) {
				for (i = 0; i < m_countTextureFormats; i++) {
					if (m_textureFormats[i].m_bitsPerPixel < 16 &&
						m_textureFormats[i].GetPaletteBitCount() >= bits.m_palette) {
						*p_actualTextureFormat = m_textureFormats[i];
						m_textureFormatIndex = i;
						return;
					}
				}
			}

			for (i = 0; i < m_countTextureFormats; i++) {
				if (m_textureFormats[i].m_bitsPerPixel == 16 && m_textureFormats[i].GetRedBitCount() >= 5 &&
					m_textureFormats[i].GetGreenBitCount() >= 5 && m_textureFormats[i].GetBlueBitCount() >= 5) {
					*p_actualTextureFormat = m_textureFormats[i];
					m_textureFormatIndex = i;
					return;
				}
			}
		}
		else if (bits.m_intensity != 0) {
			for (i = 0; i < m_countTextureFormats; i++) {
				if (m_textureFormats[i].m_bitsPerPixel > bpp &&
					m_textureFormats[i].GetIntensityBitCount() >= bits.m_intensity) {
					*p_actualTextureFormat = m_textureFormats[i];
					m_textureFormatIndex = i;
					return;
				}
			}

			for (i = 0; i < m_countTextureFormats; i++) {
				if (m_textureFormats[i].m_bitsPerPixel > bpp &&
					m_textureFormats[i].GetRedBitCount() >= bits.m_intensity &&
					m_textureFormats[i].GetGreenBitCount() >= bits.m_intensity &&
					m_textureFormats[i].GetBlueBitCount() >= bits.m_intensity) {
					*p_actualTextureFormat = m_textureFormats[i];
					m_textureFormatIndex = i;
					return;
				}
			}
		}
		else {
			for (i = 0; i < m_countTextureFormats; i++) {
				if (m_textureFormats[i].m_bitsPerPixel > bpp && m_textureFormats[i].GetRedBitCount() >= bits.m_red &&
					m_textureFormats[i].GetGreenBitCount() >= bits.m_green &&
					m_textureFormats[i].GetBlueBitCount() >= bits.m_blue) {
					*p_actualTextureFormat = m_textureFormats[i];
					m_textureFormatIndex = i;
					return;
				}
			}
		}
	}

	if (bits.m_alpha != 0) {
		if (bits.m_alpha >= 4) {
			for (i = 0; i < m_countTextureFormats; i++) {
				if (m_textureFormats[i].GetAlphaBitCount() >= 4) {
					*p_actualTextureFormat = m_textureFormats[i];
					m_textureFormatIndex = i;
					return;
				}
			}
		}

		for (i = 0; i < m_countTextureFormats; i++) {
			if (m_textureFormats[i].GetAlphaBitCount() != 0) {
				*p_actualTextureFormat = m_textureFormats[i];
				m_textureFormatIndex = i;
				return;
			}
		}
	}
	else {
		for (i = 0; i < m_countTextureFormats; i++) {
			if (m_textureFormats[i].m_bitsPerPixel >= 15 && m_textureFormats[i].GetRedBitCount() >= 5 &&
				m_textureFormats[i].GetGreenBitCount() >= 5 && m_textureFormats[i].GetBlueBitCount() >= 5) {
				*p_actualTextureFormat = m_textureFormats[i];
				m_textureFormatIndex = i;
				return;
			}
		}
	}

	for (i = 0; i < m_countTextureFormats; i++) {
		if (m_textureFormats[i].m_bitsPerPixel == bpp) {
			*p_actualTextureFormat = m_textureFormats[i];
			m_textureFormatIndex = i;
			return;
		}
	}

	for (i = 0; i < m_countTextureFormats; i++) {
		if (m_textureFormats[i].m_bitsPerPixel > bpp) {
			*p_actualTextureFormat = m_textureFormats[i];
			m_textureFormatIndex = i;
			return;
		}
	}

	*p_actualTextureFormat = m_textureFormats[0];
	m_textureFormatIndex = 0;
	m_requestedRedBitCount = 0;
	m_requestedGrnBitCount = 0;
	m_requestedBluBitCount = 0;
	m_requestedAlpBitCount = 0;
	m_requestedIntensityBitCount = 0;
	m_requestedPaletteBitCount = 0;
}

// FUNCTION: GOLDP 0x10029500
void GolRenderDevice::DrawModelEntityEnvironmentMapped(GolWorldEntity* p_model)
{
	GolWorldEntity::ResultStruct result;
	p_model->ComputeVisibility(m_viewFrustum, &result);
	if (!result.m_visibility) {
		return;
	}

	GolVec3 localRight;
	GolVec3 localForward;
	GolVec3 worldRight;
	GolVec3 worldForward;
	GolVec2 uv;
	GolSceneNode* node = static_cast<GolModelEntity*>(p_model)->GetSceneNode(result.m_lodIndex);
	if (node == NULL) {
		p_model->GetAxes(&localRight, &localForward);
	}
	else {
		static_cast<GolModelEntity*>(p_model)->ApplyPartAnimation(result.m_lodIndex);
		node->GetTransform(0)->GetRightDirection(&worldRight, &worldForward);
		p_model->RotateToWorld(worldRight, &localRight);
		p_model->RotateToWorld(worldForward, &localForward);
	}

	LegoFloat u;
	LegoFloat v;
	if (localRight.m_x == 0.0f && localRight.m_y == 0.0f) {
		u = 0.0f;
		v = 0.5f;
	}
	else {
		uv.m_x = localRight.m_x;
		uv.m_y = localRight.m_y;
		GolMath::NormalizeVector2(uv, &uv);

		u = g_arcCosineTable[static_cast<LegoS32>((uv.m_x + 1.0f) * 511.5f)] * 0.31830987f;
		u *= 0.5f;
		if (uv.m_y < 0.0f) {
			u = 1.0f - u;
		}

		v = g_arcCosineTable[static_cast<LegoS32>((localForward.m_z + 1.0f) * 511.5f)] * 0.31830987f;
	}

	DrawModelEntityWithUvOffset(p_model, u, v);
}

// FUNCTION: GOLDP 0x10029680
void GolRenderDevice::DrawModelEntityWithUvAxes(
	GolWorldEntity* p_model,
	const GolVec3* p_uAxis,
	const GolVec3* p_vAxis,
	const GolVec3* p_normal
)
{
	GolWorldEntity::ResultStruct result;
	p_model->ComputeVisibility(m_viewFrustum, &result);
	if (!result.m_visibility) {
		return;
	}

	GolVec3 localRight;
	GolVec3 localForward;
	p_model->GetAxes(&localRight, &localForward);

	LegoFloat normalDotRight = DotVectors(*p_normal, localRight);
	GolVec3 scaledNormal;
	scaledNormal.m_x = normalDotRight * p_normal->m_x;
	LegoFloat scaledY = p_normal->m_y;
	scaledY *= normalDotRight;
	scaledNormal.m_y = scaledY;
	scaledNormal.m_z = normalDotRight * p_normal->m_z;
	GolVec3 projectedRight;
	projectedRight.m_x = localRight.m_x - scaledNormal.m_x;
	projectedRight.m_y = localRight.m_y - scaledNormal.m_y;
	projectedRight.m_z = localRight.m_z - scaledNormal.m_z;

	LegoFloat u;
	LegoFloat v;
	if (projectedRight.m_x == 0.0f && projectedRight.m_y == 0.0f && projectedRight.m_z == 0.0f) {
		u = 0.0f;
		v = 0.5f;
	}
	else {
		GolMath::NormalizeVector3(projectedRight, &projectedRight);
		LegoFloat uDot = DotVectors(*p_uAxis, projectedRight);
		u = g_arcCosineTable[static_cast<LegoS32>((uDot + 1.0f) * 511.5f)] * 0.31830987f;
		u *= 0.5f;

		LegoFloat vAxisDot = DotVectors(*p_vAxis, projectedRight);
		if (vAxisDot < 0.0f) {
			u = 1.0f - u;
		}

		LegoFloat normalDotForward = DotVectors(*p_normal, localForward);
		v = g_arcCosineTable[static_cast<LegoS32>((normalDotForward + 1.0f) * 511.5f)] * 0.31830987f;
	}

	DrawModelEntityWithUvOffset(p_model, u, v);
}

// FUNCTION: GOLDP 0x10029840
void GolRenderDevice::DrawModelEntityWithUvOffset(GolWorldEntity* p_param1, LegoFloat p_param2, LegoFloat p_param3)
{
	DrawModelEntity(p_param1);
}

// FUNCTION: GOLDP 0x10029850
void GolRenderDevice::SetAlphaOverride(undefined4 p_alpha, undefined4 p_flags)
{
	m_flags |= c_flagAlphaOverride;
	m_alphaOverride = p_alpha;
	m_alphaOverrideFlags = p_flags;
}

// FUNCTION: GOLDP 0x10029870
void GolRenderDevice::ClearAlphaOverride()
{
	m_flags &= ~c_flagAlphaOverride;
}

// FUNCTION: GOLDP 0x10029880
void GolRenderDevice::SetColorOverride(const ColorRGBA& p_param)
{
	m_colorOverride = p_param;
	m_flags |= c_flagColorOverride;
}

// FUNCTION: GOLDP 0x100298a0
void GolRenderDevice::ClearColorOverride()
{
	m_flags &= ~c_flagColorOverride;
}

// FUNCTION: GOLDP 0x100298b0
void GolRenderDevice::ClearLights()
{
	m_flags &= ~c_flagLightingEnabled;
	m_lightCount = 0;
	m_ambientColor = 0;
	m_lights[0] = 0;
}

// FUNCTION: GOLDP 0x100298d0
void GolRenderDevice::SetAmbient(const MaterialColor* p_param)
{
	m_flags |= c_flagLightingEnabled;
	m_ambientColor = p_param;
}

// FUNCTION: GOLDP 0x100298f0
void GolRenderDevice::AddLight(const Light* p_param)
{
	if (m_lightCount < 7) {
		m_flags |= c_flagLightingEnabled;
		m_lights[m_lightCount] = p_param;
		m_lightCount++;
	}
}

// FUNCTION: GOLDP 0x10029930
void GolRenderDevice::VTable0x44()
{
	m_flags |= c_flagBit18;
}

// FUNCTION: GOLDP 0x10029940
void GolRenderDevice::VTable0x48()
{
	m_flags &= ~c_flagBit18;
}

// FUNCTION: GOLDP 0x10029960
void GolRenderDevice::SetRenderTarget(GolRenderTarget* p_param1, undefined4 p_param2)
{
	BeginFrame(p_param2);
}

// FUNCTION: GOLDP 0x10029970
void GolRenderDevice::DetachCamera()
{
	m_currentCamera = 0;
}

// FUNCTION: GOLDP 0x10029920 FOLDED
void GolRenderDevice::VTable0x38()
{
	// empty
}

// FUNCTION: GOLDP 0x10029920 FOLDED
void GolRenderDevice::DisableMipmaps()
{
	// empty
}

// FUNCTION: GOLDP 0x10029950 FOLDED
GolRenderTarget* GolRenderDevice::CreateRenderTarget(undefined2, undefined2)
{
	return NULL;
}

// FUNCTION: GOLDP 0x1002c020 FOLDED
void GolRenderDevice::DestroyRenderTarget(GolRenderTarget*)
{
	// empty
}

// FUNCTION: GOLDP 0x10029920 FOLDED
void GolRenderDevice::ApplyLights()
{
	// empty
}

// FUNCTION: GOLDP 0x100294f0 FOLDED
void GolRenderDevice::DrawCollidableEntityWithState(GolModelEntity*, GolD3DRenderState*, undefined4)
{
	// empty
}

// FUNCTION: GOLDP 0x100294f0 FOLDED
void GolRenderDevice::DrawModelEntityWithState(GolModelEntity*, GolD3DRenderState*, undefined4)
{
	// empty
}

// FUNCTION: GOLDP 0x100294f0 FOLDED
void GolRenderDevice::DrawCollidableEntityWithScopedState(GolModelEntity*, GolD3DRenderState*, undefined4)
{
	// empty
}

// FUNCTION: GOLDP 0x100294f0 FOLDED
void GolRenderDevice::DrawModelEntityWithScopedState(GolModelEntity*, GolD3DRenderState*, undefined4)
{
	// empty
}

// FUNCTION: GOLDP 0x1002c010 FOLDED
void GolRenderDevice::SetViewportRect(LegoS32 p_unk0x04, const LegoFloat* p_unk0x08)
{
	// empty
}

// FUNCTION: GOLDP 0x1002c010 FOLDED
void GolRenderDevice::DrawModelEntityLodMirrored(GolModelEntity*, undefined4)
{
	// empty
}

// FUNCTION: GOLDP 0x1002c010 FOLDED
void GolRenderDevice::DrawModelEntityLod(GolModelEntity*, undefined4)
{
	// empty
}

// FUNCTION: GOLDP 0x1002c020 FOLDED
void GolRenderDevice::EnableMipmaps(LegoU32)
{
	// empty
}

// FUNCTION: GOLDP 0x10029920 FOLDED
void GolRenderDevice::EnableWireframe()
{
	// empty
}

// FUNCTION: GOLDP 0x10029920 FOLDED
void GolRenderDevice::DisableWireframe()
{
	// empty
}

// FUNCTION: GOLDP 0x1002c020 FOLDED
void GolRenderDevice::SelectViewport(undefined4)
{
	// empty
}

// FUNCTION: GOLDP 0x10029920 FOLDED
void GolRenderDevice::VTable0xf4()
{
	// empty
}
