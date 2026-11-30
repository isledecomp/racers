#include "audio/directsoundconversions.h"
#include "core/gol.h"
#include "gdbmodelindexarray.h"
#include "gdbvertexarray.h"
#include "golanimatedentity.h"
#include "golmaterial.h"
#include "golmateriallibrary.h"
#include "golmodelbase.h"
#include "goltexture.h"
#include "material/goltexturelist.h"
#include "model/carbuildmodel.h"
#include "model/legocolortable.h"
#include "render/gold3drenderdevice.h"
#include "surface/color.h"
#include "surface/gold3dtexture.h"
#include "world/golworlddatabase.h"

#include <float.h>
#include <string.h>

static const LegoS32 g_highPieceTypeBase = 0x800;

// GLOBAL: LEGORACERS 0x004b4940
static const LegoFloat g_carBuildModelCenterYOffset = 2.5f;

// GLOBAL: LEGORACERS 0x004b4944
static const LegoFloat g_carBuildModelCenterXOffset = 4.5f;

// FUNCTION: LEGORACERS 0x0049c6a0
LegoS32 CarBuildModel::ComputeHighPieceCentroid(LegoFloat* p_centroidX, LegoFloat* p_centroidY, LegoFloat* p_centroidZ)
{
	LegoS32 result = 0;
	LegoS32 zTotal = 0;
	LegoS32 yTotal = 0;
	LegoS32 xTotal = 0;

	LegoS32 entryCount = m_pieceList.m_entryCount;
	for (LegoS32 i = 0; i < entryCount; i++) {
		LegoPieceLibrary::PieceRecord* pieceRecord = m_pieceList.m_entries[i].m_pieceRecord;
		if (pieceRecord->m_pieceType >= g_highPieceTypeBase) {
			LegoS32 x;
			LegoS32 y;
			LegoS32 height;
			LegoS32 rotation;
			m_pieceList.m_entries[i].GetPlacement(&x, &y, &height, &rotation);

			LegoS32 pieceX;
			LegoS32 pieceY;
			LegoS32 pieceZ;
			LegoS32 count = pieceRecord->ComputeVolumeMoments(x, y, height, rotation, &pieceX, &pieceY, &pieceZ);
			result += count;
			xTotal += pieceX;
			yTotal += pieceY;
			zTotal += pieceZ;
		}
	}

	if (result) {
		LegoFloat count = static_cast<LegoFloat>(result);
		*p_centroidX = static_cast<LegoFloat>(xTotal) / count - g_carBuildModelCenterXOffset;
		*p_centroidY = static_cast<LegoFloat>(yTotal) / count - g_carBuildModelCenterYOffset;
		*p_centroidZ = static_cast<LegoFloat>(zTotal) / count;
	}
	else {
		*p_centroidZ = 0.0f;
		*p_centroidY = 0.0f;
		*p_centroidX = 0.0f;
	}

	return result;
}

// FUNCTION: LEGORACERS 0x0049c7f0
LegoBool32 CarBuildModel::Deserialize(LegoU8* p_source)
{
	LegoBool32 result = m_pieceList.Deserialize(p_source, m_pieceLibrary, 15);
	m_placedPieceCount = m_pieceList.m_entryCount;

	return result;
}

// FUNCTION: LEGORACERS 0x0049c820
void CarBuildModel::Serialize(LegoU8* p_dest)
{
	m_pieceList.Serialize(p_dest);
}

// FUNCTION: LEGORACERS 0x0049c840
void CarBuildModel::ExportModel(GolModelBase* p_model, GolMaterialLibrary* p_materials, GolTextureList* p_textures)
{
	GdbVertexArray* sourceVertices;
	GdbVertexArray* destVertices;
	LegoS32 i;
	LegoS32 materialCount = m_colorTable->GetMaterialCount();
	const LegoColorTable::MaterialUsage* materialUsage = m_colorTable->GetMaterialUsage();
	ColorRGBA color;
	MaterialTable* materialTable = m_colorTable->GetMaterialTable();
	GolModelBase* outputModel = p_model;
	GdbModelIndexArrayBase* sourceIndexArray;
	GdbModelIndexArrayBase* destIndexArray;
	GolVec2 texCoord;
	GolVec3 position;
	GolVec3 normal;
	GolMaterialParams params;

	GolModelMaterialTable* outputTable = outputModel->GetMaterialTable();
	LegoS32 outputMaterialIndex = 0;
	LegoS32 textureIndex = 0;
	for (i = 0; i < materialCount; i++) {
		if (materialUsage[i].m_used) {
			GolMaterial* sourceMaterial = static_cast<GolMaterial*>(materialTable->GetEntry(i));

			sourceMaterial->CopyParamsTo(&params);
			params.m_flags &= ~GolMaterial::c_flagCreated;

			GolMaterial* outputMaterial = p_materials->GetItem(outputMaterialIndex);
			if (sourceMaterial->GetFlags() & GolMaterial::c_flagTextured) {
				GolD3DTexture* outputTexture = p_textures->GetItem(textureIndex);
				GolD3DTexture* sourceTexture = static_cast<GolD3DTexture*>(sourceMaterial->GetTexture());

				outputTexture->SetNameRecord(sourceTexture->GetNameRecord());
				outputTexture->SetTextureFlags(sourceTexture->GetTextureFlags());
				outputTexture->CopyMipmapCountFrom(sourceTexture);
				color = sourceTexture->GetColorKey();
				outputTexture->SetColorKeyValue(color);
				params.m_texture = outputTexture;
				textureIndex++;
			}

			outputMaterial->SetParams(m_renderer, params);
			outputTable->SetEntry(outputMaterialIndex, outputMaterial);
			outputMaterialIndex++;
		}
	}

	for (i = 0; i < static_cast<LegoS32>(m_finalGroupCount); i++) {
		LegoU32 group = m_model->GetGroups()[i];
		if ((group & 0xe0000000) == 0x80000000) {
			LegoU32 materialOrder = materialUsage[group & 0xffff].m_order;
			outputModel->GetMutableGroups()[i] = 0x80000000;
			outputModel->GetMutableGroups()[i] |= materialOrder & 0xffffff;
			outputModel->SetDirty(TRUE);
		}
		else {
			outputModel->GetMutableGroups()[i] = group;
		}
	}

	m_model->GetVertexArray(&sourceVertices);
	m_model->GetIndexArrayInto(&sourceIndexArray);
	const GdbModelIndexArray::Indices* sourceIndices = static_cast<GdbModelIndexArray*>(sourceIndexArray)->GetIndices();

	outputModel->GetVertexArray(&destVertices);
	outputModel->GetIndexArrayInto(&destIndexArray);
	GdbModelIndexArray::Indices* destIndices = static_cast<GdbModelIndexArray*>(destIndexArray)->GetMutableIndices();
	::memcpy(destIndices, sourceIndices, sizeof(*destIndices) * m_finalTriangleCount);

	for (i = 0; i < static_cast<LegoS32>(m_finalVertexCount); i++) {
		sourceVertices->GetPosition(i, &position);
		destVertices->SetPosition(i, position);
		sourceVertices->GetTextureCoordinate(i, &texCoord);
		destVertices->SetTextureCoordinate(i, texCoord);
		sourceVertices->GetNormal(i, &normal);
		destVertices->SetNormal(i, normal);
		sourceVertices->GetColor(i, &color);
		destVertices->SetColor(i, color);
	}

	m_model->AddFlags(FALSE);
	m_model->AddFlagsWithBounds(FALSE, FALSE);
	outputModel->AddFlags(TRUE);
	outputModel->AddFlagsWithBounds(TRUE, TRUE);
}
