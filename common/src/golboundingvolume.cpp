#include "golboundingvolume.h"

#include "gdbvertexarray.h"
#include "golbinparser.h"
#include "golcamerabase.h"
#include "golerror.h"
#include "golmath.h"

DECOMP_SIZE_ASSERT(GolBoundingVolume::HitTriangle, 0x34)
DECOMP_SIZE_ASSERT(GolBoundingVolume::Triangle, 0x08)
DECOMP_SIZE_ASSERT(GolBoundingVolume::BspNode, 0x14)
DECOMP_SIZE_ASSERT(GolBoundingVolume::TraversalEntry, 0x0c)
DECOMP_SIZE_ASSERT(GolBoundingVolume, 0x64)
DECOMP_SIZE_ASSERT(GolBoundingVolume::BvbTxtParser, 0x1fc)

// The BSP plane normals are stored as 2.30 fixed point. Both originals keep this scale first in the
// object's .rdata, before the vtables, so it is named (a literal would come after them).
// GLOBAL: GOLDP 0x10056c38
const LegoFloat g_planeNormalScale = 1.0f / 1073741824.0f;

// The explicit zero initializers keep these in declaration order in .bss, as in both originals
// (the compiler orders uninitialized globals by name). The first four are unreferenced.

// GLOBAL: GOLDP 0x10063b70
// GLOBAL: LEGORACERS 0x004c26d8
GolVec3 g_unk0x004c26d8 = {0.0f, 0.0f, 0.0f};

// GLOBAL: GOLDP 0x10063b7c
// GLOBAL: LEGORACERS 0x004c26e4
undefined4 g_unk0x004c26e4 = 0;

// GLOBAL: GOLDP 0x10063b80
// GLOBAL: LEGORACERS 0x004c26e8
GolVec3 g_unk0x004c26e8 = {0.0f, 0.0f, 0.0f};

// GLOBAL: GOLDP 0x10063b8c
// GLOBAL: LEGORACERS 0x004c26f4
undefined4 g_unk0x004c26f4 = 0;

// GLOBAL: GOLDP 0x10063b90
// GLOBAL: LEGORACERS 0x004c26f8
GolVec3 g_edge0 = {0.0f, 0.0f, 0.0f};

// GLOBAL: GOLDP 0x10063b9c
// GLOBAL: LEGORACERS 0x004c2704
undefined4 g_unk0x004c2704 = 0;

// GLOBAL: GOLDP 0x10063ba0
// GLOBAL: LEGORACERS 0x004c2708
GolVec3 g_edge1 = {0.0f, 0.0f, 0.0f};

// GLOBAL: GOLDP 0x10063bac
// GLOBAL: LEGORACERS 0x004c2714
undefined4 g_unk0x004c2714 = 0;

// GLOBAL: GOLDP 0x10063bb0
// GLOBAL: LEGORACERS 0x004c2718
GolVec3 g_hitNormal = {0.0f, 0.0f, 0.0f};

// GLOBAL: GOLDP 0x10063bbc
// GLOBAL: LEGORACERS 0x004c2724
undefined4 g_unk0x004c2724 = 0;

// GLOBAL: GOLDP 0x10063bc0
// GLOBAL: LEGORACERS 0x004c2728
GolVec3 g_segmentDelta = {0.0f, 0.0f, 0.0f};

// FUNCTION: GOLDP 0x1001b770
GolBoundingVolume::GolBoundingVolume() : m_activeMaterialTable(&m_materialTable)
{
	m_nodeCount = 0;
	m_nodes = NULL;
	m_vertices = NULL;
	m_triangleCount = 0;
	m_triangles = NULL;
	m_traversalDepth = 0;
	m_traversalStack = NULL;
}

// FUNCTION: GOLDP 0x1001b7b0
GolBoundingVolume::~GolBoundingVolume()
{
	Destroy();
}

