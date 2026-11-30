#include "core/gol.h"
#include "gdbmodelindexarray.h"
#include "gdbvertexarray.h"
#include "golanimatedentity.h"
#include "golbinparser.h"
#include "golerror.h"
#include "golfileparser.h"
#include "golmodelbase.h"
#include "golmodelmaterialtable.h"
#include "race/racesky.h"
#include "render/gold3drenderdevice.h"
#include "render/golrenderdevice.h"
#include "world/golworlddatabase.h"

#include <float.h>
#include <math.h>

DECOMP_SIZE_ASSERT(RaceSkyState::ModelBuilder, 0x01)
DECOMP_SIZE_ASSERT(RaceSkyState::ModelBuilder::Params, 0x38)

// GLOBAL: LEGORACERS 0x004b4764
const LegoFloat g_raceSkyNegativeHalfPi = -1.5707964f;

// GLOBAL: LEGORACERS 0x004b4768
const LegoFloat g_raceSkyInversePi = 0.31830987f;

// GLOBAL: LEGORACERS 0x004b476c
const LegoFloat g_raceSkyInverseTwoPi = 0.15915494f;

// FUNCTION: LEGORACERS 0x004907d0
void RaceSkyState::ModelBuilder::Build(Params* p_params)
{
	if (p_params->m_useTextureSeam) {
		BuildSeamedSphere(p_params);
	}
	else {
		BuildSphere(p_params);
	}
}

