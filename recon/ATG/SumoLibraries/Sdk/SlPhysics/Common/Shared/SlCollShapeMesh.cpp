// A collision mesh made of a resource's sections. The shape keeps a world box per section (no sweep and prune object at first, and the
// section's collision mask) and a table from sweep and prune handle to section sorted by handle.
// It has no inertia of its own (zero; the plane shares that body).
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "SlCollisionWorldClasses.h"
#include "SlPhysicsArray.h"
#include "SlResourceMesh.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <math.h>
#include <string.h>
#include <malloc.h>

SlCollShapeMesh::SlCollShapeMesh()
{
	m_shapeType = kShape_Mesh;
}

// the tables go back to the physics allocator, then the optimised concave base's cache
SlCollShapeMesh::~SlCollShapeMesh()
{
	m_pResource = 0;
}

// the resource taken: a box per section (no sweep and prune object yet; the section's mask, or the
// masks of all sections when it says 0xBADF00D) and room in the handle table for every section
void SlCollShapeMesh::SetResource(SlResourceMesh* resource)
{
	m_pResource = resource;
	unsigned int allMasks = 0;
	for (unsigned int i = 0; i < resource->m_materialCount; ++i)
	{
		allMasks |= resource->m_ppMaterials[i]->m_values[0];
	}
	m_sectionBoxes.Reserve(m_pResource->m_sectionCount);
	m_handles.Reserve(m_pResource->m_sectionCount);
	for (unsigned int i = 0; i < m_pResource->m_sectionCount; ++i)
	{
		m_sectionBoxes.Add();
		SlCollShapeMeshSectionBox& box = m_sectionBoxes[i];
		box.m_bounds.Set(SlSimdMath::SlVec(g_SlVector4_Zero), SlSimdMath::SlVec(g_SlVector4_Zero));
		box.m_sapHandle = kNoSAPHandle;
		const SlResourceMeshSection* const section = m_pResource->m_ppSections[i];
		unsigned int mask = 0xFFFFFFFF;
		if (section->m_pNodes != 0)
		{
			mask = section->m_kind == SlResourceMeshSection::kCompactTriangles ? section->m_pCompactNodes->m_mask : section->m_pNodes->m_mask;
			if (mask == 0xBADF00D)
			{
				mask = allMasks;
			}
		}
		box.m_collisionMask = mask;
	}
}

void SlCollShapeMesh::GetLocalInertia(float, SlSimdMath::SlVector4& inertia) const
{
	inertia = g_SlVector4_Zero;
}

// the triangles of the section a sweep and prune handle stands for, when its mask meets the
// callback's (-1 for any)
void SlCollShapeMesh::ProcessTriangles(const SlAABB_CE& bounds, SlTriangleCallBack& callback, unsigned short sapHandle)
{
	const unsigned int index = FindHandle(sapHandle);
	const SlCollShapeMeshHandle* const handle = index < m_handles.m_count && m_handles[index].m_sapHandle == sapHandle ? &m_handles[index] : &m_handles.m_pData[m_handles.m_count];
	if (handle == &m_handles.m_pData[m_handles.m_count])
	{
		return;
	}
	const unsigned int section = handle->m_section;
	const unsigned int queryMask = callback.m_collisionMask;
	if (queryMask == 0xFFFFFFFF || (m_sectionBoxes[section].m_collisionMask & queryMask) != 0)
	{
		ProcessTriMesh(bounds, callback, *m_pResource->m_ppSections[section]);
	}
}

// each section's box in world space: the centre transformed, the half size through the absolute
// rotation
void SlCollShapeMesh::UpdateAABB(const SlSimdMath::SlMatrix4& transform)
{
	using namespace SlSimdMath;
	const SlVec absRow0 = Abs(SlVec(transform.row[0]));
	const SlVec absRow1 = Abs(SlVec(transform.row[1]));
	const SlVec absRow2 = Abs(SlVec(transform.row[2]));
	for (unsigned int i = 0; i < m_pResource->m_sectionCount; ++i)
	{
		const SlResourceMeshSection* const section = m_pResource->m_ppSections[i];
		SlVec centre(g_SlVector4_WAxis);
		SlVec half(g_SlVector4_Zero2);
		if (section->m_pNodes != 0)
		{
			if (section->m_kind == SlResourceMeshSection::kCompactTriangles)
			{
				const float* const bounds = section->m_pCompactNodes->m_bounds;
				centre = SlVec(bounds[0], bounds[1], bounds[2], 1.0f);
				half = SlVec(bounds[3], bounds[4], bounds[5], 0.0f);
			}
			else
			{
				centre = SlVec(section->m_pNodes->m_centre);
				half = SlVec(section->m_pNodes->m_half);
			}
		}
		SlAABB_CE& box = m_sectionBoxes[i].m_bounds;
		box.Set(SplatX(centre) * transform.row[0] + SplatY(centre) * transform.row[1] + (SplatZ(centre) * transform.row[2] + transform.row[3]), SplatY(half) * absRow1 + SplatX(half) * absRow0 + SplatZ(half) * absRow2);
	}
}

