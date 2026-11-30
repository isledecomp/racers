#include "golboundingshape.h"

#include "golbinparser.h"
#include "golerror.h"
#include "golviewfrustum.h"

DECOMP_SIZE_ASSERT(GolBoundingShape::BdbTxtParser, 0x1fc)
DECOMP_SIZE_ASSERT(GolBoundingShape::TreeNode, 0x20)
DECOMP_SIZE_ASSERT(GolBoundingShape::TreeNode::Node, 0x1c)
DECOMP_SIZE_ASSERT(GolBoundingShape::TreeNode::Payload, 0x1c)
DECOMP_SIZE_ASSERT(GolBoundingShape::Bounds, 0x18)
DECOMP_SIZE_ASSERT(GolBoundingShape, 0x2c)

inline LegoFloat VisiblePlaneDot(const GolBoundingShape::TreeNode* p_entry, const GolVec3& p_point)
{
	LegoFloat result = p_entry->m_data.m_plane.m_normalZ;
	LegoFloat z = p_point.m_z;
	result *= z;
	LegoFloat y = p_entry->m_data.m_plane.m_normalY;
	LegoFloat rightY = p_point.m_y;
	y *= rightY;
	result += y;
	result += p_entry->m_data.m_plane.m_normalX * p_point.m_x;
	return result;
}

inline LegoFloat CornerDot(const GolBoundingShape::TreeNode* p_entry, const GolVec3& p_point)
{
	LegoFloat result = p_entry->m_data.m_plane.m_normalZ;
	result *= p_point.m_z;
	LegoFloat y = p_entry->m_data.m_plane.m_normalY;
	y *= p_point.m_y;
	result += y;
	LegoFloat x = p_entry->m_data.m_plane.m_normalX;
	x *= p_point.m_x;
	result += x;
	return result;
}

inline LegoFloat FirstCornerDot(const GolBoundingShape::TreeNode* p_entry, const GolVec3& p_point)
{
	LegoFloat result = p_entry->m_data.m_plane.m_normalZ;
	result *= p_point.m_z;
	LegoFloat y = p_entry->m_data.m_plane.m_normalY;
	y *= p_point.m_y;
	result += y;
	LegoFloat x = p_point.m_x;
	x *= p_entry->m_data.m_plane.m_normalX;
	result += x;
	return result;
}

static LegoBool32 HasPositiveCorner(const GolBoundingShape::TreeNode* p_entry, const GolViewFrustum* p_frustum)
{
	LegoFloat threshold = -p_entry->m_data.m_plane.m_distance;
	return FirstCornerDot(p_entry, p_frustum->m_corners[0]) >= threshold ||
		   CornerDot(p_entry, p_frustum->m_corners[3]) >= threshold ||
		   CornerDot(p_entry, p_frustum->m_corners[1]) >= threshold ||
		   CornerDot(p_entry, p_frustum->m_corners[2]) >= threshold;
}

static LegoBool32 HasNegativeCorner(const GolBoundingShape::TreeNode* p_entry, const GolViewFrustum* p_frustum)
{
	LegoFloat threshold = -p_entry->m_data.m_plane.m_distance;
	return FirstCornerDot(p_entry, p_frustum->m_corners[0]) <= threshold ||
		   CornerDot(p_entry, p_frustum->m_corners[3]) <= threshold ||
		   CornerDot(p_entry, p_frustum->m_corners[1]) <= threshold ||
		   CornerDot(p_entry, p_frustum->m_corners[2]) <= threshold;
}

// FUNCTION: GOLDP 0x1001adc0
GolBoundingShape::GolBoundingShape()
{
	m_nodeCount = 0;
	m_nodes = NULL;
	m_root = NULL;
	m_visitStamp = 0;
	m_boundsCount = 0;
	m_bounds = NULL;
	m_pvsIndexCount = 0;
	m_pvsIndices = NULL;
	m_firstVisibleLeaf = 0;
	m_lastVisibleLeaf = 0;
}

