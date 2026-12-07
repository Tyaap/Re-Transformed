#pragma once
// Hand-written (docs/Overrides.csv: hand). SlPhysics' pair manager (a hash table of object id pairs), a collision result (the
// points between two objects) and the phantom: a collision object that only reports what overlaps it, through its listener.
// Known: the pair manager's vtable (its destructor, Empty, GrowTo; the original's names) and size (0x24), the phantom's
// vtables, size (0x160) and the members its constructor and destructor set, the result's place in the phantom. Assumed: the member names, apart from the classes' and methods' (the original's symbols).
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlAABBCE.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlAABB_MinMax.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionObjectClasses.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlCoreLockable.h"
#include "SlRender/Common/SlInterlocked.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"

class SlCollisionResult;

namespace SlSimdMath { class SlVector4; }

// what a narrow phase hands a result interface about two overlapping objects: the objects, their
// shapes and their ids in the sweep and prune
class SlCollisionResultInfo
{
public:
	SlCollisionObject* m_pObjectA;
	SlCollisionObject* m_pObjectB;        // +0x4
	SlCollShape* m_pShapeA;               // +0x8
	SlCollShape* m_pShapeB;               // +0xC
	unsigned short m_idA;                   // +0x10
	unsigned short m_idB;                   // +0x12
};

// A contact worked out by SlCollisionResultInterface::GenerateContactInfo: the triangle
// touched (in world space, when there is one), the normal, the points on the two objects, the
// depth along the normal and the material. Known: the offsets that function writes. Assumed: the
// names.
class SlCollisionPointContact
{
public:
	SlSimdMath::SlVector4 m_triangle[3];  // +0x00
	SlSimdMath::SlVector4 m_normal;       // +0x30
	SlSimdMath::SlVector4 m_pointA;       // +0x40
	SlSimdMath::SlVector4 m_pointB;       // +0x50
	float m_depth;                          // +0x60
	unsigned int m_material[4];             // +0x64
	int m_onTriangle;                       // +0x74
};

// What a narrow phase reports overlaps and penetrations to; while colliding with a triangle, the triangle is at hand. Known: the
// vtable, the member (its constructor clears it, the contact generation reads the triangle through it). Assumed: the member's name.
class SlCollisionResultInterface
{
public:
	SlCollisionResultInterface() : m_pTriangle(0) {}
	virtual ~SlCollisionResultInterface() {}
	virtual void AddOverlap(const SlCollisionResultInfo&) {}
	virtual void AddPenetration(const SlCollisionResultInfo&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&) {}

	void GenerateContactInfo(SlCollisionPointContact& contact, SlCollisionResult& result, const SlSimdMath::SlVector4& normal, const SlSimdMath::SlVector4& pointA, const SlSimdMath::SlVector4& pointB);   // 0x00439B20

	const SlCollTriangleData* m_pTriangle;            // +0x04
};

class SlCollisionAlgorithmTable;

// what a collision algorithm is handed: the two objects, their shapes and ids, the table it came
// from (for the algorithms that hand on to another) and where its results go
struct SlCollisionAlgorithmData
{
	SlCollisionResultInfo m_info;
	SlCollisionAlgorithmTable* m_pTable;  // +0x14
	SlCollisionResultInterface* m_pResultInterface;   // +0x18
	unsigned int m_update;                  // +0x1C
};

// the collision test of one pairing of shape kinds (the world's table: 8 x 8 by the two kinds)
class SlCollisionAlgorithm
{
public:
	virtual ~SlCollisionAlgorithm();                                // 0x004C18C0 (deleting 0x004C18D0, folded)
	virtual void ProcessCollision(const SlCollisionAlgorithmData& data) const = 0;
};

// the number of shape kinds: the algorithm table has an entry for each pairing
enum
{
	kSlCollisionAlgorithm_Kinds = 8
};

// two boxes: handed to the convex pair's algorithm (the box test, TestOverlap, is not used on the PC).
class SlCollisionAlgorithmBoxBox : public SlCollisionAlgorithm
{
public:
	SlCollisionAlgorithmBoxBox();                                   // 0x0043D900
	virtual void ProcessCollision(const SlCollisionAlgorithmData& data) const;   // 0x0043D910
};