// the sections already in the sweep and prune move with their boxes
void SlCollShapeMesh::UpdateSAP(SlCollisionSweepAndPrune& sap)
{
	for (unsigned int i = 0; i < m_pResource->m_sectionCount; ++i)
	{
		const SlCollShapeMeshSectionBox& box = m_sectionBoxes[i];
		if (box.m_sapHandle != kNoSAPHandle)
		{
			sap.UpdateObject(&box.m_bounds, box.m_sapHandle);
		}
	}
}

// every section joins the sweep and prune (once) and the handle table is rebuilt in handle order
void SlCollShapeMesh::AddSAP(SlCollisionSweepAndPrune& sap, SlSAPObject* object)
{
	m_handles.m_count = 0;
	for (unsigned int i = 0; i < m_pResource->m_sectionCount; ++i)
	{
		if (m_sectionBoxes[i].m_sapHandle == kNoSAPHandle)
		{
			m_sectionBoxes[i].m_sapHandle = sap.AddObject(&m_sectionBoxes[i].m_bounds, object);
		}
		// read through the box each time (the original re-reads it after the table grows)
		const unsigned short& handle = m_sectionBoxes[i].m_sapHandle;
		const unsigned int at = FindHandle(handle);
		if (at < m_handles.m_count&& m_handles[at].m_sapHandle == handle)
		{
			m_handles[at].m_section = i;
			continue;
		}
		if (m_handles.m_capacity == 0)
		{
			m_handles.Reserve(0x10);
		}
		else if (m_handles.m_capacity <= m_handles.m_count)
		{
			m_handles.Reserve(m_handles.m_capacity * 2);
		}
		for (unsigned int k = m_handles.m_count; k > at; --k)
		{
			m_handles[k].m_sapHandle = m_handles[k - 1].m_sapHandle;
			m_handles[k].m_section = m_handles[k - 1].m_section;
		}
		m_handles[at].m_sapHandle = handle;
		++m_handles.m_count;
		m_handles[at].m_section = i;
	}
}

// the handle table emptied and every section's object taken out of the sweep and prune
void SlCollShapeMesh::RemoveSAP(SlCollisionSweepAndPrune& sap)
{
	m_handles.m_count = 0;
	for (unsigned int i = 0; i < m_sectionBoxes.m_count; ++i)
	{
		if (m_sectionBoxes[i].m_sapHandle != kNoSAPHandle)
		{
			sap.RemoveObject(m_sectionBoxes[i].m_sapHandle);
			m_sectionBoxes[i].m_sapHandle = kNoSAPHandle;
		}
	}
}

// a physics array's block freed and the array emptied (an out-of-line copy of the inline Free)
void SlPhysicsArray_Free(void* array)
{
	static_cast<SlCoreArray<unsigned int>*>(array)->Free();
}

// where the handle is (or would go) in the sorted handle table
unsigned int SlCollShapeMesh::FindHandle(const unsigned short& sapHandle) const
{
	unsigned int low = 0;
	unsigned int high = m_handles.m_count;
	unsigned int middle = high >> 1;
	while (low < high)
	{
		const unsigned short key = m_handles[middle].m_sapHandle;
		if (key < sapHandle)
		{
			low = middle + 1;
		}
		else if (key > sapHandle)
		{
			high = middle;
		}
		else
		{
			break;
		}
		middle = (low + high) >> 1;
	}
	return middle;
}

// Walking a section's box tree. A mask of 0xBADF00D matches all.
// The query box is taken into the mesh's space (the inverse world matrix, made on demand) and the
// tree walked with a stack; each leaf reached goes through the leaf kind's triangle reader or,
// for single triangles, straight to the callback.

namespace
{
	const unsigned int kBadFood = 0xBADF00D;

	struct StripCandidate
	{
		unsigned int m_first : 31;      // where its vertices start
		unsigned int m_flip : 1;        // its first two vertices swap
		unsigned int m_triangle;        // its number in the leaf
	};
}