// FUNCTION: GOLDP 0x1001b800
void GolBoundingVolume::Load(GolRenderDevice* p_renderer, const LegoChar* p_name, LegoBool32 p_binary)
{
	if (m_nodes != NULL) {
		Destroy();
	}
	GolFileParser* parser;
	if (p_binary) {
		parser = new GolBinParser;
		if (parser == NULL) {
			GOL_FATALERROR(c_golErrorOutOfMemory);
		}
		parser->SetSuffix(".bvb");
	}
	else {
		parser = new BvbTxtParser;
		if (parser == NULL) {
			GOL_FATALERROR(c_golErrorOutOfMemory);
		}
	}
	parser->OpenFileForRead(p_name);
	GolFileParser::ParserTokenType token;
	while ((token = parser->GetNextToken()) != GolFileParser::e_syntaxerror) {
		switch (token) {
		case c_bvbMaterials:
			if (m_materialTable.GetRenderer() != NULL) {
				parser->HandleUnexpectedToken(GolFileParser::e_unsuportedKeyword);
			}
			m_materialTable.Parse(p_renderer, *parser);
			break;
		case c_bvbVertices:
			if (m_vertices != 0) {
				parser->HandleUnexpectedToken(GolFileParser::e_unsuportedKeyword);
			}
			m_vertices = new GdbVertexArray;
			if (m_vertices == NULL) {
				GOL_FATALERROR(c_golErrorOutOfMemory);
			}
			m_vertices->Parse(*parser);
			break;
		case c_bvbTriangles:
			ParseTriangles(*parser);
			break;
		case c_bvbNodes:
			ParseNodes(*parser);
			break;
		case c_bvbNodesFixedPoint:
			ParseNodesFixedPoint(*parser);
			break;
		default:
			parser->HandleUnexpectedToken(GolFileParser::e_syntaxerror);
		}
	}
	if (m_nodeCount != 0) {
		m_traversalDepth = ComputeTraversalDepth();
		m_traversalStack = new TraversalEntry[m_traversalDepth];
		if (m_traversalStack == NULL) {
			GOL_FATALERROR(c_golErrorOutOfMemory);
		}
	}
	parser->Dispose();
	if (parser != NULL) {
		delete parser;
	}
}

// FUNCTION: GOLDP 0x1001ba90
void GolBoundingVolume::Destroy()
{
	if (m_nodes != NULL) {
		if (m_vertices != NULL) {
			m_vertices->Destroy();
			if (m_vertices != NULL) {
				delete m_vertices;
			}
		}
		if (m_triangles != NULL) {
			delete[] m_triangles;
		}
		if (m_nodes != NULL) {
			delete[] m_nodes;
		}
		if (m_traversalStack != NULL) {
			delete[] m_traversalStack;
		}
		m_nodeCount = 0;
		m_nodes = NULL;
		m_vertices = 0;
		m_triangleCount = 0;
		m_triangles = NULL;
		m_activeMaterialTable = &m_materialTable;
		m_traversalDepth = 0;
		m_traversalStack = NULL;
	}
}

// FUNCTION: GOLDP 0x1001bb10
void GolBoundingVolume::ParseTriangles(GolFileParser& p_parser)
{
	LegoU32 i;

	m_triangleCount = p_parser.ReadBracketedCountAndLeftCurly();
	if (m_triangleCount == 0) {
		p_parser.HandleUnexpectedToken(GolFileParser::e_int);
	}
	m_triangles = new Triangle[m_triangleCount];
	if (m_triangles == NULL) {
		GOL_FATALERROR(c_golErrorOutOfMemory);
	}
	for (i = 0; i < m_triangleCount; i++) {
		m_triangles[i].m_vertex0 = p_parser.ReadInteger();
		m_triangles[i].m_vertex1 = p_parser.ReadInteger();
		m_triangles[i].m_vertex2 = p_parser.ReadInteger();
		m_triangles[i].m_materialIndex = p_parser.ReadInteger();
	}
	p_parser.ReadRightCurly();
}

