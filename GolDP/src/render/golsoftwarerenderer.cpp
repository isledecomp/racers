#include "render/golsoftwarerenderer.h"

#include "golcpu.h"
#include "golmaterial.h"
#include "render/golrasterizers1.h"
#include "render/golrasterizers2.h"
#include "surface/gold3dtexture.h"

#include <stdlib.h>

DECOMP_SIZE_ASSERT(GolSoftwareRenderer, 0x58)
DECOMP_SIZE_ASSERT(GolSoftwareRenderer::RasterizerPipeline, 0x10)
DECOMP_SIZE_ASSERT(GolSoftwareRenderer::TriangleCommand, 0x14)
DECOMP_SIZE_ASSERT(GolSoftwareRenderer::TriangleCommand::SortKey, 0x04)

// FUNCTION: GOLDP 0x10029920 FOLDED
void NoopSpanRasterizer()
{
	// empty
}

static void NoopTriangleRasterizer(GolSoftwareRenderer*, D3DTLVERTEX*, D3DTLVERTEX*, D3DTLVERTEX*);

LegoU8 __fastcall BucketCommandsBySortByte0(
	GolSoftwareRenderer::TriangleCommand** p_buckets,
	GolSoftwareRenderer::TriangleCommand* p_command
);

LegoS32 __fastcall BucketCommandArrayBySortByte0(
	GolSoftwareRenderer::TriangleCommand** p_buckets,
	GolSoftwareRenderer::TriangleCommand* p_command,
	LegoS32 p_count
);

static LegoU8 GetSoftwareTextureSizeCode(const MipmapLevel* p_level)
{
	if (p_level == NULL || p_level->m_width != p_level->m_height) {
		return 0;
	}

	switch (p_level->m_width) {
	case 8:
		return 3;
	case 16:
		return 4;
	case 32:
		return 5;
	case 64:
		return 6;
	case 128:
		return 7;
	case 256:
		return 8;
	default:
		return 0;
	}
}

#ifdef COMPAT_MODE

LegoU8 __fastcall BucketCommandsBySortByte3(
	GolSoftwareRenderer::TriangleCommand** p_buckets,
	GolSoftwareRenderer::TriangleCommand* p_command
)
{
	LegoU8 byte = 0;
	while (p_command != NULL) {
		GolSoftwareRenderer::TriangleCommand* next = p_command->m_next;
		byte = p_command->m_sortKey.m_bytes[3];
		p_command->m_next = p_buckets[byte];
		p_buckets[byte] = p_command;
		p_command = next;
	}
	return byte;
}

#else

// FUNCTION: GOLDP 0x10041000
__declspec(naked) LegoU8 __fastcall BucketCommandsBySortByte3(
	GolSoftwareRenderer::TriangleCommand** p_buckets,
	GolSoftwareRenderer::TriangleCommand* p_command
)
{
	__asm {
		xor eax, eax
		or edx, edx
		push ebx
		je earlyOut3
		push esi
		push edi
	bucketLoop3:
		mov al, byte ptr [edx + 7]
		mov esi, dword ptr [edx]
		mov edi, edx
		mov edx, esi
		mov ebx, dword ptr [ecx + eax*4]
		or esi, esi
		mov dword ptr [edi], ebx
		mov dword ptr [ecx + eax*4], edi
		jne bucketLoop3
		pop edi
		pop esi
	earlyOut3:
		pop ebx
		ret
	}
}

#endif

#ifdef COMPAT_MODE

LegoU8 __fastcall BucketCommandsBySortByte2(
	GolSoftwareRenderer::TriangleCommand** p_buckets,
	GolSoftwareRenderer::TriangleCommand* p_command
)
{
	LegoU8 byte = 0;
	while (p_command != NULL) {
		GolSoftwareRenderer::TriangleCommand* next = p_command->m_next;
		byte = p_command->m_sortKey.m_bytes[2];
		p_command->m_next = p_buckets[byte];
		p_buckets[byte] = p_command;
		p_command = next;
	}
	return byte;
}

#else