// the query box against a compact node's six floats
int SlAabbCE_Overlaps(const float* box, const float* node)
{
	return fabsf(node[0] - box[0]) < fabsf(box[4] + node[3]) && fabsf(node[1] - box[1]) < fabsf(box[5] + node[4]) && fabsf(node[2] - box[2]) < fabsf(box[6] + node[5]);
}

// a node the query reaches (its mask matches and its box overlaps): its children and leaf (-1
// for none) come back; false otherwise (all three -1). The PC passes the mask in EDI and the box
// in EAX; here they are the arguments mask and box.
int SlResourceMeshSection_TestNode(int index, const SlResourceMeshSection* section, int* left, int* right, int* leaf, unsigned int mask, const float* box)
{
	if (section->m_pNodes != 0)
	{
		if (section->m_kind == SlResourceMeshSection::kCompactTriangles)
		{
			const SlResourceMeshCompactNode& node = section->m_pCompactNodes[index];
			if ((mask == 0xFFFFFFFF || (mask & node.m_mask) != 0 || node.m_mask == kBadFood) && SlAabbCE_Overlaps(box, node.m_bounds))
			{
				*left = node.m_left;
				*leaf = node.m_leaf;
				*right = node.m_right;
				return 1;
			}
		}
		else
		{
			const SlResourceMeshNode& node = section->m_pNodes[index];
			if ((mask == 0xFFFFFFFF || (mask & node.m_mask) != 0 || node.m_mask == kBadFood)
				&& (SlSimdMath::MoveMask(SlSimdMath::CmpLe(SlSimdMath::Abs(SlSimdMath::SlVec(node.m_centre) - SlSimdMath::SlVec(box)),
					SlSimdMath::SlVec(node.m_half) + SlSimdMath::SlVec(box + 4))) & 7) == 7)
			{
				*left = node.m_left;
				*right = node.m_right;
				*leaf = node.m_leaf;
				return 1;
			}
		}
	}
	*leaf = -1;
	*left = -1;
	*right = -1;
	return 0;
}

// the inverse of the shape's world transform, worked out again when the transform changed
// (SlSimdMath::InverseAffine: the adjugate over the rcpps determinant, the translation brought back)
const SlSimdMath::SlMatrix4& SlCollShape::GetInverseWorldTransform()
{
	if (m_inverseDirty != 0)
	{
		SlSimdMath::InverseAffine(m_inverseWorldTransform, SlSimdMath::SlMat(m_worldTransform));
		m_inverseDirty = 0;
	}
	return m_inverseWorldTransform;
}

// the query box as two corners, with whom to tell about the triangles in it
struct SlCollMeshQuery
{
	SlSimdMath::SlVec m_min;          // +0x00
	SlSimdMath::SlVec m_max;          // +0x10
	SlTriangleCallBack* m_pCallback;  // +0x20
};

void SlCollShapeMesh::ProcessTriMesh(const SlAABB_CE& query, SlTriangleCallBack& callback, const SlResourceMeshSection& section)
{
	using namespace SlSimdMath;
	// the centre, then the extent
	__declspec(align(16)) float box[8];
	SlVec(query.m_centre).Store(box);
	SlVec(query.m_extent).Store(box + 4);
	const SlSimdMath::SlMatrix4& inverse = GetInverseWorldTransform();
	const SlVec centre(box);
	(SplatX(centre) * inverse.row[0] + SplatY(centre) * inverse.row[1] + (SplatZ(centre) * inverse.row[2] + inverse.row[3])).Store(box);
	const SlVec absRow0 = Abs(SlVec(inverse.row[0]));
	const SlVec absRow1 = Abs(SlVec(inverse.row[1]));
	const SlVec absRow2 = Abs(SlVec(inverse.row[2]));
	const SlVec extent(box + 4);
	(SplatY(extent) * absRow1 + SplatX(extent) * absRow0 + SplatZ(extent) * absRow2).Store(box + 4);
	const unsigned int mask = callback.m_collisionMask;
	int* const stack = static_cast<int*>(_alloca((section.m_nodeCount + 1) * sizeof(int)));
	stack[0] = 0;
	int depth = 1;
	do
	{
		const int node = stack[--depth];
		int left;
		int right;
		int leaf;
		if (!SlResourceMeshSection_TestNode(node, &section, &left, &right, &leaf, mask, box))
		{
			continue;
		}
		if (leaf != -1)
		{
			const SlResourceMeshLeaf& entry = section.m_pLeaves[leaf];
			const SlVec middle(box);
			const SlVec half(box + 4);
			SlCollMeshQuery reach;
			reach.m_min = middle - half;
			reach.m_max = middle + half;
			reach.m_pCallback = &callback;
			if (section.m_kind == SlResourceMeshSection::kStrippedVectors)
			{
				ProcessStrippedVectors(reach, entry);
			}
			else if (section.m_kind == SlResourceMeshSection::kStrippedFloats)
			{
				ProcessStrippedFloats(reach, entry);
			}
			else if (section.m_kind == SlResourceMeshSection::kTriangles || section.m_kind == SlResourceMeshSection::kCompactTriangles)
			{
				const SlResourceMeshTriangle& data = *entry.m_pTriangle;
				SlSimdMath::SlVector4 vertices[3];
				for (int v = 0; v < 3; ++v)
				{
					SlVec(data.m_vertices[v][0], data.m_vertices[v][1], data.m_vertices[v][2], 0.0f).Store(vertices[v]);
				}
				SlCollTriangleData triangle;
				triangle.m_pVertices = vertices;
				triangle.m_leafData = entry.m_leafData;
				const SlResourceMeshMaterial& material = *m_pResource->m_ppMaterials[data.m_material];
				for (int k = 0; k < 4; ++k)
				{
					triangle.m_material[k] = material.m_values[k];
				}
				callback.ProcessTriangle(triangle);
			}
		}
		if (left != -1)
		{
			stack[depth++] = left;
		}
		if (right != -1)
		{
			stack[depth++] = right;
		}
	} while (depth != 0);
}