// a convex shape against a concave one: the concave hands its triangles near the convex's bounds to a
// SlCollConcaveTriangleCallBack.
class SlCollisionAlgorithmConvexConcave : public SlCollisionAlgorithm
{
public:
	virtual void ProcessCollision(const SlCollisionAlgorithmData& data) const;   // 0x0043CD30
};

// a group against any shape: each child the other shape's flags accept goes to the table's algorithm for the child and the other shape.
class SlCollisionAlgorithmGroup : public SlCollisionAlgorithm
{
public:
	virtual void ProcessCollision(const SlCollisionAlgorithmData& data) const;   // 0x0043CEA0
};

class SlMinkowskiShapeDef;
class SlCollShapeBox;
class SlCollShapeTriangle;

// two convex shapes (GJK, then EPA for the depth).
class SlCollisionAlgorithmConvexConvex : public SlCollisionAlgorithm
{
public:
	virtual void ProcessCollision(const SlCollisionAlgorithmData& data) const;   // 0x0043C9D0
	void SolveCollision(const SlMinkowskiShapeDef& shapes, const SlCollisionAlgorithmData& data) const;   // 0x0043CA40 (shapes in ECX, data in EDI)
};

// a triangle against a box (either way round).
class SlCollisionAlgorithmTriangleBox : public SlCollisionAlgorithm
{
public:
	virtual void ProcessCollision(const SlCollisionAlgorithmData& data) const;   // 0x0043D770
	int TriBoxOverlap(const SlCollShapeBox* box, const SlCollShapeTriangle* triangle, const SlSimdMath::SlMatrix4& toBox) const;   // 0x0043D040 (triangle in ECX, box in EDX)
};

// two spheres.
class SlCollisionAlgorithmSphereSphere : public SlCollisionAlgorithm
{
public:
	virtual void ProcessCollision(const SlCollisionAlgorithmData& data) const;   // 0x0043D930
};

// a sphere against a triangle (either way round).
class SlCollisionAlgorithmSphereTriangle : public SlCollisionAlgorithm
{
public:
	virtual void ProcessCollision(const SlCollisionAlgorithmData& data) const;   // 0x0043DE60

	// the point of the triangle (three vertices) nearest a point
	static void ClosestPointOnTriangleToPoint(const SlSimdMath::SlVector4& point, const SlSimdMath::SlVector4* vertices, SlSimdMath::SlVector4& closest);   // 0x0043DAF0 (vertices in EAX, closest in ECX)
};

// The world's algorithm table: the algorithm for each pairing of shape kinds (m_table[kindA + kindB * 8], none for pairings that
// never collide) and the seven algorithm objects it hands out (made from the physics allocator, destroyed with the table).
// Known: the original's class name, the layout (0x11C bytes) and both bodies. Assumed: the member names and the order of m_algorithms.
class SlCollisionAlgorithmTable
{
public:
	enum
	{
		kAlgorithm_ConvexConvex,
		kAlgorithm_ConvexConcave,
		kAlgorithm_TriangleBox,
		kAlgorithm_BoxBox,
		kAlgorithm_SphereSphere,
		kAlgorithm_SphereTriangle,
		kAlgorithm_Group,
		kNumAlgorithms
	};

	SlCollisionAlgorithmTable();                                    // 0x0043A960 (the table arrives in ESI)
	~SlCollisionAlgorithmTable();                                   // 0x0043AB30 (the table arrives in EAX)

	SlCollisionAlgorithm* m_table[kSlCollisionAlgorithm_Kinds * kSlCollisionAlgorithm_Kinds];
	SlCollisionAlgorithm* m_algorithms[kNumAlgorithms];           // +0x100
};