// FUNCTION: LEGORACERS 0x004907f0
LegoU32 RaceSkyState::ModelBuilder::BuildSphere(Params* p_params)
{
	LegoU32 s2;
	LegoU32 vertexIndex = 0;
	LegoU32 triangleIndex = 0;
	LegoFloat angleStep = 6.2831855f / (static_cast<LegoFloat>(static_cast<LegoS32>(p_params->m_segmentCount)));
	LegoU32 ringCount;
	if (p_params->m_hemisphere) {
		ringCount = 1 - static_cast<LegoS32>(g_raceSkyNegativeHalfPi / angleStep);
	}
	else {
		ringCount = (p_params->m_segmentCount >> 1) - 1;
	}

	LegoU32 vertexCount = static_cast<LegoU32>(ringCount) * p_params->m_segmentCount + 2;
	LegoU32 triangleBudget = static_cast<LegoU32>(ringCount) * p_params->m_segmentCount * 2;
	if (!p_params->m_hasTopCap) {
		vertexCount--;
		triangleBudget -= p_params->m_segmentCount;
	}
	if (!p_params->m_hasBottomCap) {
		vertexCount--;
		triangleBudget -= p_params->m_segmentCount;
	}

	LegoU32 groupCount = static_cast<LegoU32>(ringCount) * 2 + 6;
	p_params->m_model
		->Allocate(p_params->m_renderer, p_params->m_vertexType, vertexCount, triangleBudget, groupCount, 1);
	LegoU32 second;
	LegoU32 third;
	if (p_params->m_reverseWinding) {
		second = 2;
		third = 1;
	}
	else {
		second = 1;
		third = 2;
	}

	ColorRGBA color;
	color.m_red = 0xff;
	color.m_grn = 0xff;
	color.m_blu = 0xff;
	color.m_alp = 0xff;
	GolVec2 textureCoordinate;
	textureCoordinate.m_x = 0.0f;
	textureCoordinate.m_y = 0.0f;
	GolVec3 position;
	GolVec3 normal;
	GdbVertexArray* vertices;
	p_params->m_model->GetVertexArray(&vertices);

	if (p_params->m_hasTopCap) {
		position.m_x = p_params->m_origin.m_x;
		position.m_y = p_params->m_origin.m_y;
		position.m_z = p_params->m_radius + p_params->m_origin.m_z;
		vertices->SetPosition(vertexIndex, position);
		normal.m_x = 0.0f;
		normal.m_y = 0.0f;
		normal.m_z = 1.0f;
		if (p_params->m_vertexType == Params::c_vertexColored) {
			vertices->SetColor(vertexIndex, color);
		}
		else if (p_params->m_vertexType == Params::c_vertexLit) {
			vertices->SetNormal(vertexIndex, normal);
		}
		vertices->SetTextureCoordinate(vertexIndex, textureCoordinate);
		vertexIndex = 1;
	}

	LegoFloat ringAngle = angleStep;
	LegoU32 ring;
	LegoU32 segment;
	for (ring = 0; ring < ringCount; ring++) {
		if (p_params->m_hemisphere && ring == ringCount - 1) {
			ringAngle = 1.5707964f;
		}
		position.m_z = static_cast<LegoFloat>(::cos(ringAngle)) * p_params->m_radius + p_params->m_origin.m_z;
		LegoFloat radius = static_cast<LegoFloat>(::sin(ringAngle)) * p_params->m_radius;
		LegoFloat segmentAngle = 0.0f;
		for (segment = 0; segment < p_params->m_segmentCount; segment++) {
			position.m_x = (static_cast<LegoFloat>(::cos(segmentAngle)) * radius + p_params->m_origin.m_x);
			position.m_y = static_cast<LegoFloat>(::sin(segmentAngle)) * radius + p_params->m_origin.m_y;
			segmentAngle += angleStep;
			vertices->SetPosition(vertexIndex, position);
			normal.m_x = (position.m_x - p_params->m_origin.m_x);
			normal.m_y = position.m_y - p_params->m_origin.m_y;
			normal.m_z = (position.m_z - p_params->m_origin.m_z);
			GolMath::NormalizeVector3(normal, &normal);
			if (p_params->m_vertexType == Params::c_vertexColored) {
				vertices->SetColor(vertexIndex, color);
			}
			else if (p_params->m_vertexType == Params::c_vertexLit) {
				vertices->SetNormal(vertexIndex, normal);
			}
			vertices->SetTextureCoordinate(vertexIndex, textureCoordinate);
			vertexIndex++;
		}
		ringAngle += angleStep;
	}

	if (p_params->m_hasBottomCap) {
		position.m_x = p_params->m_origin.m_x;
		position.m_y = p_params->m_origin.m_y;
		if (p_params->m_hemisphere) {
			position.m_z = p_params->m_origin.m_z;
		}
		else {
			position.m_z = p_params->m_origin.m_z - p_params->m_radius;
		}
		vertices->SetPosition(vertexIndex, position);
		normal.m_x = 0.0f;
		normal.m_y = 0.0f;
		normal.m_z = -1.0f;
		if (p_params->m_vertexType == Params::c_vertexColored) {
			vertices->SetColor(vertexIndex, color);
		}
		else if (p_params->m_vertexType == Params::c_vertexLit) {
			vertices->SetNormal(vertexIndex, normal);
		}
		vertices->SetTextureCoordinate(vertexIndex, textureCoordinate);
		vertexIndex++;
	}

	p_params->m_model->AddFlagsWithBounds(1, FALSE);
	LegoU32 groupIndex = 0;
	p_params->m_model->SetGroup(0, 0x80000000);
	groupIndex = 1;
	if (p_params->m_absoluteIndexArray != NULL) {
		p_params->m_absoluteIndexArray->Allocate(triangleBudget);
	}
	GdbModelIndexArrayBase* indexArrayBase;
	p_params->m_model->GetIndexArrayInto(&indexArrayBase);
	LegoU8 triangle[3];
	LegoU8* firstSlot;

	if (p_params->m_hasTopCap) {
		vertexIndex = p_params->m_segmentCount + 1;
		p_params->m_model->SetGroup(1, (p_params->m_segmentCount & 0x3f) << 16);
		p_params->m_model->SetGroup(2, ((p_params->m_segmentCount & 0x7f) << 16) | 0x20000000);
		groupIndex = 3;
		LegoU32 s1 = 1;
		while (s1 <= p_params->m_segmentCount) {
			firstSlot = &triangle[0];
			triangle[0] = 0;
			triangle[second] = static_cast<LegoU8>(s1);
			triangle[third] = static_cast<LegoU8>(s1 == p_params->m_segmentCount ? 1 : s1 + 1);
			if (p_params->m_absoluteIndexArray != NULL) {
				p_params->m_absoluteIndexArray
					->SetTriangleIndices(triangleIndex, triangle[0], triangle[1], triangle[2]);
			}
			static_cast<GdbModelIndexArray*>(indexArrayBase)
				->SetTriangleIndices(triangleIndex++, firstSlot[0], triangle[1], triangle[2]);
			s1++;
		}
	}

	if (p_params->m_hasBottomCap) {
		if (vertexIndex + p_params->m_segmentCount + 1 > 64) {
			vertexIndex = 0;
		}
		LegoU32 first = (ringCount - 1) * p_params->m_segmentCount;
		if (p_params->m_hasTopCap) {
			first++;
		}
		p_params->m_model->SetGroup(
			groupIndex++,
			((vertexIndex & 0x3f) << 22) | ((p_params->m_segmentCount & 0x3f) << 16) | (first & 0xffff)
		);
		p_params->m_model->SetGroup(
			groupIndex++,
			((p_params->m_segmentCount & 0x7f) << 16) | 0x20000000 | (triangleIndex & 0xffff)
		);
		for (s2 = 1; s2 <= p_params->m_segmentCount; s2++) {
			triangle[0] = static_cast<LegoU8>(vertexCount - 1);
			LegoU8 thirdIndex = static_cast<LegoU8>(s2 + first - 1);
			triangle[third] = thirdIndex;
			triangle[second] = static_cast<LegoU8>(s2 == p_params->m_segmentCount ? first : triangle[third] + 1);
			if (p_params->m_absoluteIndexArray != NULL) {
				p_params->m_absoluteIndexArray
					->SetTriangleIndices(triangleIndex, triangle[0], triangle[1], triangle[2]);
			}
			firstSlot = &triangle[0];
			(*firstSlot) += static_cast<LegoU8>(vertexIndex - first);
			triangle[second] += static_cast<LegoU8>(vertexIndex - first);
			triangle[third] += static_cast<LegoU8>(vertexIndex - first);
			static_cast<GdbModelIndexArray*>(indexArrayBase)
				->SetTriangleIndices(triangleIndex++, triangle[0], triangle[1], triangle[2]);
		}
		vertexIndex += p_params->m_segmentCount + 1;
	}

	for (s2 = 1; s2 < ringCount; s2++) {
		if (vertexIndex + p_params->m_segmentCount * 2 > 64) {
			vertexIndex = 0;
		}
		LegoU32 first = (s2 - 1) * p_params->m_segmentCount;
		if (p_params->m_hasTopCap) {
			first++;
		}
		p_params->m_model->SetGroup(
			groupIndex++,
			((vertexIndex & 0x3f) << 22) | (((p_params->m_segmentCount * 2 - 1) & 0x3f) << 16) | (first & 0xffff)
		);
		p_params->m_model->SetGroup(
			groupIndex++,
			(((p_params->m_segmentCount * 2) & 0x7f) << 16) | 0x20000000 | (triangleIndex & 0xffff)
		);
		for (segment = 0; segment < p_params->m_segmentCount; segment++) {
			triangle[0] = static_cast<LegoU8>(first + segment);
			triangle[second] = static_cast<LegoU8>(triangle[0] + p_params->m_segmentCount);
			firstSlot = &triangle[0];
			triangle[third] = static_cast<LegoU8>(
				segment == p_params->m_segmentCount - 1 ? first + p_params->m_segmentCount : triangle[second] + 1
			);
			if (p_params->m_absoluteIndexArray != NULL) {
				p_params->m_absoluteIndexArray
					->SetTriangleIndices(triangleIndex, firstSlot[0], firstSlot[1], firstSlot[2]);
			}
			(*firstSlot) += static_cast<LegoU8>(vertexIndex - first);
			triangle[second] += static_cast<LegoU8>(vertexIndex - first);
			triangle[third] += static_cast<LegoU8>(vertexIndex - first);
			static_cast<GdbModelIndexArray*>(indexArrayBase)
				->SetTriangleIndices(triangleIndex++, triangle[0], triangle[1], triangle[2]);

			LegoU8* firstSlot2 = &triangle[0];
			triangle[0] = static_cast<LegoU8>(first + segment);
			triangle[second] = static_cast<LegoU8>(
				segment == p_params->m_segmentCount - 1 ? first + p_params->m_segmentCount
														: triangle[0] + p_params->m_segmentCount + 1
			);
			triangle[third] = static_cast<LegoU8>(segment == p_params->m_segmentCount - 1 ? first : triangle[0] + 1);
			if (p_params->m_absoluteIndexArray != NULL) {
				p_params->m_absoluteIndexArray
					->SetTriangleIndices(triangleIndex, firstSlot2[0], firstSlot2[1], firstSlot2[2]);
			}
			(*firstSlot2) += static_cast<LegoU8>(vertexIndex - first);
			triangle[second] += static_cast<LegoU8>(vertexIndex - first);
			triangle[third] += static_cast<LegoU8>(vertexIndex - first);
			LegoU8& firstIndex = triangle[0];
			LegoU8& secondRef = triangle[1];
			static_cast<GdbModelIndexArray*>(indexArrayBase)
				->SetTriangleIndices(triangleIndex++, firstIndex, secondRef, triangle[2]);
		}
	}

	p_params->m_model->SetGroup(groupIndex, 0xc0000000);
	p_params->m_model->AddFlags(1);

	return vertexCount;
}