// vertices of 16 bytes
void SlCollShapeMesh::ProcessStrippedFloats(const SlCollMeshQuery& query, const SlResourceMeshLeaf& leaf)
{
	using namespace SlSimdMath;
	const SlResourceMeshCell* const cells = leaf.m_pStrips->m_pCells;
	StripCandidate* const candidates = static_cast<StripCandidate*>(_alloca(leaf.m_triangleCount * sizeof(StripCandidate)));
	unsigned int found = 0;
	unsigned int triangle = 0;
	const unsigned int stripCount = cells[0].m_count;
	unsigned int at = 1;
	for (unsigned int strip = 0; strip < stripCount; ++strip)
	{
		const unsigned int count = cells[at].m_count;
		unsigned int first = at + 1;
		for (unsigned int i = 0; i < count; ++i)
		{
			const SlVec a = SlVec(&cells[first].m_x);
			const SlVec b = SlVec(&cells[first + 1].m_x);
			const SlVec c = SlVec(&cells[first + 2].m_x);
			const SlVec low = Min(Min(a, b), c);
			const SlVec high = Max(Max(a, b), c);
			if ((MoveMask(CmpLt(query.m_max, low)) & 7) == 0 && (MoveMask(CmpLt(high, query.m_min)) & 7) == 0)
			{
				StripCandidate& candidate = candidates[found++];
				candidate.m_first = first;
				candidate.m_flip = i & 1;
				candidate.m_triangle = triangle;
			}
			++first;
			++triangle;
		}
		at = first + 2;
	}
	const unsigned int listCount = cells[at].m_count;
	unsigned int first = at + 1;
	for (unsigned int i = 0; i < listCount; ++i)
	{
		const SlVec a = SlVec(&cells[first].m_x);
		const SlVec b = SlVec(&cells[first + 1].m_x);
		const SlVec c = SlVec(&cells[first + 2].m_x);
		const SlVec low = Min(Min(a, b), c);
		const SlVec high = Max(Max(a, b), c);
		if ((MoveMask(CmpLt(query.m_max, low)) & 7) == 0 && (MoveMask(CmpLt(high, query.m_min)) & 7) == 0)
		{
			StripCandidate& candidate = candidates[found++];
			candidate.m_first = first;
			candidate.m_flip = 0;
			candidate.m_triangle = triangle;
		}
		first += 3;
		++triangle;
	}
	// the triangle is set up once before the loop: m_pVertices and a zero
	// m_material[3] are stored ahead of it, though the callback gets its address
	SlVector4 vertices[3];
	SlCollTriangleData triangleData;
	triangleData.m_pVertices = &vertices[0];
	triangleData.m_material[3] = 0;
	while (found != 0)
	{
		const StripCandidate& candidate = candidates[--found];
		const unsigned int flip = candidate.m_flip;
		SlVec(&cells[candidate.m_first].m_x).Store(vertices[flip]);
		SlVec(&cells[candidate.m_first + 1].m_x).Store(vertices[1 - flip]);
		SlVec(&cells[candidate.m_first + 2].m_x).Store(vertices[2]);
		const SlResourceMeshMaterial& material = *m_pResource->m_ppMaterials[leaf.m_pStrips->m_pMaterials[candidate.m_triangle]];
		for (int k = 0; k < 4; ++k)
		{
			triangleData.m_material[k] = material.m_values[k];
		}
		triangleData.m_leafData = leaf.m_leafData != 0 ? leaf.m_leafData + candidate.m_triangle * 0x24 : 0;
		query.m_pCallback->ProcessTriangle(triangleData);
	}
}

