#pragma once
// Hand-written. The collision shapes of SlPhysics and the triangle callback the concave ones report to.
// Known: the class tree, slot names and order (the original's vtables), the sizes (each object is 0x10
// bigger, its vtable pointer first and the shape base 16-byte aligned) and the members the code
// reads. Assumed: the names of members no symbol names (m_worldTransform, m_inverseWorldTransform, m_aabb, m_sapHandle,
// m_shapeType, m_inverseDirty and the derived shapes' members) and which material property is which.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlAABBCE.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlAABB_MinMax.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"

class SlCollisionSweepAndPrune;
class SlResourceMesh;
class SlResourceMeshSection;
class SlSAPObject;
namespace SlSimdMath { class SlVector4; }

// a triangle a concave shape hands its callback (0x18 bytes): its three corners, the leaf's material record and data word
struct SlCollMeshQuery;
struct SlResourceMeshLeaf;

struct SlCollTriangleData
{
	const SlSimdMath::SlVector4* m_pVertices;
	unsigned int m_material[4];             // +0x04
	unsigned int m_leafData;                // +0x14
};

// what a concave shape reports its triangles to: those of sections whose mask meets the callback's
// collision mask (-1 for any)
class SlTriangleCallBack
{
public:
	virtual ~SlTriangleCallBack() {}
	virtual void ProcessTriangle(const SlCollTriangleData& triangle) = 0;

	unsigned int m_collisionMask;           // +0x04
};

// The shape base. The world bounds are a centre and an extent (m_aabb); the inverse of the world
// transform is worked out again on demand after the transform changed.
class SlCollShape
{
public:
	enum
	{
		kNoSAPHandle = 0xFFFF
	};
	enum
	{
		kShape_Box = 0,
		kShape_Triangle = 1,
		kShape_Sphere = 2,
		kShape_Cylinder = 3,
		kShape_Mesh = 4,
		kShape_Plane = 5,
		kShape_Group = 6
	};

	SlCollShape();                                                  // 0x00436CE0 (the object arrives in EAX)
	virtual ~SlCollShape() {}
	virtual void UpdateWorldTransform(const SlSimdMath::SlMatrix4& transform);   // 0x00436DF0
	virtual void UpdateAABB(const SlSimdMath::SlMatrix4& transform) = 0;
	virtual void GetLocalInertia(float mass, SlSimdMath::SlVector4& inertia) const = 0;
	virtual void UpdateSAP(SlCollisionSweepAndPrune& sap);       // 0x00436E30
	virtual void AddSAP(SlCollisionSweepAndPrune& sap, SlSAPObject* object);   // 0x00436E60
	virtual void RemoveSAP(SlCollisionSweepAndPrune& sap);       // 0x00436EA0
	virtual void SetAllShapesMaterialProperties(float restitution, float friction);   // 0x0042BA20
	virtual void SetAllShapesCollisionType(unsigned int type);      // 0x008C07A0 (folded)
	virtual void SetAllShapesCollisionFlags(unsigned int flags);    // 0x0042BA40

	const SlSimdMath::SlMatrix4& GetInverseWorldTransform();      // 0x0042B8C0

	SlSimdMath::SlMatrix4 m_worldTransform;       // +0x10
	SlSimdMath::SlMatrix4 m_inverseWorldTransform;    // +0x50 identity until first worked out
	SlAABB_CE m_aabb;                             // +0x90 the world bounds
	unsigned short m_sapHandle;                     // +0xB0 its object in the sweep and prune
	unsigned int m_shapeType;                       // +0xB4 indexes the collision algorithm table
	int m_inverseDirty;                             // +0xB8 the world transform changed
	float m_restitution;                            // +0xBC 0.15
	float m_friction;                               // +0xC0 0.45
	unsigned int m_collisionFlags;                  // +0xC4 the collision types it collides with (all)
	unsigned int m_collisionType;                   // +0xC8 its collision type bit (1)
};