// FUNCTION: GOLDP 0x1001adf0
GolBoundingShape::~GolBoundingShape()
{
	Destroy();
}

// FUNCTION: GOLDP 0x1001ae50
void GolBoundingShape::Deserialize(const LegoChar* p_path, LegoBool32 p_binary)
{
	LegoS32 i;

	if (m_nodes != NULL) {
		Destroy();
	}

	GolFileParser* parser;
	if (p_binary) {
		parser = new GolBinParser;
		if (parser == NULL) {
			GOL_FATALERROR(c_golErrorOutOfMemory);
		}
		parser->SetSuffix(".bdb");
	}
	else {
		parser = new BdbTxtParser;
		if (parser == NULL) {
			GOL_FATALERROR(c_golErrorOutOfMemory);
		}
	}

	parser->OpenFileForRead(p_path);

	GolFileParser::ParserTokenType token;

	while ((token = parser->GetNextToken()) != 0) {
		switch (token) {
		case BdbTxtParser::e_nodes:
			ParseNodes(*parser);
			break;
		case BdbTxtParser::e_bounds:
			ParseBounds(*parser);
			break;
		case BdbTxtParser::e_pvsIndices:
			m_pvsIndexCount = parser->ReadBracketedCountAndLeftCurly();
			if (m_pvsIndexCount == 0) {
				parser->HandleUnexpectedToken(GolFileParser::e_int);
			}

			m_pvsIndices = new LegoU16[m_pvsIndexCount];
			if (m_pvsIndices == NULL) {
				GOL_FATALERROR(c_golErrorOutOfMemory);
			}

			for (i = 0; i < m_pvsIndexCount; i++) {
				m_pvsIndices[i] = parser->ReadInteger();
			}

			parser->ReadRightCurly();
			break;
		default:
			parser->HandleUnexpectedToken(GolFileParser::e_syntaxerror);
			break;
		}
	}

	parser->Dispose();
	delete parser;
}

// FUNCTION: GOLDP 0x1001b010
void GolBoundingShape::ParseNodes(GolFileParser& p_parser)
{
	LegoU32 i;

	m_nodeCount = p_parser.ReadBracketedCountAndLeftCurly();
	if (m_nodeCount == 0) {
		p_parser.HandleUnexpectedToken(GolFileParser::e_int);
	}

	m_root = m_nodes = new TreeNode[m_nodeCount];
	if (m_nodes == NULL) {
		GOL_FATALERROR(c_golErrorOutOfMemory);
	}

	for (i = 0; i < m_nodeCount; i++) {
		GolFileParser::ParserTokenType type = p_parser.GetNextToken();
		TreeNode* obj = &m_nodes[i];

		if (type == BdbTxtParser::e_plane) {
			obj->m_type = TreeNode::e_plane;
			obj->m_data.m_plane.m_frontStamp = 0;
			obj->m_data.m_plane.m_backStamp = 0;

			if (p_parser.ReadInteger() < 0) {
				obj->m_nextLeafIndex = TreeNode::c_invalidIndex;
				m_root = obj;
			}
			else {
				obj->m_nextLeafIndex = p_parser.GetLastInt();
			}

			if (p_parser.ReadInteger() < 0) {
				obj->m_data.m_plane.m_frontChild = TreeNode::c_invalidIndex;
			}
			else {
				obj->m_data.m_plane.m_frontChild = p_parser.GetLastInt();
			}

			if (p_parser.ReadInteger() < 0) {
				obj->m_data.m_plane.m_backChild = TreeNode::c_invalidIndex;
				if (obj->m_data.m_plane.m_frontChild == TreeNode::c_invalidIndex) {
					p_parser.HandleUnexpectedToken(GolFileParser::e_unsuported);
				}
			}
			else {
				obj->m_data.m_plane.m_backChild = p_parser.GetLastInt();
			}

			obj->m_data.m_plane.m_normalX = p_parser.ReadFloat();
			obj->m_data.m_plane.m_normalY = p_parser.ReadFloat();
			obj->m_data.m_plane.m_normalZ = p_parser.ReadFloat();
			obj->m_data.m_plane.m_distance = p_parser.ReadFloat();
		}
		else if (type == BdbTxtParser::e_leaf) {
			obj->m_type = TreeNode::e_leaf;

			if (p_parser.ReadInteger() < 0) {
				obj->m_nextLeafIndex = TreeNode::c_invalidIndex;
				m_root = obj;
			}
			else {
				obj->m_nextLeafIndex = p_parser.GetLastInt();
			}

			obj->m_data.m_node.m_firstGroup = p_parser.ReadInteger();
			obj->m_data.m_node.m_groupCount = p_parser.ReadInteger();
			obj->m_data.m_node.m_boundsIndex = p_parser.ReadInteger();
			obj->m_data.m_node.m_pvsStart = p_parser.ReadInteger();
			obj->m_data.m_node.m_pvsCount = p_parser.ReadInteger();
		}
		else {
			p_parser.HandleUnexpectedToken(GolFileParser::e_syntaxerror);
		}
	}

	p_parser.ReadRightCurly();
}

