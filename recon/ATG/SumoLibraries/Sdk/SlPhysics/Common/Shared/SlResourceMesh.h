#pragma once
// A collision mesh in its resource: sections of box trees whose leaves hold triangles, in one of four forms (the section's kind).

// what a triangle's material says; the first value is its collision mask
struct SlCollisionMaterial
{
	unsigned int m_collisionMaterial; // +0x00 a collision mask bit
	unsigned int m_surfaceType; // +0x04
	unsigned int m_unknown8; // +0x08
	const char* m_pName; // +0x0C the material's name (":slideywall.collisionmaterial")

	// as the four words collision results keep it in (nothing reads the last)
	void CopyTo(unsigned int* words) const
	{
		words[0] = m_collisionMaterial;
		words[1] = m_surfaceType;
		words[2] = m_unknown8;
		words[3] = static_cast<unsigned int>(reinterpret_cast<size_t>(m_pName));
	}
};

// a tree node of every kind but kCompactTriangles
struct SlResourceMeshNode
{
	float m_centre[4]; // +0x00
	float m_half[4]; // +0x10
	int m_left; // +0x20 -1 for none
	int m_right; // +0x24
	int m_leaf; // +0x28
	unsigned int m_mask; // +0x2C
};

// a tree node of kCompactTriangles
struct SlResourceMeshCompactNode
{
	float m_bounds[6]; // +0x00 centre, then half size
	short m_left; // +0x18 -1 for none
	short m_right; // +0x1A
	int m_leaf; // +0x1C
	unsigned int m_mask; // +0x20
};

// kStrippedFloats: a vertex, or in the first float's place a count
struct SlResourceMeshCell
{
	union
	{
		unsigned int m_count; // +0x00
		float m_x; // +0x00
	};
	float m_y; // +0x04
	float m_z; // +0x08
	float m_w; // +0x0C
};

// kStrippedVectors: a vertex's coordinate, or a count
union SlResourceMeshWord
{
	unsigned int m_count;
	float m_value;
};

// the triangles of a leaf of the stripped kinds: strips, then a list (each starts with its count; a first
// count before them gives the strips). The materials are indices in the resource's table, one per triangle.
struct SlResourceMeshStrips
{
	union
	{
		const SlResourceMeshCell* m_pCells; // +0x00 kStrippedFloats
		const SlResourceMeshWord* m_pWords; // +0x00 kStrippedVectors
	};
	const unsigned int* m_pMaterials; // +0x04
};

// a leaf's single triangle (kTriangles, kCompactTriangles)
struct SlResourceMeshDataSingleTriangleFloat
{
	float m_vertices[3][3]; // +0x00
	unsigned int m_material; // +0x24
};

struct SlCollisionResourceLeafNode
{
	unsigned int m_triangleCount; // +0x00
	union
	{
		const SlResourceMeshStrips* m_pStrips; // +0x04
		const SlResourceMeshDataSingleTriangleFloat* m_pTriangle; // +0x04
	};
	unsigned int m_leafData; // +0x08 what the callback is given: for strips the address of an
	//       array of 0x24 byte records by triangle, 0 for none
};

class SlResourceMeshSection
{
public:
	enum Kind
	{
		kStrippedFloats = 0,
		kStrippedVectors = 1,
		kTriangles = 2,
		kCompactTriangles = 3
	};

	int m_kind; // +0x00
	int _unknown4; // +0x04
	unsigned int m_nodeCount; // +0x08
	union
	{
		const SlResourceMeshNode* m_pNodes; // +0x0C the first is the root
		const SlResourceMeshCompactNode* m_pCompactNodes; // +0x0C
	};
	int _unknown10; // +0x10
	const SlCollisionResourceLeafNode* m_pLeaves; // +0x14
};

class SlResourceMesh
{
public:
	unsigned int m_materialCount; // +0x00
	const SlCollisionMaterial* const* m_ppMaterials; // +0x04
	unsigned int m_sectionCount; // +0x08
	const SlResourceMeshSection* const* m_ppSections; // +0x0C
};
