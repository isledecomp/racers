#ifndef DECALGEOMETRY_H
#define DECALGEOMETRY_H

#include "decomp.h"
#include "gdbmodelindexarray.h"
#include "golmath.h"
#include "golmodelentity.h"
#include "surface/color.h"
#include "types.h"

class GolCollidableEntity;
class GolRenderDevice;
class GdbVertexArray;
class GolExport;
class GolModelBase;

// SIZE 0x11c
class DecalGeometry {
public:
	enum {
		c_commandMask = 0xe0000000,
		c_commandVertices = 0x00000000,
		c_commandModelFlags = 0x80000000,
		c_commandPolygon = 0x20000000,
		c_commandEnd = 0xc0000000,
		c_commandModelFlagBit17 = 1 << 17,
		c_commandVertexMask = 0xffff,
		c_floatOneBits = 0x3f800000,
		c_clipYMaxMask = 0x8fffffff,
		c_clipXMaxMask = 0x20000000,
		c_clipYMinMask = 0x9fffffff,
		c_clipXMinFlag = 1 << 0,
		c_clipXMaxFlag = 1 << 1,
		c_clipYMinFlag = 1 << 2,
		c_clipYMaxFlag = 1 << 3,
		c_projectedVertexCount = 64,
		c_projectedScratchVertexCount = 12,
	};

	// SIZE 0x04
	union FloatBits {
		LegoFloat m_float; // 0x00
		LegoU32 m_bits;    // 0x00
	};

	// SIZE 0x08
	union ProjectedCoordinates {
		struct {
			FloatBits m_x; // 0x000
			FloatBits m_y; // 0x004
		};
		GolVec2 m_vec; // 0x000
	};

	// SIZE 0x20
	struct ProjectedVertex {
		GolVec3 m_position;               // 0x000
		ProjectedCoordinates m_projected; // 0x00c
		LegoU32 m_clipFlags;              // 0x014
		undefined4 m_unk0x018;            // 0x018
		undefined4 m_unk0x01c;            // 0x01c
	};

	DecalGeometry();
	~DecalGeometry();
	void Initialize(GolExport* p_golExport, GolRenderDevice* p_renderer, LegoU32 p_count);
	void Destroy();
	void Draw(GolRenderDevice* p_renderer);
	LegoU8 SetColor(const ColorRGBA* p_color);
	GolModelBase* GetModel() const { return m_model; }
	LegoU32 GetVertexCount() const { return m_vertexCount; }
	LegoU32 GetTriangleCount() const { return m_triangleCount; }
	GolModelEntity& GetEntity() { return m_entity; }
	void SetWidth(LegoFloat p_width) { m_width = p_width; }
	void SetLength(LegoFloat p_length) { m_length = p_length; }
	void SetDepth(LegoFloat p_depth) { m_depth = p_depth; }
	void SetCenter(const GolVec3& p_center)
	{
		m_center.m_x = p_center.m_x;
		m_center.m_y = p_center.m_y;
		m_center.m_z = p_center.m_z;
	}

	void Project(GolCollidableEntity* p_collidable);
	void BeginGeometry(GolModelBase* p_model);
	void ProcessGroups(GolModelBase* p_model, LegoU32 p_firstCommand, LegoU32 p_commandCount);
	void EndGeometry(GolModelBase* p_model);
	void SetOrientation(GolVec3* p_normal, GolVec3* p_lengthAxis);
	void ComputeProjection();
	void TransformVertices(LegoU32 p_destIndex, LegoU32 p_firstVertex, LegoU32 p_vertexCount);
	void EmitPolygon(LegoU32 p_firstPolygon, LegoU32 p_polygonCount);
	void EmitTriangle(ProjectedVertex* p_vertex0, ProjectedVertex* p_vertex1, ProjectedVertex* p_vertex2);
	void FlushBatch();
	GolVec3* ComputeQueryPoints();

public:
	enum {
		c_initialized = 1 << 0,
		c_hasGeometry = 1 << 2,
	};

	GolExport* m_golExport;       // 0x000
	GolModelBase* m_model;        // 0x004
	GdbVertexArray* m_vertices;   // 0x008
	LegoU8* m_indexBytes;         // 0x00c
	GolModelEntity m_entity;      // 0x010
	LegoU32 m_vertexCapacity;     // 0x0a0
	LegoU32 m_triangleCapacity;   // 0x0a4
	LegoU32 m_batchFirstVertex;   // 0x0a8
	LegoU32 m_batchFirstTriangle; // 0x0ac
	LegoU32 m_vertexCount;        // 0x0b0
	LegoU32 m_triangleCount;      // 0x0b4
	LegoU32 m_groupIndex;         // 0x0b8
	LegoU32 m_batchVertexCount;   // 0x0bc
	LegoU32 m_batchTriangleCount; // 0x0c0
	GolVec3 m_widthAxis;          // 0x0c4
	GolVec3 m_lengthAxis;         // 0x0d0
	GolVec3 m_normal;             // 0x0dc
	GolVec3 m_center;             // 0x0e8
	GolVec3 m_position;           // 0x0f4
	LegoU32 m_flags;              // 0x100
	LegoFloat m_width;            // 0x104
	LegoFloat m_length;           // 0x108
	LegoFloat m_depth;            // 0x10c
	ColorRGBA m_color;            // 0x110

private:
	GdbVertexArray* m_sourceVertices; // 0x114
	union {
		LegoU8* m_sourceIndexBytes;
		const GdbModelIndexArray::Indices* m_sourceIndices;
	}; // 0x118
};

#endif // DECALGEOMETRY_H