// FUNCTION: GOLDP 0x1001b1a0
void GolBoundingShape::ParseBounds(GolFileParser& p_parser)
{
	LegoS32 i;

	m_boundsCount = p_parser.ReadBracketedCountAndLeftCurly();
	if (m_boundsCount == 0) {
		p_parser.HandleUnexpectedToken(GolFileParser::e_int);
	}

	m_bounds = new Bounds[m_boundsCount];
	if (m_bounds == NULL) {
		GOL_FATALERROR(c_golErrorOutOfMemory);
	}

	for (i = 0; i < m_boundsCount; i++) {
		m_bounds[i].m_minX = p_parser.ReadFloat();
		m_bounds[i].m_minY = p_parser.ReadFloat();
		m_bounds[i].m_minZ = p_parser.ReadFloat();
		m_bounds[i].m_maxX = p_parser.ReadFloat();
		m_bounds[i].m_maxY = p_parser.ReadFloat();
		m_bounds[i].m_maxZ = p_parser.ReadFloat();
	}

	p_parser.ReadRightCurly();
}

// FUNCTION: GOLDP 0x1001b260
void GolBoundingShape::Destroy()
{
	m_nodeCount = 0;
	m_visitStamp = 0;

	if (m_nodes != NULL) {
		delete[] m_nodes;
		m_nodes = NULL;
	}

	m_boundsCount = 0;

	if (m_bounds != NULL) {
		delete[] m_bounds;
		m_bounds = NULL;
	}

	m_pvsIndexCount = 0;

	if (m_pvsIndices != NULL) {
		delete[] m_pvsIndices;
		m_pvsIndices = NULL;
	}

	m_firstVisibleLeaf = 0;
	m_lastVisibleLeaf = 0;
}