// FUNCTION: LEGORACERS 0x004910e0
LegoU32 RaceSkyState::ModelBuilder::BuildSeamedSphere(Params* p_params)
{
	LegoU32 vertexIndex = 0;
	LegoU32 triangleIndex = 0;
	LegoU32 segmentCount = (p_params->m_segmentCount);
	LegoFloat angleStep = 6.2831855f / static_cast<LegoFloat>(static_cast<LegoS32>(segmentCount));
	LegoU32 ringCount;
	if (p_params->m_hemisphere) {
		ringCount = 1 - static_cast<LegoS32>(g_raceSkyNegativeHalfPi / angleStep);
	}
	else {
		ringCount = (p_params->m_segmentCount >> 1) - 1;
	}

	LegoU32 vertexCount =
		static_cast<LegoU32>(ringCount + 2) * p_params->m_segmentCount + static_cast<LegoU32>(ringCount);
	LegoU32 triangleCount = (static_cast<LegoU32>(ringCount) * p_params->m_segmentCount * 2);
	if (!p_params->m_hasTopCap) {
		vertexCount -= p_params->m_segmentCount;
		triangleCount -= (p_params->m_segmentCount);
	}
	if (!p_params->m_hasBottomCap) {
		vertexCount -= (p_params->m_segmentCount);
		triangleCount -= p_params->m_segmentCount;
	}

	LegoU32 groupCount = static_cast<LegoU32>(ringCount) * 2 + 6;
	p_params->m_model
		->Allocate(p_params->m_renderer, p_params->m_vertexType, vertexCount, triangleCount, groupCount, 1);

	LegoU32 second;
	LegoU32 third;
	if (p_params->m_reverseWinding) {
		second = 2;
		third = 1;
	}
	else {
		second = 1;
		third = 2;
	}
	LegoFloat textureHalfStep =
		(1.0f / (static_cast<LegoFloat>(static_cast<LegoS32>(p_params->m_segmentCount)) * 2.0f));
	ColorRGBA color;
	color.m_red = 0xff;
	color.m_grn = 0xff;
	color.m_blu = 0xff;
	color.m_alp = 0xff;
	GolVec2 textureCoordinate;
	GolVec3 position;
	GolVec3 normal;
	GdbVertexArray* vertices;
	p_params->m_model->GetVertexArray(&vertices);
	LegoU32 segment;
	LegoU32 i;
	LegoFloat segmentAngle;
	if (p_params->m_hasTopCap) {
		position.m_x = p_params->m_origin.m_x;
		position.m_y = p_params->m_origin.m_y;
		position.m_z = p_params->m_radius + p_params->m_origin.m_z;
		normal.m_x = 0.0f;
		normal.m_y = 0.0f;
		normal.m_z = 1.0f;
		segmentAngle = (0.0f);
		for (; vertexIndex < p_params->m_segmentCount; vertexIndex++) {
			vertices->SetPosition(vertexIndex, position);
			if (p_params->m_vertexType == Params::c_vertexColored) {
				vertices->SetColor(vertexIndex, color);
			}
			else if (p_params->m_vertexType == Params::c_vertexLit) {
				vertices->SetNormal(vertexIndex, normal);
			}
			textureCoordinate.m_x = segmentAngle * g_raceSkyInverseTwoPi;
			textureCoordinate.m_x += (textureHalfStep);
			textureCoordinate.m_y = 0.0f;
			vertices->SetTextureCoordinate(vertexIndex, textureCoordinate);
			segmentAngle += angleStep;
		}
	}

	LegoFloat ringAngle = angleStep;

	for (i = 0; i < ringCount; i++) {
		if (p_params->m_hemisphere && i == ringCount - 1) {
			ringAngle = 1.5707964f;
		}
		position.m_z = p_params->m_origin.m_z + (static_cast<LegoFloat>(::cos(ringAngle)) * p_params->m_radius);
		LegoFloat radius = static_cast<LegoFloat>(::sin(ringAngle)) * p_params->m_radius;
		segmentAngle = 0.0f;
		for (segment = 0; segment < p_params->m_segmentCount + 1; segment++) {
			if (segment < p_params->m_segmentCount) {
				position.m_x = p_params->m_origin.m_x + (static_cast<LegoFloat>(::cos(segmentAngle)) * radius);
				position.m_y = (static_cast<LegoFloat>(::sin(segmentAngle)) * radius + p_params->m_origin.m_y);
				segmentAngle += (angleStep);
				vertices->SetPosition(vertexIndex, position);
				normal.m_x = position.m_x - p_params->m_origin.m_x;
				normal.m_y = position.m_y - p_params->m_origin.m_y;
				normal.m_z = position.m_z - p_params->m_origin.m_z;
				GolMath::NormalizeVector3(normal, &normal);
				if (p_params->m_vertexType == Params::c_vertexColored) {
					vertices->SetColor(vertexIndex, color);
				}
				else if (p_params->m_vertexType == Params::c_vertexLit) {
					vertices->SetNormal(vertexIndex, normal);
				}
				textureCoordinate.m_x = (segmentAngle - angleStep) * g_raceSkyInverseTwoPi;
				textureCoordinate.m_y = ringAngle * g_raceSkyInversePi;
				vertices->SetTextureCoordinate(vertexIndex, textureCoordinate);
				vertexIndex++;
			}
			else {
				vertices->GetPosition(vertexIndex - p_params->m_segmentCount, &position);
				vertices->GetColor(vertexIndex - p_params->m_segmentCount, &color);
				vertices->GetNormal(vertexIndex - p_params->m_segmentCount, &normal);
				vertices->GetTextureCoordinate(vertexIndex - p_params->m_segmentCount, &textureCoordinate);
				textureCoordinate.m_x = (1.0f);
				vertices->SetPosition(vertexIndex, position);
				if (p_params->m_vertexType == Params::c_vertexColored) {
					vertices->SetColor(vertexIndex, color);
				}
				else {
					vertices->SetNormal(vertexIndex, normal);
				}
				vertices->SetTextureCoordinate(vertexIndex, textureCoordinate);
				vertexIndex++;
			}
		}
		ringAngle += (angleStep);
	}

	if (p_params->m_hasBottomCap) {
		position.m_x = p_params->m_origin.m_x;
		position.m_y = p_params->m_origin.m_y;
		if (p_params->m_hemisphere) {
			position.m_z = p_params->m_origin.m_z;
		}
		else {
			position.m_z = p_params->m_origin.m_z - p_params->m_radius;
		}
		normal.m_x = 0.0f;
		normal.m_y = (0.0f);
		normal.m_z = -1.0f;
		segmentAngle = 0.0f;
		for (i = 0; i < p_params->m_segmentCount; i++) {
			vertices->SetPosition(vertexIndex, position);
			if (p_params->m_vertexType == Params::c_vertexColored) {
				vertices->SetColor(vertexIndex, color);
			}
			else if (p_params->m_vertexType == Params::c_vertexLit) {
				vertices->SetNormal(vertexIndex, normal);
			}
			textureCoordinate.m_x = textureHalfStep + (segmentAngle * g_raceSkyInverseTwoPi);
			textureCoordinate.m_y = (1.0f);
			vertices->SetTextureCoordinate(vertexIndex, textureCoordinate);
			vertexIndex++;
			segmentAngle += angleStep;
		}
	}

	p_params->m_model->AddFlagsWithBounds(1, FALSE);
	LegoU32 groupIndex = 0;
	p_params->m_model->SetGroup(0, 0x80000000);
	groupIndex = 1;
	if (p_params->m_absoluteIndexArray != NULL) {
		p_params->m_absoluteIndexArray->Allocate(triangleCount);
	}
	GdbModelIndexArray* indices;
	p_params->m_model->GetIndexArrayInto(reinterpret_cast<GdbModelIndexArrayBase**>(&indices));
	LegoU8 triangle[3];
	LegoU8* firstSlot;
	LegoU32 scratchStart = 0;
	if (p_params->m_hasTopCap) {
		groupIndex = 3;
		scratchStart = 2 * p_params->m_segmentCount + 1;
		p_params->m_model->SetGroup(1, ((p_params->m_segmentCount * 2) & 0x3f) << 16);
		p_params->m_model->SetGroup(2, ((p_params->m_segmentCount & 0x7f) << 16) | 0x20000000);
		for (i = 0; i < p_params->m_segmentCount; i++) {
			firstSlot = &triangle[0];
			triangle[0] = static_cast<LegoU8>(i);
			triangle[second] = static_cast<LegoU8>(triangle[0] + p_params->m_segmentCount);
			triangle[third] = static_cast<LegoU8>(i + p_params->m_segmentCount + 1);
			if (p_params->m_absoluteIndexArray != NULL) {
				p_params->m_absoluteIndexArray
					->SetTriangleIndices(triangleIndex, triangle[0], firstSlot[1], firstSlot[2]);
			}
			indices->SetTriangleIndices(triangleIndex++, triangle[0], triangle[1], firstSlot[2]);
		}
	}
	if (p_params->m_hasBottomCap) {
		if (scratchStart + p_params->m_segmentCount * 2 + 1 > 64) {
			scratchStart = (0);
		}
		LegoU32 first = (p_params->m_segmentCount + 1) * (ringCount - 1);
		if (p_params->m_hasTopCap) {
			first += p_params->m_segmentCount;
		}
		p_params->m_model->SetGroup(
			groupIndex++,
			((scratchStart & 0x3f) << 22) | (((p_params->m_segmentCount * 2) & 0x3f) << 16) | (first & 0xffff)
		);
		p_params->m_model->SetGroup(
			groupIndex++,
			((p_params->m_segmentCount & 0x7f) << 16) | 0x20000000 | (triangleIndex & 0xffff)
		);
		for (i = 1; i <= p_params->m_segmentCount; i++) {
			firstSlot = &triangle[0];
			triangle[0] = (static_cast<LegoU8>(i + first + p_params->m_segmentCount));
			triangle[third] = static_cast<LegoU8>(i + first - 1);
			triangle[second] = static_cast<LegoU8>(triangle[third] + 1);
			if (p_params->m_absoluteIndexArray != NULL) {
				p_params->m_absoluteIndexArray
					->SetTriangleIndices(triangleIndex, triangle[0], triangle[1], firstSlot[2]);
			}
			(*firstSlot) += static_cast<LegoU8>(scratchStart - first);
			triangle[second] += static_cast<LegoU8>(scratchStart - first);
			triangle[third] += static_cast<LegoU8>(scratchStart - first);
			indices->SetTriangleIndices(triangleIndex++, triangle[0], firstSlot[1], firstSlot[2]);
		}
		scratchStart += p_params->m_segmentCount * 2 + 1;
	}
	for (i = 1; i < ringCount; i++) {
		if (scratchStart + (p_params->m_segmentCount + 1) * 2 > 64) {
			scratchStart = (0);
		}
		LegoU32 first = (i - 1) * (p_params->m_segmentCount + 1);
		if (p_params->m_hasTopCap) {
			first += p_params->m_segmentCount;
		}
		p_params->m_model->SetGroup(
			groupIndex++,
			((scratchStart & 0x3f) << 22) | (((p_params->m_segmentCount * 2 + 1) & 0x3f) << 16) | (first & 0xffff)
		);
		p_params->m_model->SetGroup(
			groupIndex++,
			(((p_params->m_segmentCount * 2) & 0x7f) << 16) | 0x20000000 | (triangleIndex & 0xffff)
		);
		for (segment = 0; segment < p_params->m_segmentCount; segment++) {
			triangle[0] = static_cast<LegoU8>(first + segment);
			triangle[second] = static_cast<LegoU8>(triangle[0] + p_params->m_segmentCount + 1);
			triangle[third] = static_cast<LegoU8>(triangle[second] + 1);
			if (p_params->m_absoluteIndexArray != NULL) {
				p_params->m_absoluteIndexArray
					->SetTriangleIndices(triangleIndex, triangle[0], triangle[1], triangle[2]);
			}
			firstSlot = &triangle[0];
			(*firstSlot) += static_cast<LegoU8>(scratchStart - first);
			triangle[second] = (triangle[second] + static_cast<LegoU8>(scratchStart - first));
			triangle[third] = triangle[third] + static_cast<LegoU8>(scratchStart - first);
			indices->SetTriangleIndices(triangleIndex++, triangle[0], triangle[1], triangle[2]);
			triangle[0] = static_cast<LegoU8>(first + segment);
			triangle[second] = static_cast<LegoU8>(triangle[0] + p_params->m_segmentCount + 2);
			triangle[third] = static_cast<LegoU8>(triangle[0] + 1);
			if (p_params->m_absoluteIndexArray != NULL) {
				p_params->m_absoluteIndexArray
					->SetTriangleIndices(triangleIndex, triangle[0], triangle[1], triangle[2]);
			}
			LegoU8* firstSlot2 = &triangle[0];
			(*firstSlot2) += static_cast<LegoU8>(scratchStart - first);
			triangle[second] = triangle[second] + static_cast<LegoU8>(scratchStart - first);
			triangle[third] = (triangle[third] + static_cast<LegoU8>(scratchStart - first));
			indices->SetTriangleIndices(triangleIndex++, triangle[0], triangle[1], triangle[2]);
		}
	}
	p_params->m_model->SetGroup(groupIndex, 0xc0000000);
	p_params->m_model->AddFlags(1);

	return vertexCount;
}