// What a convex shape (shape A of the data) is tested with against each triangle of a concave one (shape B): a triangle shape
// carrying the concave's transform and collision flags, and the table's algorithm for the convex and a triangle (none when the
// flags rule the pair out). Known: the original's class name and the members the code reads. Assumed: the member names and
// SetupForProcess's name.
class SlCollConcaveTriangleCallBack : public SlTriangleCallBack
{
public:
	// inline on the PC (built on the stack by SlCollisionAlgorithmConvexConcave)
	SlCollConcaveTriangleCallBack() : m_pAlgorithm(0)
	{
		m_collisionMask = 0xFFFFFFFF;
	}
	virtual ~SlCollConcaveTriangleCallBack();                       // 0x0043CBB0 (deleting 0x0043CBC0)
	virtual void ProcessTriangle(const SlCollTriangleData& triangle);    // 0x0043CCC0

	void SetupForProcess();                                         // 0x0043CC00 (the object arrives in EDI)

	SlCollisionAlgorithmData m_data;                  // +0x08
	SlCollShapeTriangle m_triangle;                   // +0x30
	const SlCollisionAlgorithm* m_pAlgorithm;         // +0x120
};

// a pair of objects the pair manager knows: their ids (the smaller first), the objects and the
// index of the result it has (-1 for none)
struct SlCollisionPair
{
	unsigned short m_idA;
	unsigned short m_idB;
	void* m_pObjectA;                       // +0x4
	void* m_pObjectB;                       // +0x8
	int m_resultIndex;                      // +0xC
};

unsigned int SlCollisionPair_Hash(unsigned int first, unsigned int second, unsigned int mask);   // 0x0043AB70

// The pairs, hashed by their two ids into buckets (each the first pair's index, -1 for none) and
// chained through m_pNext. The lock guards it while another thread adds pairs.
class SlCollisionPairManager : public SlCoreLockable
{
public:
	SlCollisionPairManager()
	{
		m_pHashTable = 0;
		m_pNext = 0;
		m_hashMask = 0;
		m_capacity = 0;
		m_numPairs = 0;
		m_pPairs = 0;
	}
	virtual ~SlCollisionPairManager();                              // 0x0043ABF0 (deleting 0x0043ABB0)
	virtual void Empty();                                           // 0x0043AC50
	virtual void GrowTo(unsigned int capacity);                     // 0x0043AC80
	// room for the capacity; the pair count is halved down to nothing first (its result unused, the loop kept)
	void Consolidate(unsigned int capacity)
	{
		for (unsigned int count = m_numPairs >> 1; count != 0; count >>= 1)
		{
		}
		GrowTo(capacity);
	}

	SlCollisionPair* AddCollisionPair(unsigned short idA, unsigned short idB, void* objectA, void* objectB);   // 0x0043ADC0
	SlCollisionPair* FindPair(unsigned short idA, unsigned short idB, unsigned int hash);    // 0x0043AF20
	int FindPairIndex(unsigned int hash, unsigned short idA, unsigned short idB) const;      // 0x0043AEE0
	int RemovePair(unsigned short idA, unsigned short idB);        // 0x0043AF70

	int* m_pHashTable;                      // +0x0C
	int* m_pNext;                           // +0x10
	unsigned int m_hashMask;                // +0x14
	unsigned int m_capacity;                // +0x18
	unsigned int m_numPairs;                // +0x1C
	SlCollisionPair* m_pPairs;            // +0x20
};

// A contact point between two collision objects, kept in their result: the triangle it is on (when it is), the points relative to
// each object, local to each and in the world, the normal from the first to the second, the depth along it, the combined friction
// and restitution, the impulse scales and the impulses the solver applied, the material record, its age, the user's tag and its
// debug colour.
// Known: the size (0x120, 0x110 used), the members the point setup, UpdatePoint and the result's refresh write and read. Assumed: the
// member names.
// The vectors are aligned SIMD values.
class SlCollisionPoint
{
public:
	SlCollisionPoint()
	{
		m_material[3] = 0;
	}