// FUNCTION: GOLDP 0x10041030
__declspec(naked) LegoU8 __fastcall BucketCommandsBySortByte2(
	GolSoftwareRenderer::TriangleCommand** p_buckets,
	GolSoftwareRenderer::TriangleCommand* p_command
)
{
	__asm {
		xor eax, eax
		or edx, edx
		push ebx
		je earlyOut2
		push esi
		push edi
	bucketLoop2:
		mov al, byte ptr [edx + 6]
		mov esi, dword ptr [edx]
		mov edi, edx
		mov edx, esi
		mov ebx, dword ptr [ecx + eax*4]
		or esi, esi
		mov dword ptr [edi], ebx
		mov dword ptr [ecx + eax*4], edi
		jne bucketLoop2
		pop edi
		pop esi
	earlyOut2:
		pop ebx
		ret
	}
}

#endif

#ifdef COMPAT_MODE

LegoU8 __fastcall BucketCommandsBySortByte1(
	GolSoftwareRenderer::TriangleCommand** p_buckets,
	GolSoftwareRenderer::TriangleCommand* p_command
)
{
	LegoU8 byte = 0;
	while (p_command != NULL) {
		GolSoftwareRenderer::TriangleCommand* next = p_command->m_next;
		byte = p_command->m_sortKey.m_bytes[1];
		p_command->m_next = p_buckets[byte];
		p_buckets[byte] = p_command;
		p_command = next;
	}
	return byte;
}

#else

// FUNCTION: GOLDP 0x10041060
__declspec(naked) LegoU8 __fastcall BucketCommandsBySortByte1(
	GolSoftwareRenderer::TriangleCommand** p_buckets,
	GolSoftwareRenderer::TriangleCommand* p_command
)
{
	__asm {
		xor eax, eax
		or edx, edx
		push ebx
		je earlyOut1
		push esi
		push edi
	bucketLoop1:
		mov al, byte ptr [edx + 5]
		mov esi, dword ptr [edx]
		mov edi, edx
		mov edx, esi
		mov ebx, dword ptr [ecx + eax*4]
		or esi, esi
		mov dword ptr [edi], ebx
		mov dword ptr [ecx + eax*4], edi
		jne bucketLoop1
		pop edi
		pop esi
	earlyOut1:
		pop ebx
		ret
	}
}

#endif

#ifdef COMPAT_MODE

LegoU8 __fastcall BucketCommandsBySortByte0(
	GolSoftwareRenderer::TriangleCommand** p_buckets,
	GolSoftwareRenderer::TriangleCommand* p_command
)
{
	LegoU8 byte = 0;
	while (p_command != NULL) {
		GolSoftwareRenderer::TriangleCommand* next = p_command->m_next;
		byte = p_command->m_sortKey.m_bytes[0];
		p_command->m_next = p_buckets[byte];
		p_buckets[byte] = p_command;
		p_command = next;
	}
	return byte;
}

#else

// FUNCTION: GOLDP 0x10041090
__declspec(naked) LegoU8 __fastcall BucketCommandsBySortByte0(
	GolSoftwareRenderer::TriangleCommand** p_buckets,
	GolSoftwareRenderer::TriangleCommand* p_command
)
{
	__asm {
		xor eax, eax
		or edx, edx
		push ebx
		je earlyOut
		push esi
		push edi
	bucketLoop:
		mov al, byte ptr [edx + 4]
		mov esi, dword ptr [edx]
		mov edi, edx
		mov edx, esi
		mov ebx, dword ptr [ecx + eax*4]
		or esi, esi
		mov dword ptr [edi], ebx
		mov dword ptr [ecx + eax*4], edi
		jne bucketLoop
		pop edi
		pop esi
	earlyOut:
		pop ebx
		ret
	}
}

#endif