// FUNCTION: GOLDP 0x1001bbb0
void GolBoundingVolume::ParseNodes(GolFileParser& p_parser)
{
	LegoU32 i;

	m_nodeCount = p_parser.ReadBracketedCountAndLeftCurly();
	if (m_nodeCount == 0) {
		p_parser.HandleUnexpectedToken(GolFileParser::e_int);
	}
	m_nodes = new BspNode[m_nodeCount];
	if (m_nodes == NULL) {
		GOL_FATALERROR(c_golErrorOutOfMemory);
	}
	for (i = 0; i < m_nodeCount; i++) {
		LegoU32 j;
		for (j = 0; j < 2; j++) {
			switch (p_parser.GetNextToken()) {
			case c_bvbChildLeaf:
				m_nodes[i].GetChildIndexSlot(j) = -2;
				break;
			case c_bvbChildNone:
				m_nodes[i].GetChildIndexSlot(j) = -1;
				break;
			case GolFileParser::e_int:
				m_nodes[i].GetChildIndexSlot(j) = p_parser.GetLastInt();
				break;
			default:
				p_parser.HandleUnexpectedToken(GolFileParser::e_syntaxerror);
				break;
			}
		}
		GolVec4 v;
		v.m_x = p_parser.ReadFloat();
		v.m_y = p_parser.ReadFloat();
		v.m_z = p_parser.ReadFloat();
		v.m_u = p_parser.ReadFloat();
		GolVec3* ptrVec = &m_nodes[i].m_planeNormal;
		ptrVec->m_x = v.m_x;
		ptrVec->m_y = v.m_y;
		ptrVec->m_z = v.m_z;
		m_nodes[i].m_firstTriangle = p_parser.ReadInteger();
		m_nodes[i].m_triangleCount = p_parser.ReadInteger();
	}
	p_parser.ReadRightCurly();
}

// FUNCTION: GOLDP 0x1001bd00
void GolBoundingVolume::ParseNodesFixedPoint(GolFileParser& p_parser)
{
	LegoU32 i;

	m_nodeCount = p_parser.ReadBracketedCountAndLeftCurly();
	if (m_nodeCount == 0) {
		p_parser.HandleUnexpectedToken(GolFileParser::e_int);
	}
	m_nodes = new BspNode[m_nodeCount];
	if (m_nodes == NULL) {
		GOL_FATALERROR(c_golErrorOutOfMemory);
	}
	for (i = 0; i < m_nodeCount; i++) {
		LegoU32 j;
		for (j = 0; j < 2; j++) {
			LegoS32 v = p_parser.ReadInteger();
			if (v < 0) {
				if (v == -1) {
					m_nodes[i].GetChildIndexSlot(j) = -1;
				}
				else if (v == -2) {
					m_nodes[i].GetChildIndexSlot(j) = -2;
				}
				else {
					p_parser.HandleUnexpectedToken(GolFileParser::e_syntaxerror);
				}
			}
			else {
				m_nodes[i].GetChildIndexSlot(j) = v;
			}
		}
		int i3[3];
		i3[0] = p_parser.ReadInteger();
		i3[1] = p_parser.ReadInteger();
		i3[2] = p_parser.ReadInteger();
		GolVec3* ptrVec = &m_nodes[i].m_planeNormal;
		ptrVec->m_x = static_cast<float>(i3[0]) * g_planeNormalScale;
		ptrVec->m_y = static_cast<float>(i3[1]) * g_planeNormalScale;
		ptrVec->m_z = static_cast<float>(i3[2]) * g_planeNormalScale;
		m_nodes[i].m_firstTriangle = p_parser.ReadInteger();
		m_nodes[i].m_triangleCount = p_parser.ReadInteger();
	}
	p_parser.ReadRightCurly();
}