	void AddNewPoint(SlCollisionObject* objectA, SlCollisionObject* objectB, const SlCollisionPointContact& contact, unsigned int isNew);   // 0x0043C6C0 (the contact arrives in EAX)
	void UpdatePoint(unsigned int updateNormal, unsigned int updateMaterials);    // 0x0043C7C0
	int HasNoImpulse() const;                                       // 0x004AC930 (all four impulse scales 0)
	void SetLocalPoints(const SlSimdMath::SlVector4& localA, const SlSimdMath::SlVector4& localB, unsigned int updateNormal);   // 0x008A61F0

	SlSimdMath::SlVector4 m_triangle[3];  // +0x00
	SlSimdMath::SlVector4 m_relativeA;    // +0x30 the point on A less A's position
	SlSimdMath::SlVector4 m_relativeB;    // +0x40
	SlSimdMath::SlVector4 m_localA;       // +0x50 the point in A's shape space
	SlSimdMath::SlVector4 m_localB;       // +0x60
	SlSimdMath::SlVector4 m_worldA;       // +0x70
	SlSimdMath::SlVector4 m_worldB;       // +0x80
	SlSimdMath::SlVector4 m_normal;       // +0x90 from A to B
	SlSimdMath::SlVector4 m_tangent;      // +0xA0 the friction direction (the sliding direction at set-up)
	int m_onTriangle;                       // +0xB0
	int m_hasTangent;                       // +0xB4 m_tangent is set; cleared for a new point
	float m_depth;                          // +0xB8
	float m_restitution;                    // +0xBC the bounce: the separation speed is this part of the closing speed
	float m_friction;                       // +0xC0 the friction impulse is at most this times the normal impulse
	float m_impulseScale[4];                // +0xC4 1 for a new point
	float m_normalImpulse;                  // +0xD4
	float m_tangentImpulse;                 // +0xD8
	unsigned int m_material[4];             // +0xDC the material record (its last word cleared on construction)
	float m_age;                            // +0xEC
	int m_ageFrames;                        // +0xF0
	int m_isNew;                            // +0xF4
	SlCollisionObject* m_pObjectA;        // +0xF8
	SlCollisionObject* m_pObjectB;        // +0xFC
	void* m_userTag;                        // +0x100 the owner's (a body, ray or plane), opaque here
	unsigned int m_debugColour;             // +0x104 green for a new point
	int m_userState;                        // +0x108 cleared for a new point
	int m_invalid;                          // +0x10C dropped at the next refresh
	int m_userFlags;                        // +0x110
};

// the points found between two collision objects
class SlCollisionResult
{
public:
	~SlCollisionResult()
	{
	}

	SlCollisionPoint* AddNewPoint(SlCollisionObject* object, SlCollisionPointContact& contact);   // 0x00439EA0
	SlCollisionPoint* GetInsertPoint(const unsigned int* material, const SlSimdMath::SlVector4& localA, unsigned int& isNew);   // 0x00439D90
	void RefreshPoints();                                           // 0x0043A050 (the result arrives in ESI)

	SlCollisionObject* m_pObjectA;
	SlCollisionObject* m_pObjectB;        // +0x4
	SlCoreArray<SlCollisionPoint > m_points;    // +0x8
};

// A phantom: a collision object (with or without a shape) that collides with nothing but tells its
// listener what overlaps it. Without a shape it is in the sweep and prune by its own bounds, with
// its own collision type and flags.
class SlCollisionPhantom : public SlCollisionObject, public SlCollisionResultInterface
{
public:
	SlCollisionPhantom();                                           // 0x004393C0
	virtual ~SlCollisionPhantom();                                  // 0x00439590 (deleting 0x00439550)
	virtual void UpdateSAPVisibility(unsigned int visible);         // 0x00439800
	virtual void AddOverlap(const SlCollisionResultInfo& info);   // 0x004398D0
	virtual void AddPenetration(const SlCollisionResultInfo& info, const SlSimdMath::SlVector4& normal, const SlSimdMath::SlVector4& pointA, const SlSimdMath::SlVector4& pointB);   // 0x00439910