// FUNCTION: GOLDP 0x100410c0
void SortCommandListBySortKey(GolSoftwareRenderer::TriangleCommand** p_head)
{
	GolSoftwareRenderer::TriangleCommand* buckets0[256];
	GolSoftwareRenderer::TriangleCommand* buckets1[256];

	::memset(buckets0, 0, sizeof(buckets0));
	BucketCommandsBySortByte0(buckets0, *p_head);

	::memset(buckets1, 0, sizeof(buckets1));
	GolSoftwareRenderer::TriangleCommand** bucket = &buckets0[255];
	LegoS32 i = 256;
	do {
		BucketCommandsBySortByte1(buckets1, *bucket);
		bucket--;
		i--;
	} while (i != 0);

	::memset(buckets0, 0, sizeof(buckets0));
	bucket = buckets1;
	i = 256;
	do {
		BucketCommandsBySortByte2(buckets0, *bucket);
		bucket++;
		i--;
	} while (i != 0);

	::memset(buckets1, 0, sizeof(buckets1));
	bucket = &buckets0[255];
	i = 256;
	do {
		BucketCommandsBySortByte3(buckets1, *bucket);
		bucket--;
		i--;
	} while (i != 0);

	*p_head = NULL;
	bucket = buckets1;
	i = 256;
	do {
		GolSoftwareRenderer::TriangleCommand* command = *bucket;
		if (command != NULL) {
			do {
				GolSoftwareRenderer::TriangleCommand* next = command->m_next;
				command->m_next = *p_head;
				*p_head = command;
				command = next;
			} while (command != NULL);
		}
		bucket++;
		i--;
	} while (i != 0);
}