// FUNCTION: GOLDP 0x1001be50
undefined4 GolBoundingVolume::ComputeTraversalDepth()
{
	LegoU16* stack = new LegoU16[m_nodeCount];
	if (stack == NULL) {
		GOL_FATALERROR(c_golErrorOutOfMemory);
	}

	LegoU32 index = 0;
	LegoU32 maxStackSize = 0;
	LegoU32 stackSize = 0;
	LegoU32 prevIndex = 0;
	*stack = 0;
	LegoU16* stackHead = stack;

	for (;;) {
		BspNode* obj = &m_nodes[index];
		if (stackSize > maxStackSize) {
			maxStackSize = stackSize;
		}

		LegoU32 rightIndex = obj->m_childIndices[1];
		if (prevIndex != rightIndex) {
			LegoU32 leftIndex = obj->m_childIndices[0];
			if (prevIndex != leftIndex && leftIndex != 0xffff && leftIndex != 0xfffe) {
				stackSize++;
				stackHead++;
				prevIndex = index;
				index = leftIndex;
				*stackHead = leftIndex;
				continue;
			}
			if (rightIndex != 0xffff && rightIndex != 0xfffe) {
				stackSize++;
				stackHead++;
				prevIndex = index;
				index = rightIndex;
				*stackHead = rightIndex;
				continue;
			}
		}

		if (stackSize < 1) {
			break;
		}
		prevIndex = index;
		stackSize--;
		stackHead--;
		index = *stackHead;
	}
	delete[] stack;
	return maxStackSize + 1;
}

static LegoFloat DotProduct(GolVec3* p_left, GolVec3* p_right);