// a shape with corners: GJK-style queries take its support vertex. Its bounds are those of its
// corners carried into the world.
class SlCollShapeConvex : public SlCollShape
{
public:
	virtual void UpdateAABB(const SlSimdMath::SlMatrix4& transform);  // 0x00436ED0
	virtual unsigned int GetNumVerts() const = 0;
	virtual void GetLocalVertex(unsigned int index, SlSimdMath::SlVector4& vertex) const = 0;
	virtual void GetLocalSupporVert(const SlSimdMath::SlVector4& direction, SlSimdMath::SlVector4& vertex) const = 0;
};

// a convex shape with no corners to list (sphere, cylinder)
class SlCollShapeInfinte : public SlCollShapeConvex
{
public:
	virtual unsigned int GetNumVerts() const { return 0; }
	virtual void GetLocalVertex(unsigned int, SlSimdMath::SlVector4&) const {}
};

// a box of half extents; the local bounds keep their negation and the extents again
class SlCollShapeBox : public SlCollShapeConvex
{
public:
	SlCollShapeBox();                                               // 0x0042C790 (the object arrives in ECX)
	virtual void UpdateAABB(const SlSimdMath::SlMatrix4& transform);  // 0x0042C800
	virtual void GetLocalInertia(float mass, SlSimdMath::SlVector4& inertia) const;   // 0x0042C9A0
	virtual unsigned int GetNumVerts() const { return 8; }
	virtual void GetLocalVertex(unsigned int index, SlSimdMath::SlVector4& vertex) const;   // 0x0042C8A0
	virtual void GetLocalSupporVert(const SlSimdMath::SlVector4& direction, SlSimdMath::SlVector4& vertex) const;   // 0x0042CA50

	void SetHalfExtents(const SlSimdMath::SlVector4& halfExtents);   // 0x0042C690
	static SlCollShapeBox* CreateBox(const SlSimdMath::SlVector4& minimum, const SlSimdMath::SlVector4& maximum, SlSimdMath::SlVector4& centre);   // 0x0042C6C0
	static SlCollShapeBox* CreateBox(const SlSimdMath::SlVector4& halfExtents);   // 0x0042C740

	SlSimdMath::SlVector4 m_halfExtents;          // +0xD0
	SlAABB_MinMax m_localBounds;                  // +0xE0 minimum the negated extents, maximum the extents
};

class SlCollShapeSphere : public SlCollShapeInfinte
{
public:
	SlCollShapeSphere();                                            // 0x0042CB00
	virtual void UpdateAABB(const SlSimdMath::SlMatrix4& transform);  // 0x0042CB30
	virtual void GetLocalInertia(float mass, SlSimdMath::SlVector4& inertia) const;   // 0x0042CBE0
	virtual void GetLocalSupporVert(const SlSimdMath::SlVector4& direction, SlSimdMath::SlVector4& vertex) const;   // 0x0042CC20

	float m_radius;                                 // +0xD0
};

// a cylinder of a radius and a half height along one axis (0 x, 1 y, 2 z)
class SlCollShapeCylinder : public SlCollShapeInfinte
{
public:
	SlCollShapeCylinder();                                          // 0x0042CD20
	virtual void UpdateAABB(const SlSimdMath::SlMatrix4& transform);  // 0x0042CD60
	virtual void GetLocalInertia(float mass, SlSimdMath::SlVector4& inertia) const;   // 0x0042CE60
	virtual void GetLocalSupporVert(const SlSimdMath::SlVector4& direction, SlSimdMath::SlVector4& vertex) const;   // 0x0042CF30

	float m_radius;                                 // +0xD0
	float m_halfHeight;                             // +0xD4
	int m_axis;                                     // +0xD8
};

// One triangle of a concave shape, as a convex shape: the concave's collision callback keeps one and points it at each triangle
// it is handed (its corners and material). Known: the class and method names (from the original), the type (1) and the members
// the code reads. Assumed: the member names.
class SlCollShapeTriangle : public SlCollShapeConvex
{
public:
	// inline on the PC (built inside SlCollConcaveTriangleCallBack)
	SlCollShapeTriangle() : m_pVertices(0)
	{
		m_shapeType = kShape_Triangle;
		m_material[0] = 0;
		m_material[3] = 0;
	}