// FUNCTION: GOLDP 0x100411b0
void GolSoftwareRenderer::SetupPipeline(RasterizerPipeline* p_buffer, GolMaterial* p_material, LegoU32 p_index)
{
	LegoU32 flags = p_material->GetFlags();
	LegoU32 rasterizerMode;

	GolD3DTexture* texture = reinterpret_cast<GolD3DTexture*>(p_material->GetTexture());

	if (texture) {
		m_currentMipmap = NULL;
		SetSoftwareRasterizerMipmap(
			this,
			&reinterpret_cast<GolD3DTexture*>(p_material->GetTexture())->GetMipmaps()[p_index]
		);
		rasterizerMode = c_flag0x2cBit8;

		if (flags & GolMaterial::c_flagBit19) {
			rasterizerMode = c_flag0x2cBit8 | c_flag0x2cBit9;
		}

		if (texture->GetTextureFlags() & GolTexture::c_textureFlagColorKeyed) {
			rasterizerMode |= c_flag0x2cBit1;
		}

		if (flags & GolMaterial::c_flagTransparent) {
			rasterizerMode |= c_flag0x2cBit2;
		}
		else if (!(flags & GolMaterial::c_flagDecal)) {
			if (flags & GolMaterial::c_flagAlphaBlend) {
				if ((p_material->m_srcBlend != 1) || (p_material->m_destBlend != 1)) {
					rasterizerMode |= c_flag0x2cBit2;
				}
				else {
					rasterizerMode |= c_flag0x2cBit4;
				}
			}
			else {
				if (flags & GolMaterial::c_flagModulate) {
					rasterizerMode |= c_flag0x2cBit3 | c_flag0x2cBit0;
				}
				else {
					rasterizerMode |= c_flag0x2cBit3;
				}
			}
		}
		else if (flags & GolMaterial::c_flagAlphaBlend) {
			rasterizerMode |= c_flag0x2cBit2;
		}
	}
	else {
		SetSoftwareRasterizerMipmap(this, NULL);
		if (flags & GolMaterial::c_flagGouraudShading) {
			rasterizerMode = c_flag0x2cBit0;
		}
		else {
			rasterizerMode = 0;
		}
	}

	m_rasterizerFlags = rasterizerMode;

	if (m_pixelFormat == e_formatIndex8) {
		p_buffer->m_spanRasterizer = NULL;
		if (m_currentMipmap) {
			switch (m_currentMipmap->m_sizeLog2) {
			case MipmapLevel::c_size8:
				p_buffer->m_triangleRasterizer = DrawTriangle8Texture8;
				break;
			case MipmapLevel::c_size16:
				p_buffer->m_triangleRasterizer = DrawTriangle8Texture16;
				break;
			case MipmapLevel::c_size32:
				p_buffer->m_triangleRasterizer = DrawTriangle8Texture32;
				break;
			case MipmapLevel::c_size64:
				p_buffer->m_triangleRasterizer = DrawTriangle8Texture64;
				break;
			case MipmapLevel::c_size128:
				p_buffer->m_triangleRasterizer = DrawTriangle8Texture128;
				break;
			case MipmapLevel::c_size256:
				p_buffer->m_triangleRasterizer = DrawTriangle8Texture256;
				break;
			default:
				p_buffer->m_triangleRasterizer = NoopTriangle8Rasterizer;
			}
		}
		else {
			if (rasterizerMode & c_flag0x2cBit0) {
				p_buffer->m_triangleRasterizer = DrawTriangle8Gouraud;
			}
			else {
				p_buffer->m_triangleRasterizer = DrawTriangle8Flat;
			}
		}
	}
	else {
		SelectSoftwareRasterizers(this);
		p_buffer->m_triangleRasterizer = m_triangleRasterizer;
		p_buffer->m_spanRasterizer = m_spanRasterizer;
	}

	if (m_currentMipmap) {
		if (flags & GolMaterial::c_flagBit21) {
			if (m_currentMipmap->m_paletteData) {
				if ((rasterizerMode & c_flag0x2cBit1)) {
					if (m_spanRasterizer == DrawSpan16Palette256ColorKey) {
						p_buffer->m_triangleRasterizer = FUN_10046420;
						p_buffer->m_spanRasterizer = FUN_100463b0;
					}
					else if (m_spanRasterizer == DrawSpan16Palette128ColorKey) {
						p_buffer->m_triangleRasterizer = FUN_10046420;
						p_buffer->m_spanRasterizer = FUN_10046340;
					}
					else if (m_spanRasterizer == DrawSpan16Palette64ColorKey) {
						p_buffer->m_triangleRasterizer = FUN_10046420;
						p_buffer->m_spanRasterizer = FUN_100462d0;
					}
					else if (m_spanRasterizer == DrawSpan16Palette32ColorKey) {
						p_buffer->m_triangleRasterizer = FUN_10046420;
						p_buffer->m_spanRasterizer = FUN_10046260;
					}
					else if (m_spanRasterizer == DrawSpan16Palette16ColorKey) {
						p_buffer->m_triangleRasterizer = FUN_10046420;
						p_buffer->m_spanRasterizer = FUN_100461f0;
					}
					else if (m_spanRasterizer == DrawSpan16Palette8ColorKey) {
						p_buffer->m_triangleRasterizer = FUN_10046420;
						p_buffer->m_spanRasterizer = FUN_10046180;
					}
				}
				else {
					if (m_spanRasterizer == DrawSpan16Palette256) {
						p_buffer->m_triangleRasterizer = FUN_10046420;
						p_buffer->m_spanRasterizer = FUN_10046120;
					}
					else if (m_spanRasterizer == DrawSpan16Palette128) {
						p_buffer->m_triangleRasterizer = FUN_10046420;
						p_buffer->m_spanRasterizer = FUN_100460c0;
					}
					else if (m_spanRasterizer == DrawSpan16Palette64) {
						p_buffer->m_triangleRasterizer = FUN_10046420;
						p_buffer->m_spanRasterizer = FUN_10046060;
					}
					else if (m_spanRasterizer == DrawSpan16Palette32) {
						p_buffer->m_triangleRasterizer = FUN_10046420;
						p_buffer->m_spanRasterizer = FUN_10046000;
					}
					else if (m_spanRasterizer == DrawSpan16Palette16) {
						p_buffer->m_triangleRasterizer = FUN_10046420;
						p_buffer->m_spanRasterizer = FUN_10045fa0;
					}
					else if (m_spanRasterizer == DrawSpan16Palette8) {
						p_buffer->m_triangleRasterizer = FUN_10046420;
						p_buffer->m_spanRasterizer = FUN_10045f40;
					}
				}
			}
			else {
				if (m_spanRasterizer == DrawSpan16Texture256) {
					p_buffer->m_triangleRasterizer = FUN_10046420;
					p_buffer->m_spanRasterizer = FUN_10045ef0;
				}
				else if (m_spanRasterizer == DrawSpan16Texture128) {
					p_buffer->m_triangleRasterizer = FUN_10046420;
					p_buffer->m_spanRasterizer = FUN_10045ea0;
				}
				else if (m_spanRasterizer == DrawSpan16Texture64) {
					p_buffer->m_triangleRasterizer = FUN_10046420;
					p_buffer->m_spanRasterizer = FUN_10045e50;
				}
				else if (m_spanRasterizer == DrawSpan16Texture32) {
					p_buffer->m_triangleRasterizer = FUN_10046420;
					p_buffer->m_spanRasterizer = FUN_10045e00;
				}
				else if (m_spanRasterizer == DrawSpan16Texture16) {
					p_buffer->m_triangleRasterizer = FUN_10046420;
					p_buffer->m_spanRasterizer = FUN_10045db0;
				}
				else if (m_spanRasterizer == DrawSpan16Texture8) {
					p_buffer->m_triangleRasterizer = FUN_10046420;
					p_buffer->m_spanRasterizer = FUN_10045d60;
				}
			}

			m_triangleRasterizer = p_buffer->m_triangleRasterizer;
			m_spanRasterizer = p_buffer->m_spanRasterizer;
		}
		else {
			if (!(rasterizerMode & c_flag0x2cBit9)) {
				if (m_spanRasterizer == DrawSpan16Palette256) {
					p_buffer->m_triangleRasterizer = FUN_1004a6d0;
				}
				else if (m_spanRasterizer == DrawSpan16Palette128) {
					p_buffer->m_triangleRasterizer = FUN_10049e40;
				}
				else if (m_spanRasterizer == DrawSpan16Palette64) {
					p_buffer->m_triangleRasterizer = FUN_100495b0;
				}
				else if (m_spanRasterizer == DrawSpan16Palette32) {
					p_buffer->m_triangleRasterizer = FUN_10048d20;
				}
				else if (m_spanRasterizer == DrawSpan16Palette16) {
					p_buffer->m_triangleRasterizer = FUN_10048490;
				}
				else if (m_spanRasterizer == DrawSpan16Texture32) {
					p_buffer->m_triangleRasterizer = FUN_10046ba0;
				}
				else if (m_spanRasterizer == DrawSpan16Texture16) {
					p_buffer->m_triangleRasterizer = FUN_100473f0;
				}
				else if (m_spanRasterizer == DrawSpan16Texture8) {
					p_buffer->m_triangleRasterizer = FUN_10047c40;
				}
			}
		}
	}

	p_buffer->m_texture = m_currentMipmap;
	if (m_currentMipmap) {
		p_buffer->m_unk0x0c = m_currentMipmap->m_paletteData;
	}
	else {
		p_buffer->m_unk0x0c = NULL;
	}
}