// FUNCTION: LEGORACERS 0x00403cc0
void GolBoundingShape::CollectLeavesAtPoints(GolVec3* p_points, LegoU32 p_pointCount)
{
	LegoFloat planeOffset;
	m_visitStamp++;
	TreeNode* node = m_root;

	while (node->m_type == TreeNode::e_plane) {
		LegoFloat dot = node->m_data.m_plane.m_normalZ;
		dot *= p_points->m_z;
		dot += node->m_data.m_plane.m_normalY * p_points->m_y;
		LegoFloat dotX = p_points->m_x;
		dotX *= node->m_data.m_plane.m_normalX;
		dot += dotX;
		dot += node->m_data.m_plane.m_distance;

		if (dot < 0.0f && node->m_data.m_plane.m_backChild != TreeNode::c_invalidIndex) {
			node->m_data.m_plane.m_backStamp = m_visitStamp;
			node = &m_nodes[node->m_data.m_plane.m_backChild];
		}
		else if (node->m_data.m_plane.m_frontChild == TreeNode::c_invalidIndex) {
			node->m_data.m_plane.m_backStamp = m_visitStamp;
			node = &m_nodes[node->m_data.m_plane.m_backChild];
		}
		else {
			node->m_data.m_plane.m_frontStamp = m_visitStamp;
			node = &m_nodes[node->m_data.m_plane.m_frontChild];
		}
	}

	node->m_data.m_node.m_previous = NULL;
	node->m_data.m_node.m_next = NULL;
	if (node->m_nextLeafIndex == TreeNode::c_invalidIndex) {

		m_lastVisibleLeaf = (&node->m_data.m_node);
		m_firstVisibleLeaf = (&node->m_data.m_node);
		return;
	}

	LegoU32 count = p_pointCount;
	TreeNode* firstNode = node;
	TreeNode* previousNode = node;
	node = &m_nodes[node->m_nextLeafIndex];
	LegoU32 stamp;

	for (;;) {
		stamp = m_visitStamp;

		if (node->m_data.m_plane.m_frontStamp != stamp) {
			if (node->m_data.m_plane.m_backStamp != stamp) {
				LegoFloat dot = node->m_data.m_plane.m_normalZ;
				dot *= p_points->m_z;
				dot += node->m_data.m_plane.m_normalY * p_points->m_y;
				dot += node->m_data.m_plane.m_normalX * p_points->m_x;

				if (dot < -node->m_data.m_plane.m_distance) {
					node->m_data.m_plane.m_backStamp = stamp;
					if (node->m_data.m_plane.m_backChild == TreeNode::c_invalidIndex) {
						continue;
					}

					node = &m_nodes[node->m_data.m_plane.m_backChild];
				}
				else {
					node->m_data.m_plane.m_frontStamp = stamp;
					if (node->m_data.m_plane.m_frontChild == TreeNode::c_invalidIndex) {
						continue;
					}

					node = &m_nodes[node->m_data.m_plane.m_frontChild];
				}
			}
			else {
				node->m_data.m_plane.m_frontStamp = stamp;
				if (node->m_data.m_plane.m_frontChild == TreeNode::c_invalidIndex) {
					continue;
				}
				LegoU32 i = 1;
				if (i >= count) {
					continue;
				}

				planeOffset = -node->m_data.m_plane.m_distance;
				LegoFloat* vertexY = &p_points[i].m_y;
				while (i < count) {
					LegoFloat dot = vertexY[1] * node->m_data.m_plane.m_normalZ;
					dot += node->m_data.m_plane.m_normalY * vertexY[0];
					dot += vertexY[-1] * node->m_data.m_plane.m_normalX;
					if (dot > planeOffset) {
						break;
					}

					i++;
					vertexY += 3;
				}

				if (i >= count) {
					continue;
				}

				node = &m_nodes[node->m_data.m_plane.m_frontChild];
			}
		}
		else {
			if (node->m_data.m_plane.m_backStamp != stamp) {
				node->m_data.m_plane.m_backStamp = stamp;
				if (node->m_data.m_plane.m_backChild == TreeNode::c_invalidIndex) {
					continue;
				}
				LegoU32 i = 1;
				if (count <= i) {
					continue;
				}

				planeOffset = -node->m_data.m_plane.m_distance;
				LegoFloat* vertexY = &p_points[i].m_y;
				while (i < count) {
					LegoFloat dot = vertexY[1] * node->m_data.m_plane.m_normalZ;
					dot += node->m_data.m_plane.m_normalY * vertexY[0];
					dot += vertexY[-1] * node->m_data.m_plane.m_normalX;
					if (dot < planeOffset) {
						break;
					}

					i++;
					vertexY += 3;
				}

				if (i >= count) {
					continue;
				}

				node = &m_nodes[node->m_data.m_plane.m_backChild];
			}
			else {
				if (node->m_nextLeafIndex == TreeNode::c_invalidIndex) {
					break;
				}

				node = &m_nodes[node->m_nextLeafIndex];
				continue;
			}
		}

		if (node->m_type != TreeNode::e_plane) {
			previousNode->m_data.m_node.m_next = &node->m_data.m_node;
			node->m_data.m_node.m_previous = &previousNode->m_data.m_node;
			node->m_data.m_node.m_next = NULL;
			previousNode = node;
			node = &m_nodes[node->m_nextLeafIndex];
		}
	}

	m_firstVisibleLeaf = &firstNode->m_data.m_node;
	m_lastVisibleLeaf = &previousNode->m_data.m_node;
}