	// the corners and material of a concave shape's triangle (inline)
	void SetTriangle(const SlCollTriangleData& triangle)
	{
		m_pVertices = triangle.m_pVertices;
		m_material[0] = triangle.m_material[0];
		m_material[1] = triangle.m_material[1];
		m_material[2] = triangle.m_material[2];
		m_material[3] = triangle.m_material[3];
	}

	virtual void UpdateAABB(const SlSimdMath::SlMatrix4& transform);  // 0x00440B60
	virtual void GetLocalInertia(float mass, SlSimdMath::SlVector4& inertia) const;   // 0x0042BD40 (folded with the mesh's)
	virtual unsigned int GetNumVerts() const;                       // 0x005E19E0 (folded)
	virtual void GetLocalVertex(unsigned int index, SlSimdMath::SlVector4& vertex) const;   // 0x0043CB90
	virtual void GetLocalSupporVert(const SlSimdMath::SlVector4& direction, SlSimdMath::SlVector4& vertex) const;   // 0x00440A70

	const SlSimdMath::SlVector4* m_pVertices;     // +0xD0 the three corners (none: no bounds)
	unsigned int m_material[4];                     // +0xD4 the triangle's material record
};

// one shape of a group: its transform in the group, the shape and its sweep and prune object
struct SlCollShapeGroupChild
{
	SlSimdMath::SlMatrix4 m_transform;
	SlCollShape* m_pShape;                        // +0x40
	unsigned short m_sapHandle;                     // +0x44
};

// a shape made of other shapes; its bounds are kept as the corners and as a local box (centre and
// extent)
class SlCollShapeGroup : public SlCollShape
{
public:
	SlCollShapeGroup();                                             // 0x0042D230
	virtual ~SlCollShapeGroup();                                    // 0x0042D2E0 (deleting 0x0042D2A0)
	virtual void UpdateWorldTransform(const SlSimdMath::SlMatrix4& transform);   // 0x0042D660
	virtual void UpdateAABB(const SlSimdMath::SlMatrix4& transform);  // 0x0042D820
	virtual void GetLocalInertia(float mass, SlSimdMath::SlVector4& inertia) const;   // 0x0042D8F0
	virtual void UpdateSAP(SlCollisionSweepAndPrune& sap);       // 0x0042D9A0
	virtual void AddSAP(SlCollisionSweepAndPrune& sap, SlSAPObject* object);   // 0x0042DA00
	virtual void RemoveSAP(SlCollisionSweepAndPrune& sap);       // 0x0042DA70
	virtual void SetAllShapesMaterialProperties(float restitution, float friction);   // 0x0042D3A0
	virtual void SetAllShapesCollisionType(unsigned int type);      // 0x0042D410
	virtual void SetAllShapesCollisionFlags(unsigned int flags);    // 0x0042D460

	void AddShape(const SlSimdMath::SlMatrix4& transform, SlCollShape* shape);   // 0x0042D4B0
	// the child list's own helpers (the PC passes the list in ESI / EAX)
	static void ReserveChildren(SlCoreArray<SlCollShapeGroupChild >& children, unsigned int count);   // 0x0042DAE0
	static unsigned int AddChildSlot(SlCoreArray<SlCollShapeGroupChild >& children);   // 0x0042DB40

	SlCoreArray<SlCollShapeGroupChild > m_children;    // +0xD0
	SlAABB_CE m_localAABB;                        // +0xE0
	SlSimdMath::SlVector4 m_boundsMin;            // +0x100
	SlSimdMath::SlVector4 m_boundsMax;            // +0x110
};

// a shape made of triangles, handed to a callback by the sweep and prune object they are in
class SlCollShapeConcave : public SlCollShape
{
public:
	virtual void ProcessTriangles(const SlAABB_CE& bounds, SlTriangleCallBack& callback, unsigned short sapHandle) = 0;
	virtual int GetIsOptimsed() const { return 0; }
};

// a cached triangle of an optimised concave shape
struct SlCollShapeCachedTriangle
{
	unsigned int m_data[5];
};

// a concave shape keeping a cache of triangles (16 to start)
class SlCollShapeOptimisedConcave : public SlCollShapeConcave
{
public:
	SlCollShapeOptimisedConcave();                                  // 0x00433050
	virtual ~SlCollShapeOptimisedConcave();                         // 0x004331D0 (deleting 0x00433120)
	virtual int GetIsOptimsed() const { return 1; }