// FUNCTION: GOLDP 0x100416a0
GolSoftwareRenderer::GolSoftwareRenderer()
{
	DetectCPU();
	m_tlVertices = 0;
	m_nodes = NULL;
	m_commandHead = 0;
}

// FUNCTION: GOLDP 0x100416c0
LegoBool GolSoftwareRenderer::Initialize(PixelFormat p_pixelFormat, LegoS32 p_nodeCapacity)
{
	m_commandHead = NULL;
	if (m_nodes != NULL) {
		delete[] m_nodes;
		m_nodes = NULL;
	}

	PixelFormat indexedPixelFormat = e_formatIndex8;
	m_currentTriangleRasterizer = NoopTriangleRasterizer;
	m_triangleRasterizer = NoopTriangleRasterizer;
	m_currentMipmap = 0;
	m_rasterizerFlags = 0;
	m_spanRasterizer = NoopSpanRasterizer;
	m_unk0x38 = 10000.0f;
	m_unk0x3c = 225.0f;

	switch (p_pixelFormat) {
	default:
		m_bitsPerPixel = 16;
		m_bytesPerPixel = indexedPixelFormat;
		m_pixelFormat = p_pixelFormat & 1;
		break;
	case e_formatIndex8:
		m_bitsPerPixel = 8;
		m_bytesPerPixel = 1;
		m_pixelFormat = indexedPixelFormat;
		break;
	}

	if (p_nodeCapacity > 0xffff) {
		p_nodeCapacity = 0xffff;
	}

	m_nodes = new TriangleCommand[p_nodeCapacity];
	if (m_nodes == NULL) {
		m_commandHead = NULL;
		return FALSE;
	}

	m_nodeCapacity = p_nodeCapacity;
	return TRUE;
}

// FUNCTION: GOLDP 0x10041770
GolSoftwareRenderer::~GolSoftwareRenderer()
{
	m_commandHead = 0;
	if (m_nodes != NULL) {
		delete[] m_nodes;
		m_nodes = NULL;
	}
}

// FUNCTION: GOLDP 0x100417a0
void GolSoftwareRenderer::SetCommandSortKeys(TriangleCommand* p_cmds, LegoU32 p_count, LegoFloat p_sortKey)
{
	while (p_count) {
		p_cmds->m_sortKey.m_value = p_sortKey;
		p_cmds++;
		p_count--;
	}
}