	void InternalCheckPairs(unsigned int update);                  // 0x00439640
	void AddCollisionPair(unsigned short idA, unsigned short idB, SlSAPObject* objectA, SlSAPObject* objectB);   // 0x004399E0 (the phantom arrives in EAX)
	void RemoveCollisionPair(unsigned short idA, unsigned short idB, SlSAPObject*, SlSAPObject*)
	{
		m_pairs.RemovePair(idA, idB);
	}

	// the collision type and flags of a shapeless phantom, set while it is not in the sweep and prune
	void SetCollisionType(unsigned int type)
	{
		if (m_pWorld == 0 || m_sapHandle == SlCollShape::kNoSAPHandle)
		{
			m_collisionType = type;
		}
	}

	void SetCollisionFlags(unsigned int flags)
	{
		if (m_pWorld == 0 || m_sapHandle == SlCollShape::kNoSAPHandle)
		{
			m_collisionFlags = flags;
		}
	}

	SlCollisionPairManager m_pairs;       // +0xF8
	SlCollisionResult m_result;           // +0x11C
	SlAABB_CE m_aabb;                     // +0x130 its bounds when it has no shape
	unsigned short m_sapHandle;             // +0x150 its own object in the sweep and prune
	unsigned int m_collisionFlags;          // +0x154 used without a shape
	unsigned int m_collisionType;           // +0x158 used without a shape
	unsigned int m_spare;                   // +0x15C zeroed by the constructor; no other use found on PC
};

// Rays. Known: the class tree and method names (from the original), the sizes (0x170, 0x250, 0x80, 0x40) and the
// members the constructors, RayCast, GetRayResultFillIn and the triangle test set. Assumed: the member names.

// one hit of a ray: the triangle hit (when there was one), the point, the normal, the material, the
// distance along the ray (a fraction of it), the object and its sweep and prune id
class SlCollisionRayCastResult
{
public:
	SlCollisionRayCastResult()
	{
		m_material[3] = 0;
		m_distance = 1.0e6f;
		m_hit = 0;
	}

	// the triangle hit: three separate vectors (built without the array helper), read as an array from the first
	SlSimdMath::SlVector4 m_triangle0;    // +0x00
	SlSimdMath::SlVector4 m_triangle1;    // +0x10
	SlSimdMath::SlVector4 m_triangle2;    // +0x20
	SlSimdMath::SlVector4 m_point;        // +0x30
	SlSimdMath::SlVector4 m_normal;       // +0x40
	unsigned int m_material[4];             // +0x50
	float m_distance;                       // +0x60
	int m_onTriangle;                       // +0x64 the triangle above is the one hit
	int m_hit;                              // +0x68 its distance is not the empty 1e6
	SlCollisionObject* m_pObject;         // +0x6C
	unsigned short m_sapHandle;             // +0x70
};

// where a ray cast puts a hit at a distance: the result to fill in, or none when the hit is not
// wanted (the distance may be rescaled)
class SlRayCastTriangleListener
{
public:
	virtual ~SlRayCastTriangleListener() {}
	virtual SlCollisionRayCastResult* GetRayResultFillIn(float& distance) = 0;
};

// what may stop a ray besides the object it ignores
class SlCollisionRayFilter
{
public:
	virtual ~SlCollisionRayFilter() {}
	virtual int AcceptObject(SlCollisionObject* object) = 0;
};

// a ray against the triangles of a concave shape, in the shape's (or object's) local space: hits
// in front (or on both sides when double sided) go to the listener
class SlRayCastTriangle : public SlTriangleCallBack
{
public:
	SlRayCastTriangle()
	{
		m_collisionMask = 0xFFFFFFFF;
	}
	virtual void ProcessTriangle(const SlCollTriangleData& triangle);    // 0x004390B0

	void SetupForProcess(SlCollisionObject* object, const SlCollShape* shape, const SlSimdMath::SlVector4& start, const SlSimdMath::SlVector4& direction, unsigned int doubleSided, unsigned short sapHandle, SlRayCastTriangleListener* listener, unsigned int collisionMask);   // 0x00438C20 (the object arrives in ESI, the shape in EDI, the id in CX)