// FUNCTION: LEGORACERS 0x00403fa0
LegoBool32 GolBoundingVolume::IntersectSegment(
	GolVec3* p_start,
	GolVec3* p_end,
	HitTriangle* p_record,
	GolVec3* p_hit,
	RaceEventRecord** p_hitRecord,
	LegoFloat* p_amountOut
)
{
	GolVec3 delta;
	GolVec3 scaledDelta;
	LegoU32 childIndex;

	m_segmentStart = *p_start;
	m_segmentEnd = *p_end;
	m_hitTriangle = p_record;
	m_hitPoint = p_hit;
	m_hitRecord = p_hitRecord;
	m_hitAmount = p_amountOut;

	TraversalEntry* stack = m_traversalStack;
	stack->m_stage = 0;
	stack->m_nodeIndex = 0;

	GolVec3* vertices = m_vertices->GetPositions();
	BspNode* node = m_nodes;

	for (;;) {
		LegoU32 stage = stack->m_stage;
		if (stage == 0) {
			Triangle* firstTriangle = &m_triangles[node->m_firstTriangle];
			GolVec3* planePoint = &vertices[firstTriangle->m_vertex0];
			stack->m_planePoint = planePoint;

			delta.m_x = p_start->m_x - planePoint->m_x;
			delta.m_y = p_start->m_y - planePoint->m_y;
			delta.m_z = p_start->m_z - planePoint->m_z;

			LegoFloat startDistance = GolCameraBase::Dot(&node->m_planeNormal, &delta);
			stack->m_startDistance = startDistance;

			if (startDistance <= 0.0f) {
				childIndex = node->m_childIndices[1];
			}
			else {
				childIndex = node->m_childIndices[0];
			}

			stack->m_stage++;
			if (childIndex < c_invalidChildIndex) {
				stack++;
				node = &m_nodes[childIndex];
				stack->m_nodeIndex = childIndex;
				stack->m_stage = 0;
			}
		}
		else if (stage == 1) {
			stack->m_stage++;

			GolVec3* planePoint = stack->m_planePoint;
			delta.m_x = p_end->m_x - planePoint->m_x;
			delta.m_y = p_end->m_y - planePoint->m_y;
			delta.m_z = p_end->m_z - planePoint->m_z;

			LegoFloat endDistance = GolCameraBase::Dot(&node->m_planeNormal, &delta);

			if (endDistance <= 0.0f) {
				if (stack->m_startDistance <= 0.0f) {
					continue;
				}

				m_startDistance = stack->m_startDistance;
				m_endDistance = -endDistance;
				childIndex = node->m_childIndices[1];
			}
			else {
				if (stack->m_startDistance > 0.0f) {
					continue;
				}

				m_startDistance = -stack->m_startDistance;
				m_endDistance = endDistance;
				childIndex = node->m_childIndices[0];
			}

			m_hitNode = node;
			GolVec3* segmentStart = &m_segmentStart;
			GolVec3* segmentEnd = &m_segmentEnd;
			g_segmentDelta.m_x = segmentEnd->m_x - segmentStart->m_x;
			g_segmentDelta.m_y = segmentEnd->m_y - segmentStart->m_y;
			g_segmentDelta.m_z = segmentEnd->m_z - segmentStart->m_z;

			GolVec3* hitPoint = m_hitPoint;
			LegoFloat amount = m_startDistance;
			amount /= m_startDistance + m_endDistance;
			GolCameraBase::Scale(&g_segmentDelta, amount, &scaledDelta);
			GolCameraBase::Add(segmentStart, &scaledDelta, hitPoint);

			GolVec3* positions = m_vertices->GetPositions();
			Triangle* triangle = &m_triangles[m_hitNode->m_firstTriangle];
			Triangle* endTriangle = triangle + m_hitNode->m_triangleCount;
			Triangle* candidate = NULL;

			m_hitNode->GetPlaneNormal(&g_hitNormal);
			m_hitTriangle->m_normal.m_x = g_hitNormal.m_x;
			m_hitTriangle->m_normal.m_y = g_hitNormal.m_y;
			m_hitTriangle->m_normal.m_z = g_hitNormal.m_z;

			for (; triangle < endTriangle; triangle++) {
				m_hitTriangle->m_vertex0 = positions[triangle->m_vertex0];
				m_hitTriangle->m_vertex1 = positions[triangle->m_vertex1];
				m_hitTriangle->m_vertex2 = positions[triangle->m_vertex2];

				if (GolMath::PointInTriangle(m_hitPoint, m_hitTriangle->GetFloatData())) {
					GolCameraBase::Subtract(&m_hitTriangle->m_vertex0, &m_hitTriangle->m_vertex1, &g_edge0);
					GolCameraBase::Subtract(&m_hitTriangle->m_vertex2, &m_hitTriangle->m_vertex1, &g_edge1);
					GolCameraBase::Cross(&g_edge1, &g_edge0, &g_hitNormal);

					if (DotProduct(&g_hitNormal, &g_segmentDelta) <= 0.0f) {
						GolMath::NormalizeVector3(g_hitNormal, &g_hitNormal);
						m_hitTriangle->m_normal.m_x = g_hitNormal.m_x;
						m_hitTriangle->m_normal.m_y = g_hitNormal.m_y;
						m_hitTriangle->m_normal.m_z = g_hitNormal.m_z;
						LegoFloat vx = m_hitTriangle->m_vertex0.m_x;
						LegoFloat vy = m_hitTriangle->m_vertex0.m_y;
						LegoFloat vz = m_hitTriangle->m_vertex0.m_z;
						m_hitTriangle->m_planeDistance =
							-(vz * g_hitNormal.m_z + vy * g_hitNormal.m_y + vx * g_hitNormal.m_x);

						if (m_hitRecord) {
							*m_hitRecord = static_cast<RaceEventRecord*>(
								m_activeMaterialTable->m_entries[triangle->m_materialIndex]
							);
						}

						if (m_hitAmount) {
							*m_hitAmount = amount;
						}

						goto done;
					}

					candidate = triangle;
				}
			}

			if (candidate) {
				m_hitTriangle->m_vertex0 = positions[candidate->m_vertex0];
				m_hitTriangle->m_vertex1 = positions[candidate->m_vertex1];
				m_hitTriangle->m_vertex2 = positions[candidate->m_vertex2];

				GolMath::NormalizeVector3(g_hitNormal, &g_hitNormal);
				m_hitTriangle->m_normal.m_x = g_hitNormal.m_x;
				m_hitTriangle->m_normal.m_y = g_hitNormal.m_y;
				m_hitTriangle->m_normal.m_z = g_hitNormal.m_z;
				LegoFloat vx = m_hitTriangle->m_vertex0.m_x;
				LegoFloat vy = m_hitTriangle->m_vertex0.m_y;
				LegoFloat vz = m_hitTriangle->m_vertex0.m_z;
				m_hitTriangle->m_planeDistance = -(vz * g_hitNormal.m_z + vy * g_hitNormal.m_y + vx * g_hitNormal.m_x);

				if (m_hitRecord) {
					*m_hitRecord =
						static_cast<RaceEventRecord*>(m_activeMaterialTable->m_entries[candidate->m_materialIndex]);
				}

				if (m_hitAmount) {
					*m_hitAmount = amount;
				}

				goto done;
			}

			if (childIndex < c_invalidChildIndex) {
				stack++;
				node = &m_nodes[childIndex];
				stack->m_nodeIndex = childIndex;
				stack->m_stage = 0;
			}
		}
		else {
			stack--;
			if (stack < m_traversalStack) {
				return FALSE;
			}

			node = &m_nodes[stack->m_nodeIndex];
		}
	}
done:
	return TRUE;
}