#ifdef COMPAT_MODE

void GolSoftwareRenderer::ComputeCommandDepthSortKeys(TriangleCommand* p_cmds, LegoU32 p_count)
{
	while (p_count != 0) {
		LegoS32 sortKey = *reinterpret_cast<LegoS32*>(&m_tlVertices[p_cmds->m_vertexIndex0].sz);

		if (sortKey < *reinterpret_cast<LegoS32*>(&m_tlVertices[p_cmds->m_vertexIndex1].sz)) {
			sortKey = *reinterpret_cast<LegoS32*>(&m_tlVertices[p_cmds->m_vertexIndex1].sz);
		}
		if (sortKey < *reinterpret_cast<LegoS32*>(&m_tlVertices[p_cmds->m_vertexIndex2].sz)) {
			sortKey = *reinterpret_cast<LegoS32*>(&m_tlVertices[p_cmds->m_vertexIndex2].sz);
		}

		*reinterpret_cast<LegoS32*>(&p_cmds->m_sortKey) = sortKey;
		p_cmds++;
		p_count--;
	}
}

#else

// FUNCTION: GOLDP 0x100417c0
__declspec(naked) void GolSoftwareRenderer::ComputeCommandDepthSortKeys(TriangleCommand* p_cmds, LegoU32 p_count)
{
	__asm {
		mov edx, dword ptr [esp + 8]
		mov eax, dword ptr [esp + 4]
		push esi
		or edx, edx
		mov esi, eax
		je done
		push edi
		mov edi, dword ptr [ecx + 0x4c]
		push ebp
		push ebx
		lea edi, [edi + 8]
	sortKeyLoop:
		mov ebx, dword ptr [esi + 8]
		mov eax, 0xffff
		mov ebp, dword ptr [esi + 0xc]
		and eax, ebx
		shr ebx, 11
		and ebp, 0xffff
		shl eax, 5
		and ebx, 0x1fffe0
		shl ebp, 5
		nop
		mov eax, dword ptr [eax + edi]
		mov ebx, dword ptr [ebx + edi]
		cmp eax, ebx
		mov ebp, dword ptr [ebp + edi]
		jge keepKey1
		mov eax, ebx
	keepKey1:
		cmp eax, ebp
		lea ebx, [esi + 4]
		jge storeKey
		mov eax, ebp
	storeKey:
		dec edx
		lea esi, [esi + 0x14]
		mov dword ptr [ebx], eax
		jne sortKeyLoop
		pop ebx
		pop ebp
		pop edi
	done:
		pop esi
		ret 8
	}
}

#endif

// FUNCTION: GOLDP 0x10041830
void GolSoftwareRenderer::BuildCommandList(LegoS32 p_count, LegoBool p_sort)
{
	TriangleCommand* buckets0[256];
	TriangleCommand* buckets1[256];

	if (p_count == 0) {
		m_commandHead = NULL;
		return;
	}

	m_commandCount = p_count;

	if (p_sort) {
		::memset(buckets0, 0, sizeof(buckets0));
		BucketCommandArrayBySortByte0(buckets0, m_nodes + p_count - 1, p_count);

		::memset(buckets1, 0, sizeof(buckets1));
		TriangleCommand** bucket = &buckets0[255];
		LegoS32 i = 256;
		do {
			BucketCommandsBySortByte1(buckets1, *bucket);
			bucket--;
			i--;
		} while (i != 0);

		::memset(buckets0, 0, sizeof(buckets0));
		bucket = buckets1;
		i = 256;
		do {
			BucketCommandsBySortByte2(buckets0, *bucket);
			bucket++;
			i--;
		} while (i != 0);

		::memset(buckets1, 0, sizeof(buckets1));
		bucket = &buckets0[255];
		i = 256;
		do {
			BucketCommandsBySortByte3(buckets1, *bucket);
			bucket--;
			i--;
		} while (i != 0);

		TriangleCommand* head = NULL;
		bucket = buckets1;
		i = 256;
		do {
			TriangleCommand* command = *bucket;
			if (command != NULL) {
				do {
					TriangleCommand* next = command->m_next;
					command->m_next = head;
					head = command;
					command = next;
				} while (command != NULL);
			}
			bucket++;
			i--;
		} while (i != 0);
		m_commandHead = head;
		return;
	}

	m_commandHead = m_nodes + p_count - 1;
	for (LegoS32 i = 1; i < p_count; i++) {
		m_nodes[i].m_next = &m_nodes[i - 1];
	}
	m_nodes->m_next = NULL;
}