// FUNCTION: LEGORACERS 0x00403f20
void GolBoundingShape::MirrorY()
{
	LegoU32 i;
	for (i = 0; i < m_nodeCount; i++) {
		TreeNode* entry = &m_nodes[i];
		if (entry->m_type == TreeNode::e_plane) {
			entry->m_data.m_plane.m_normalY = -entry->m_data.m_plane.m_normalY;
		}
	}

	LegoS32 j;
	for (j = 0; j < m_boundsCount; j++) {
		m_bounds[j].m_minY = -m_bounds[j].m_minY;
		m_bounds[j].m_maxY = -m_bounds[j].m_maxY;
	}
}

// FUNCTION: GOLDP 0x1001b2c0
void GolBoundingShape::CollectVisibleLeaves(
	const GolViewFrustum* p_frustum,
	TreeNode::Node** p_first,
	TreeNode::Node** p_last
)
{
	TreeNode* entry;
	TreeNode* lastEntry;
	TreeNode* firstEntry;
	m_visitStamp++;
	entry = m_root;
	while (entry->m_type == TreeNode::e_plane) {
		LegoFloat distance = VisiblePlaneDot(entry, p_frustum->m_position) + entry->m_data.m_plane.m_distance;
		if (distance < 0.0f && entry->m_data.m_plane.m_backChild != TreeNode::c_invalidIndex) {
			entry->m_data.m_plane.m_backStamp = m_visitStamp;
			entry = &m_nodes[entry->m_data.m_plane.m_backChild];
		}
		else if (entry->m_data.m_plane.m_frontChild == TreeNode::c_invalidIndex) {
			entry->m_data.m_plane.m_backStamp = m_visitStamp;
			entry = &m_nodes[entry->m_data.m_plane.m_backChild];
		}
		else {
			entry->m_data.m_plane.m_frontStamp = m_visitStamp;
			entry = &m_nodes[entry->m_data.m_plane.m_frontChild];
		}
	}
	entry->m_data.m_node.m_previous = NULL;
	entry->m_data.m_node.m_next = NULL;
	entry->m_data.m_node.m_linked = 1;
	if (entry->m_nextLeafIndex == TreeNode::c_invalidIndex) {
		m_lastVisibleLeaf = &entry->m_data.m_node;
		m_firstVisibleLeaf = &entry->m_data.m_node;
		*p_last = &entry->m_data.m_node;
		*p_first = &entry->m_data.m_node;
		return;
	}
	if (m_pvsIndices != NULL) {
		CollectLeavesFromPvs(p_frustum, entry, p_first, p_last);
		m_firstVisibleLeaf = *p_first;
		m_lastVisibleLeaf = *p_last;
		return;
	}
	firstEntry = entry;
	lastEntry = entry;
	entry = &m_nodes[entry->m_nextLeafIndex];
	for (;;) {
		if (entry->m_data.m_plane.m_frontStamp != m_visitStamp) {
			if (entry->m_data.m_plane.m_backStamp != m_visitStamp) {
				if (VisiblePlaneDot(entry, p_frustum->m_position) < -entry->m_data.m_plane.m_distance) {
					entry->m_data.m_plane.m_backStamp = m_visitStamp;
					if (entry->m_data.m_plane.m_backChild == TreeNode::c_invalidIndex) {
						continue;
					}
					entry = &m_nodes[entry->m_data.m_plane.m_backChild];
				}
				else {
					entry->m_data.m_plane.m_frontStamp = m_visitStamp;
					if (entry->m_data.m_plane.m_frontChild == TreeNode::c_invalidIndex) {
						continue;
					}
					entry = &m_nodes[entry->m_data.m_plane.m_frontChild];
				}
			}
			else {
				entry->m_data.m_plane.m_frontStamp = m_visitStamp;
				if (entry->m_data.m_plane.m_frontChild == TreeNode::c_invalidIndex ||
					!HasPositiveCorner(entry, p_frustum)) {
					continue;
				}
				entry = &m_nodes[entry->m_data.m_plane.m_frontChild];
			}
		}
		else if (entry->m_data.m_plane.m_backStamp != m_visitStamp) {
			entry->m_data.m_plane.m_backStamp = m_visitStamp;
			if (entry->m_data.m_plane.m_backChild == TreeNode::c_invalidIndex || !HasNegativeCorner(entry, p_frustum)) {
				continue;
			}
			entry = &m_nodes[entry->m_data.m_plane.m_backChild];
		}
		else {
			LegoU16 nextIndex = entry->m_nextLeafIndex;
			if (nextIndex == TreeNode::c_invalidIndex) {
				break;
			}
			entry = &m_nodes[nextIndex];
			continue;
		}

		if (entry->m_type == TreeNode::e_plane) {
			continue;
		}

		TreeNode::Node* node = &entry->m_data.m_node;
		node->m_linked = 1;
		LegoS16 boundsIndex = static_cast<LegoS16>(node->m_boundsIndex);
		if (boundsIndex >= 0) {
			const Bounds* bounds = &m_bounds[boundsIndex];
			LegoS32 classification = p_frustum->ClassifyBox(&bounds->m_minX);
			if (classification == 0) {
				entry = &m_nodes[entry->m_nextLeafIndex];
				continue;
			}
			if (classification == 2) {
				node->m_linked = 0;
			}
		}
		lastEntry->m_data.m_node.m_next = node;
		node->m_previous = &lastEntry->m_data.m_node;
		node->m_next = NULL;
		lastEntry = entry;
		entry = &m_nodes[entry->m_nextLeafIndex];
	}
	m_firstVisibleLeaf = &firstEntry->m_data.m_node;
	*p_first = &firstEntry->m_data.m_node;
	m_lastVisibleLeaf = &lastEntry->m_data.m_node;
	*p_last = &lastEntry->m_data.m_node;
}