	SlSimdMath::SlVector4 m_localStart;   // +0x10
	SlSimdMath::SlVector4 m_localDirection;   // +0x20
	SlCollisionObject* m_pObject;         // +0x30
	unsigned int m_doubleSided;             // +0x34
	unsigned short m_sapHandle;             // +0x38
	SlRayCastTriangleListener* m_pListener;   // +0x3C
};

// a ray against a convex shape (GJK)
namespace SlCollisionConvexRayCast
{
	// the shape's furthest point along a direction, both in world space (transform in ESI, out in EDI)
	void GetWorldSupport(const SlCollShapeConvex* shape, const SlSimdMath::SlVector4& direction,
		const SlSimdMath::SlMatrix4& transform, SlSimdMath::SlVector4& out);  // 0x00438220
	void PerformRayCast(SlCollShapeConvex* shape, const SlSimdMath::SlVector4& start, const SlSimdMath::SlVector4& direction, const SlCollisionObject* object, unsigned short sapHandle, SlRayCastTriangleListener* listener);   // 0x004382F0
}

// a phantom tested against the objects its pairs name: those that pass the filter, and are not the
// object to ignore, go to RayTestAllPairsObjectCallback
class SlCollisionRayBase : public SlCollisionPhantom
{
public:
	SlCollisionRayBase();                                           // 0x004389E0 (the object arrives in ESI)
	virtual ~SlCollisionRayBase() {}                                // 0x00438AA0 (deleting 0x00438A50)
	virtual void ClearCachedTris() {}
	virtual void RayTestAllPairsObjectCallback(SlCollisionObject* object, SlCollShape* shape, unsigned short sapHandle) = 0;

	void RayTestAllPairs(unsigned int collisionType);              // 0x00438AC0 (the ray passed on the stack)
	int PassesFilter(SlCollisionObject* object) const;           // 0x00431160 (the ray in EAX, the object in EDX)

	SlCollisionRayFilter* m_pFilter;      // +0x160
	SlCollisionObject* m_pIgnoreObject;   // +0x164
	int m_useCachedHits;                    // +0x168 test the last cast's hit first
};

// A ray: cast from a start along a direction (the whole segment, or in steps of a length), its hits
// sorted by distance into the caller's results (or its own one)
class SlCollisionRay : public SlCollisionRayBase, public SlRayCastTriangleListener
{
public:
	SlCollisionRay();                                               // 0x00431190
	virtual ~SlCollisionRay();                                      // 0x00431270 (deleting 0x00431220)
	virtual void ClearCachedTris();                                 // 0x00431290
	virtual void RayTestAllPairsObjectCallback(SlCollisionObject* object, SlCollShape* shape, unsigned short sapHandle);   // 0x00431850
	virtual SlCollisionRayCastResult* GetRayResultFillIn(float& distance);   // 0x004319B0

	int RayCast(const SlSimdMath::SlVector4& start, const SlSimdMath::SlVector4& direction, unsigned int collisionType, SlCollisionObject* ignore, unsigned int doubleSided, float stepLength, unsigned int collisionMask);   // 0x004312D0
	void SetResultPointers(SlCollisionRayCastResult* results, unsigned int count);   // 0x00431AE0

	SlSimdMath::SlVector4 m_start;        // +0x180
	SlSimdMath::SlVector4 m_direction;    // +0x190
	SlCollisionRayCastResult* m_pResults; // +0x1A0
	unsigned int m_numResults;              // +0x1A4
	unsigned int m_numHits;                 // +0x1A8
	unsigned int m_doubleSided;             // +0x1AC
	unsigned int m_collisionMask;           // +0x1B0
	SlCollisionRayCastResult m_ownResult; // +0x1C0
	float m_stepStart;                      // +0x240 how far along the ray the step starts
	float m_rayLength;                      // +0x244
	float m_stepLength;                     // +0x248
	int m_stepping;                         // +0x24C the distances are a step's
};

// Ray groups. Known: the class tree and method names (from the original), the sizes (a ray 0x130 from the array's
// reserve, the group 0x1D0 from its place in VehicleModel) and the members the constructors, SetupForProcess, ProcessTriangle and
// ExecuteAllRayCasts use. Assumed: the member names.