#ifdef COMPAT_MODE

LegoS32 __fastcall BucketCommandArrayBySortByte0(
	GolSoftwareRenderer::TriangleCommand** p_buckets,
	GolSoftwareRenderer::TriangleCommand* p_command,
	LegoS32 p_count
)
{
	while (p_count != 0) {
		LegoU8 byte = p_command->m_sortKey.m_bytes[0];
		GolSoftwareRenderer::TriangleCommand* command = p_command;
		p_command--;
		p_count--;
		command->m_next = p_buckets[byte];
		p_buckets[byte] = command;
	}
	return 0;
}

#else

// FUNCTION: GOLDP 0x10041980
__declspec(naked) LegoS32 __fastcall BucketCommandArrayBySortByte0(
	GolSoftwareRenderer::TriangleCommand** p_buckets,
	GolSoftwareRenderer::TriangleCommand* p_command,
	LegoS32 p_count
)
{
	__asm {
		mov eax, dword ptr [esp + 4]
		push ebx
		push esi
		push edi
		xor ebx, ebx
	bucketArrayLoop:
		mov bl, byte ptr [edx + 4]
		mov edi, edx
		sub edx, 0x14
		dec eax
		mov esi, dword ptr [ecx + ebx*4]
		mov dword ptr [ecx + ebx*4], edi
		mov dword ptr [edi], esi
		jne bucketArrayLoop
		pop edi
		pop esi
		pop ebx
		ret 4
	}
}

#endif

#ifdef COMPAT_MODE

void GolSoftwareRenderer::DrawCommandList()
{
	TriangleCommand* command = m_commandHead;

	if (command != NULL) {
		do {
			RasterizerPipeline* rasterizer = command->m_rasterizer;
			m_spanRasterizer = rasterizer->m_spanRasterizer;
			m_currentMipmap = rasterizer->m_texture;
			rasterizer->m_triangleRasterizer(
				this,
				&m_tlVertices[command->m_vertexIndex0],
				&m_tlVertices[command->m_vertexIndex1],
				&m_tlVertices[command->m_vertexIndex2]
			);
			command = command->m_next;
		} while (command != NULL);
	}
}

#else

// FUNCTION: GOLDP 0x100419b0
__declspec(naked) void GolSoftwareRenderer::DrawCommandList()
{
	__asm {
		push esi
		mov esi, dword ptr [ecx + 0x54]
		push edi
		or esi, esi
		mov edi, dword ptr [ecx + 0x4c]
		je done
		lea ecx, [ecx]
		push ebx
		push ebp
		push ecx
	drawLoop:
		mov ebx, dword ptr [esi + 8]
		mov eax, 0xffff
		mov ebp, dword ptr [esi + 0xc]
		and eax, ebx
		shr ebx, 11
		and ebp, 0xffff
		shl eax, 5
		and ebx, 0x1fffe0
		shl ebp, 5
		mov edx, dword ptr [esi + 0x10]
		lea eax, [eax + edi]
		lea ebx, [ebx + edi]
		lea ebp, [ebp + edi]
		mov ecx, dword ptr [esp]
		push ebp
		push ebx
		mov ebp, dword ptr [edx]
		mov ebx, dword ptr [edx + 8]
		push eax
		push ecx
		mov eax, dword ptr [edx + 4]
		mov dword ptr [ecx + 0x34], ebx
		mov dword ptr [ecx + 0x28], eax
		xor ebx, ebx
		call ebp
		mov esi, dword ptr [esi]
		add esp, 0x10
		or ebx, esi
		jne drawLoop
		pop eax
		pop ebp
		pop ebx
	done:
		pop edi
		pop esi
		ret
	}
}

#endif

// FUNCTION: GOLDP 0x10041a20
void GolSoftwareRenderer::DrawCommands(LegoBool p_sort)
{
	if (m_commandHead == NULL) {
		return;
	}

	if (p_sort) {
		SortCommandListBySortKey(&m_commandHead);
	}

	DrawCommandList();
}