// FUNCTION: GOLDP 0x1001b640
void GolBoundingShape::CollectLeavesFromPvs(
	const GolViewFrustum* p_frustum,
	TreeNode* p_entry,
	TreeNode::Node** p_first,
	TreeNode::Node** p_last
)
{
	TreeNode::Node* first = &p_entry->m_data.m_node;
	LegoS16 indexListStart = first->m_pvsStart;
	first->m_next = NULL;
	first->m_previous = NULL;
	if (indexListStart < 0 || first->m_pvsCount == 0) {
		*p_last = first;
		*p_first = first;
		return;
	}
	TreeNode* last = p_entry;
	LegoU16* indices = &m_pvsIndices[indexListStart];
	for (LegoS32 i = 0; i < static_cast<LegoS16>(first->m_pvsCount); i++) {
		TreeNode* child = &m_nodes[indices[i]];
		TreeNode::Node* node = &child->m_data.m_node;
		node->m_linked = 1;
		LegoS16 boundsIndex = static_cast<LegoS16>(node->m_boundsIndex);
		if (boundsIndex >= 0) {
			Bounds* bounds = &m_bounds[boundsIndex];
			LegoS32 classification = p_frustum->ClassifyBox(&bounds->m_minX);
			if (classification == 0) {
				continue;
			}
			if (classification == 2) {
				node->m_linked = 0;
			}
		}
		last->m_data.m_node.m_next = node;
		node->m_previous = &last->m_data.m_node;
		node->m_next = NULL;
		last = child;
	}
	*p_first = first;
	*p_last = &last->m_data.m_node;
}
