#ifndef GOLRASTERIZERS1_H
#define GOLRASTERIZERS1_H

#include "golrasterizers_shared.h"
#include "surface/gold3dtexture.h"

void SelectSoftwareRasterizers(GolSoftwareRenderer* p_renderer);
void SetSoftwareRasterizerMipmap(GolSoftwareRenderer* p_renderer, MipmapLevel* p_mipmap);

void DrawSpan555Flat();
void DrawSpan565Flat();
void DrawSpan555Gouraud();
void DrawSpan565Gouraud();
void DrawSpan16TextureGeneric();
void DrawSpan16PaletteGeneric();
void DrawSpan555Texture32Blend256();
void DrawSpan565Texture32Blend256();
void DrawSpan555Palette256Blend();
void DrawSpan555Palette256Blend();
void DrawSpan565Palette256Blend();
void DrawSpan555Palette256BlendColorKey();
void DrawSpan565Palette256BlendColorKey();
void DrawSpan555Palette256Modulated();
void DrawSpan565Palette256Modulated();
void DrawSpan555Palette256ModulatedMMX();
void DrawSpan565Palette256ModulatedMMX();
void DrawSpan16Palette256ColorKey();
void DrawSpan16Palette256();
void DrawSpan16Texture256ColorKey();
void DrawSpan16Texture256();
void DrawSpan555Texture32Blend128();
void DrawSpan565Texture32Blend128();
void DrawSpan555Palette128Blend();
void DrawSpan555Palette128Blend();
void DrawSpan565Palette128Blend();
void DrawSpan555Palette128BlendColorKey();
void DrawSpan565Palette128BlendColorKey();
void DrawSpan555Palette128Modulated();
void DrawSpan565Palette128Modulated();
void DrawSpan555Palette128ModulatedMMX();
void DrawSpan565Palette128ModulatedMMX();
void DrawSpan16Palette128ColorKey();
void DrawSpan16Palette128();
void DrawSpan16Texture128ColorKey();
void DrawSpan16Texture128();
void DrawSpan555Texture32Blend64();
void DrawSpan565Texture32Blend64();
void DrawSpan555Palette64Blend();
void DrawSpan565Palette64Blend();
void DrawSpan565Palette64Blend();
void DrawSpan555Palette64BlendColorKey();
void DrawSpan565Palette64BlendColorKey();
void DrawSpan555Palette64Modulated();
void DrawSpan565Palette64Modulated();
void DrawSpan555Palette64ModulatedMMX();
void DrawSpan565Palette64ModulatedMMX();
void DrawSpan16Palette64ColorKey();
void DrawSpan16Palette64();
void DrawSpan16Texture64ColorKey();
void DrawSpan16Texture64();
void DrawSpan555Texture32Blend32();
void DrawSpan565Texture32Blend32();
void DrawSpan555Palette32Blend();
void DrawSpan565Palette32Blend();
void DrawSpan565Palette32Blend();
void DrawSpan555Palette32BlendColorKey();
void DrawSpan565Palette32BlendColorKey();
void DrawSpan555Palette32Modulated();
void DrawSpan565Palette32Modulated();
void DrawSpan555Palette32ModulatedMMX();
void DrawSpan565Palette32ModulatedMMX();
void DrawSpan16Palette32ColorKey();
void DrawSpan16Palette32();
void DrawSpan16Texture32ColorKey();
void DrawSpan16Texture32();
void DrawSpan555Texture32Blend16();
void DrawSpan565Texture32Blend16();
void DrawSpan555Palette16Blend();
void DrawSpan565Palette16Blend();
void DrawSpan565Palette16Blend();
void DrawSpan555Palette16BlendColorKey();
void DrawSpan565Palette16BlendColorKey();
void DrawSpan555Palette16Modulated();
void DrawSpan565Palette16Modulated();
void DrawSpan555Palette16ModulatedMMX();
void DrawSpan565Palette16ModulatedMMX();
void DrawSpan16Palette16ColorKey();
void DrawSpan16Palette16();
void DrawSpan16Texture16ColorKey();
void DrawSpan16Texture16();
void DrawSpan555Texture32Blend8();
void DrawSpan565Texture32Blend8();
void DrawSpan555Palette8Blend();
void DrawSpan565Palette8Blend();
void DrawSpan565Palette8Blend();
void DrawSpan555Palette8BlendColorKey();
void DrawSpan565Palette8BlendColorKey();
void DrawSpan555Palette8Modulated();
void DrawSpan565Palette8Modulated();
void DrawSpan555Palette8ModulatedMMX();
void DrawSpan565Palette8ModulatedMMX();
void DrawSpan16Palette8ColorKey();
void DrawSpan16Palette8();
void DrawSpan16Texture8ColorKey();
void DrawSpan16Texture8();

void FUN_1003ba30(
	GolSoftwareRenderer* p_renderer,
	D3DTLVERTEX* p_vertex0,
	D3DTLVERTEX* p_vertex1,
	D3DTLVERTEX* p_vertex2
);
void FUN_1003c780(
	GolSoftwareRenderer* p_renderer,
	D3DTLVERTEX* p_vertex0,
	D3DTLVERTEX* p_vertex1,
	D3DTLVERTEX* p_vertex2
);
void FUN_1003cf40(
	GolSoftwareRenderer* p_renderer,
	D3DTLVERTEX* p_vertex0,
	D3DTLVERTEX* p_vertex1,
	D3DTLVERTEX* p_vertex2
);
void FUN_1003d700(
	GolSoftwareRenderer* p_renderer,
	D3DTLVERTEX* p_vertex0,
	D3DTLVERTEX* p_vertex1,
	D3DTLVERTEX* p_vertex2
);
void FUN_1003e590(
	GolSoftwareRenderer* p_renderer,
	D3DTLVERTEX* p_vertex0,
	D3DTLVERTEX* p_vertex1,
	D3DTLVERTEX* p_vertex2
);
void FUN_1003ee90(
	GolSoftwareRenderer* p_renderer,
	D3DTLVERTEX* p_vertex0,
	D3DTLVERTEX* p_vertex1,
	D3DTLVERTEX* p_vertex2
);
void DrawTriangle16Flat(
	GolSoftwareRenderer* p_renderer,
	D3DTLVERTEX* p_vertex0,
	D3DTLVERTEX* p_vertex1,
	D3DTLVERTEX* p_vertex2
);
void DrawTriangle555Gouraud(
	GolSoftwareRenderer* p_renderer,
	D3DTLVERTEX* p_vertex0,
	D3DTLVERTEX* p_vertex1,
	D3DTLVERTEX* p_vertex2
);
void DrawTriangle565Gouraud(
	GolSoftwareRenderer* p_renderer,
	D3DTLVERTEX* p_vertex0,
	D3DTLVERTEX* p_vertex1,
	D3DTLVERTEX* p_vertex2
);

#endif // GOLRASTERIZERS1_H