// FUNCTION: LEGORACERS 0x004044f0
static LegoFloat DotProduct(GolVec3* p_left, GolVec3* p_right)
{
	return p_left->m_z * p_right->m_z + p_left->m_y * p_right->m_y + p_left->m_x * p_right->m_x;
}

// FUNCTION: LEGORACERS 0x00404510
GolVec3* GolCameraBase::Cross(GolVec3* p_left, GolVec3* p_right, GolVec3* p_dest)
{
	LegoFloat x = p_left->m_y;
	x *= p_right->m_z;
	x -= p_left->m_z * p_right->m_y;
	p_dest->m_x = x;

	LegoFloat y = p_left->m_z;
	y *= p_right->m_x;
	LegoFloat ySub = p_right->m_z;
	ySub *= p_left->m_x;
	y -= ySub;
	p_dest->m_y = y;

	LegoFloat z = p_right->m_y;
	z *= p_left->m_x;
	LegoFloat zSub = p_left->m_y;
	zSub *= p_right->m_x;
	z -= zSub;
	p_dest->m_z = z;

	return p_left;
}

// FUNCTION: LEGORACERS 0x00404550
GolVec3* GolCameraBase::Add(GolVec3* p_left, GolVec3* p_right, GolVec3* p_dest)
{
	p_dest->m_x = p_left->m_x + p_right->m_x;
	p_dest->m_y = p_left->m_y + p_right->m_y;
	p_dest->m_z = p_left->m_z + p_right->m_z;

	return p_left;
}

// FUNCTION: LEGORACERS 0x00404580
GolVec3* GolCameraBase::Subtract(GolVec3* p_left, GolVec3* p_right, GolVec3* p_dest)
{
	p_dest->m_x = p_left->m_x - p_right->m_x;
	p_dest->m_y = p_left->m_y - p_right->m_y;
	p_dest->m_z = p_left->m_z - p_right->m_z;

	return p_left;
}

// FUNCTION: LEGORACERS 0x004045b0
GolVec3* GolCameraBase::Scale(GolVec3* p_src, LegoFloat p_scale, GolVec3* p_dest)
{
	p_dest->m_x = p_scale * p_src->m_x;

	LegoFloat y = p_src->m_y;
	y *= p_scale;
	p_dest->m_y = y;

	LegoFloat z = p_src->m_z;
	z *= p_scale;
	p_dest->m_z = z;

	return p_src;
}