// vertices of three floats; a strip's triangle starts one vertex after the one before
void SlCollShapeMesh::ProcessStrippedVectors(const SlCollMeshQuery& query, const SlResourceMeshLeaf& leaf)
{
	using namespace SlSimdMath;
	const SlResourceMeshWord* const words = leaf.m_pStrips->m_pWords;
	StripCandidate* const candidates = static_cast<StripCandidate*>(_alloca(leaf.m_triangleCount * sizeof(StripCandidate)));
	unsigned int found = 0;
	unsigned int triangle = 0;
	const unsigned int stripCount = words[0].m_count;
	unsigned int at = 1;
	for (unsigned int strip = 0; strip < stripCount; ++strip)
	{
		const unsigned int count = words[at].m_count;
		unsigned int first = at + 1;
		for (unsigned int i = 0; i < count; ++i)
		{
			const SlVec a = SlVec(words[first].m_value, words[first + 1].m_value, words[first + 2].m_value, 0.0f);
			const SlVec b = SlVec(words[first + 3].m_value, words[first + 4].m_value, words[first + 5].m_value, 0.0f);
			const SlVec c = SlVec(words[first + 6].m_value, words[first + 7].m_value, words[first + 8].m_value, 0.0f);
			const SlVec low = Min(Min(a, b), c);
			const SlVec high = Max(Max(a, b), c);
			if ((MoveMask(CmpLt(query.m_max, low)) & 7) == 0 && (MoveMask(CmpLt(high, query.m_min)) & 7) == 0)
			{
				StripCandidate& candidate = candidates[found++];
				candidate.m_first = first;
				candidate.m_flip = i & 1;
				candidate.m_triangle = triangle;
			}
			first += 3;
			++triangle;
		}
		at = first + 6;
	}
	const unsigned int listCount = words[at].m_count;
	unsigned int first = at + 1;
	for (unsigned int i = 0; i < listCount; ++i)
	{
		const SlVec a = SlVec(words[first].m_value, words[first + 1].m_value, words[first + 2].m_value, 0.0f);
		const SlVec b = SlVec(words[first + 3].m_value, words[first + 4].m_value, words[first + 5].m_value, 0.0f);
		const SlVec c = SlVec(words[first + 6].m_value, words[first + 7].m_value, words[first + 8].m_value, 0.0f);
		const SlVec low = Min(Min(a, b), c);
		const SlVec high = Max(Max(a, b), c);
		if ((MoveMask(CmpLt(query.m_max, low)) & 7) == 0 && (MoveMask(CmpLt(high, query.m_min)) & 7) == 0)
		{
			StripCandidate& candidate = candidates[found++];
			candidate.m_first = first;
			candidate.m_flip = 0;
			candidate.m_triangle = triangle;
		}
		first += 9;
		++triangle;
	}
	// set up once before the loop, as in ProcessStrippedFloats (00433745..0043374F)
	SlVector4 vertices[3];
	SlCollTriangleData triangleData;
	triangleData.m_pVertices = &vertices[0];
	triangleData.m_material[3] = 0;
	while (found != 0)
	{
		const StripCandidate& candidate = candidates[--found];
		const unsigned int flip = candidate.m_flip;
		SlVec(words[candidate.m_first].m_value, words[candidate.m_first + 1].m_value, words[candidate.m_first + 2].m_value, 0.0f).Store(vertices[flip]);
		SlVec(words[candidate.m_first + 3].m_value, words[candidate.m_first + 4].m_value, words[candidate.m_first + 5].m_value, 0.0f).Store(vertices[1 - flip]);
		SlVec(words[candidate.m_first + 6].m_value, words[candidate.m_first + 7].m_value, words[candidate.m_first + 8].m_value, 0.0f).Store(vertices[2]);
		const SlResourceMeshMaterial& material = *m_pResource->m_ppMaterials[leaf.m_pStrips->m_pMaterials[candidate.m_triangle]];
		for (int k = 0; k < 4; ++k)
		{
			triangleData.m_material[k] = material.m_values[k];
		}
		triangleData.m_leafData = leaf.m_leafData != 0 ? leaf.m_leafData + candidate.m_triangle * 0x24 : 0;
		query.m_pCallback->ProcessTriangle(triangleData);
	}
}