	SlCoreArray<SlCollShapeCachedTriangle > m_cachedTriangles;    // +0xD0
};

// a section's world box in a mesh shape: the bounds, its sweep and prune object and its mask
struct SlCollShapeMeshSectionBox
{
	SlAABB_CE m_bounds;
	unsigned short m_sapHandle;                     // +0x20
	unsigned int m_collisionMask;                   // +0x24
};

// the mesh shape's handle table, sorted by sweep and prune handle
struct SlCollShapeMeshHandle
{
	unsigned short m_sapHandle;
	unsigned int m_section;                         // +0x4
};

// a collision mesh resource's sections, each a sweep and prune object of its own
class SlCollShapeMesh : public SlCollShapeOptimisedConcave
{
public:
	SlCollShapeMesh();                                              // 0x0042BA50
	virtual ~SlCollShapeMesh();                                     // 0x0042BAE0 (deleting 0x0042BAA0)
	virtual void UpdateAABB(const SlSimdMath::SlMatrix4& transform);  // 0x0042C0A0
	virtual void GetLocalInertia(float mass, SlSimdMath::SlVector4& inertia) const;   // 0x0042BD40
	virtual void UpdateSAP(SlCollisionSweepAndPrune& sap);       // 0x0042C1F0
	virtual void AddSAP(SlCollisionSweepAndPrune& sap, SlSAPObject* object);   // 0x0042C250
	virtual void RemoveSAP(SlCollisionSweepAndPrune& sap);       // 0x0042C480
	virtual void ProcessTriangles(const SlAABB_CE& bounds, SlTriangleCallBack& callback, unsigned short sapHandle);   // 0x0042BD60

	void SetResource(SlResourceMesh* resource);                  // 0x0042BBC0
	void ProcessTriMesh(const SlAABB_CE& query, SlTriangleCallBack& callback, const SlResourceMeshSection& section);   // 0x0042BDF0
	unsigned int FindHandle(const unsigned short& sapHandle) const; // 0x0042C590
	void ProcessStrippedFloats(const SlCollMeshQuery& query, const SlResourceMeshLeaf& leaf);     // 0x00433250
	void ProcessStrippedVectors(const SlCollMeshQuery& query, const SlResourceMeshLeaf& leaf);    // 0x004334B0

	SlCoreArray<SlCollShapeMeshSectionBox > m_sectionBoxes;    // +0xE0
	SlCoreArray<SlCollShapeMeshHandle > m_handles;      // +0xEC
	SlResourceMesh* m_pResource;                  // +0xF8
};

// an endless plane (the rolling road's)
class SlCollShapePlane : public SlCollShapeConcave
{
public:
	// inline on the PC (the rolling road's ground; vtable 0x00AB3BE0)
	explicit SlCollShapePlane(const SlSimdMath::SlVector4& plane)
	{
		m_shapeType = kShape_Plane;
		m_plane = plane;
	}

	// where the line from start to end crosses the plane: the fraction along it (always) and the
	// point (when it crosses between the two); 0 when it does not
	int TestLineIntersection(const SlSimdMath::SlVector4& start, const SlSimdMath::SlVector4& end, SlSimdMath::SlVector4& point, float& fraction) const;   // 0x004D9930 (the plane in EAX, the start in EDX)
	virtual void UpdateAABB(const SlSimdMath::SlMatrix4& transform);  // 0x004D98F0
	virtual void GetLocalInertia(float mass, SlSimdMath::SlVector4& inertia) const;   // 0x0042BD40 (folded with the mesh's)
	// a plane normal's two perpendicular directions
	static void GetPlaneTangents(const SlSimdMath::SlVector4& normal, SlSimdMath::SlVector4& p, SlSimdMath::SlVector4& q);   // 0x004D9500 (the normal in ESI, p in EDI)
	virtual void ProcessTriangles(const SlAABB_CE& bounds, SlTriangleCallBack& callback, unsigned short sapHandle);   // 0x004D9670

	SlSimdMath::SlVector4 m_plane;                // +0xD0
};