// One ray of a group: a start and direction and the box around them, whether it still needs casting
// and the materials it hits, the same taken into the space of the object being tested, and its hits
// (sorted by distance) in the caller's results or its own one.
class InternalRay : public SlRayCastTriangleListener
{
public:
	InternalRay();                                                  // inlined in the rays' Reserve
	virtual ~InternalRay() {}   // deleting destructor
	virtual SlCollisionRayCastResult* GetRayResultFillIn(float& distance);   // 0x004C1910

	void SetResultPointers(SlCollisionRayCastResult* results, unsigned int count);   // 0x004C1A30
	void ClearResults();                                            // 0x004C1A60

	SlSimdMath::SlVector4 m_start;        // +0x10
	SlSimdMath::SlVector4 m_direction;    // +0x20
	SlAABB_MinMax m_bounds;               // +0x30 around the start and the end
	int m_needsCast;                        // +0x50 cleared when the last cast's hits were all found again
	unsigned int m_collisionMask;           // +0x54 the triangle materials it hits (all when 0xFFFFFFFF)
	SlSimdMath::SlVector4 m_localStart;   // +0x60 in the space of the object being tested
	SlSimdMath::SlVector4 m_localDirection;   // +0x70
	SlAABB_MinMax m_localBounds;          // +0x80
	SlCollisionRayCastResult* m_pResults; // +0xA0
	unsigned int m_numResults;              // +0xA4
	unsigned int m_numHits;                 // +0xA8
	SlCollisionRayCastResult m_ownResult; // +0xB0
};

// The group's triangle callback: a concave shape's triangles against each ray of the group that
// still needs casting, in the object's local space
class SlRayCastGroupTriangleCallBack : public SlTriangleCallBack
{
public:
	explicit SlRayCastGroupTriangleCallBack(SlCoreArray<InternalRay>* rays)
	{
		m_collisionMask = 0xFFFFFFFF;
		m_pObject = 0;
		m_pRays = rays;
	}
	virtual void ProcessTriangle(const SlCollTriangleData& triangle);    // 0x004C1DE0

	void SetupForProcess(SlCollisionObject* object, unsigned int doubleSided, unsigned short sapHandle);   // 0x004C1AB0

	SlCollisionObject* m_pObject;         // +0x08
	SlCoreArray<InternalRay>* m_pRays;   // +0x0C
	unsigned int m_doubleSided;             // +0x10
	unsigned short m_sapHandle;             // +0x14
};

// A group of rays cast together: their common bounds go to the sweep and prune once, and each object
// the pairs name is tested against every ray that still needs casting (convex shapes by GJK, concave
// ones through the triangle callback). The rays' hits go to their own results.
class SlCollisionRayGroup : public SlCollisionRayBase
{
public:
	explicit SlCollisionRayGroup(unsigned int count);              // 0x004C20E0
	virtual ~SlCollisionRayGroup();                                 // 0x004C2250 (deleting 0x004C21A0)
	virtual void ClearCachedTris();                                 // 0x004C22E0
	virtual void RayTestAllPairsObjectCallback(SlCollisionObject* object, SlCollShape* shape, unsigned short sapHandle);   // 0x004C2510
	virtual void ClearCachedTri(unsigned int ray);                  // 0x004C2360

	void ExecuteAllRayCasts(unsigned int collisionType, SlCollisionObject* ignore, unsigned int doubleSided);   // 0x004C2380
	void RayTestObject(SlCollisionObject* object, SlCollShape* shape, unsigned short sapHandle);   // 0x004C2520
	void PerformLastTriTest(unsigned int collisionType);           // 0x004C2660

	unsigned int m_doubleSided;             // +0x170
	SlAABB_CE m_rayBounds;                // +0x180 around every ray that needs casting
	SlRayCastGroupTriangleCallBack m_triangleCallBack;   // +0x1A0
	SlCoreArray<InternalRay> m_rays;   // +0x1B8
};

#include "SlPhysics/Common/Shared/SlCollisionPoint.inl"
