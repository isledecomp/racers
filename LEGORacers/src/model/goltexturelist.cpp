#include "material/goltexturelist.h"

#include "golbmpfile.h"
#include "golstream.h"
#include "goltgafile.h"
#include "render/gold3drenderdevice.h"
#include "surface/gold3dtexture.h"

#include <string.h>

extern GolBmpFile g_bmpFile;
extern GolTgaFile g_tgaFile;

// FUNCTION: LEGORACERS 0x004146a0
void GolTextureList::LoadTextures()
{
	GolTextureSourceItem sourceItem;
	GolSurfaceFormat textureFormat;
	LegoChar textureName[sizeof(GolName) + 1];

	if (m_textureSource != NULL) {
		for (LegoU32 i = 0; i < m_itemCount; i++) {
			GolTexture* texture = GetItem(i);
			if (texture->GetPixelFlags() & GolSurface::c_lockRequestRead) {
				continue;
			}

			m_textureSource->GetTextureDefinition(i, &sourceItem);

			LegoU16 flags = sourceItem.m_flags;
			if (m_renderer->VTable0x110()) {
				flags |= GolTexture::c_textureFlagBit6;
			}
			if ((flags & GolTexture::c_textureFlagColorKeyed) &&
				(m_renderer->GetFlags() & GolD3DRenderDevice::c_flagBlackColorKey)) {
				flags |= GolTexture::c_textureFlagBlackColorKey;
			}

			texture->SetTextureFlags(flags);
			texture->SetTextureDefinition(sourceItem.m_mipmapCount, flags, sourceItem.m_colorKey);

			m_renderer->SelectTextureFormat(
				sourceItem.m_textureFormat,
				&textureFormat,
				texture->GetTextureFlags() & GolTexture::c_textureFlagColorKeyed
			);
			AllocateTexture(i, textureFormat, sourceItem.m_width, sourceItem.m_height);
			m_textureSource->OnTextureLoaded(i, 0, texture);
		}
		return;
	}

	if (m_nameTableEntry != NULL && g_hashTable != NULL) {
		g_hashTable->SetCurrentEntry(m_nameTableEntry);
	}

	for (LegoU32 i = 0; i < m_itemCount; i++) {
		GolD3DTexture* texture = GetItem(i);
		if (texture->GetPixelFlags() & GolSurface::c_lockRequestRead) {
			continue;
		}

		GolName sourceName;
		::memcpy(sourceName, texture->GetName(), sizeof(GolName));
		if (sourceName[0] == '\0') {
			continue;
		}
		::memcpy(textureName, sourceName, sizeof(GolName));
		textureName[sizeof(GolName)] = '\0';

		LegoU8 textureFlags = static_cast<LegoU8>(texture->m_textureFlags);
		GolImgFile* imageFile = &g_bmpFile;
		if (!(textureFlags & GolTexture::c_textureFlagBmpSource)) {
			imageFile = &g_tgaFile;
		}

		imageFile->Open(textureName);
		texture->LoadFromImgFile(*m_renderer, imageFile);
		imageFile->Destroy();
	}
}

// GLOBAL: LEGORACERS 0x004be390
LegoS32 g_resourceBinaryMode = TRUE;

// FUNCTION: LEGORACERS 0x00414840
LegoS32 SetResourceBinaryMode(LegoS32 p_binary)
{
	g_resourceBinaryMode = p_binary;
	return p_binary;
}
