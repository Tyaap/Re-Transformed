#pragma once
// Hand-written (docs/Overrides.csv: hand). SlPhysics' collision world and its sweep and prune broad
// phase: the mutex they lock with, the sweep and prune's endpoint arrays and boxes, the interface
// told about new and lost pairs, the result pair manager and the world itself.
// Known: the class and method names (from the original: SAPEndPoint, SAPBox, SAPEndPointArray,
// eSlSAPAxis, SlCollisionSAPPairAddInterface, SlCollisionWorldSAPAddPairs,
// SlCollisionResultPairManager, SlCollisionWorld's OnLock / OnUnlock), the sizes (sweep and prune
// 0x118, result pair manager 0x3C, world 0x94) and the members the constructors and the code use.
// Assumed: the member names.
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlRender/Common/SlInterlocked.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "SlPhysics/Common/Shared/eSlSAPAxis.h"

namespace SlSimdMath { class SlVector4; }

// the three axes of the sweep and prune (eSlSAPAxis itself is declared with the other types)
const ::eSlSAPAxis kSAPAxis_X = static_cast<::eSlSAPAxis>(0);
const ::eSlSAPAxis kSAPAxis_Y = static_cast<::eSlSAPAxis>(1);
const ::eSlSAPAxis kSAPAxis_Z = static_cast<::eSlSAPAxis>(2);

// an end of a box on an axis: the box's handle (bit 31 set for its maximum) and the value
struct SAPEndPoint
{
	enum
	{
		kMaximum = 0x80000000
	};

	unsigned int m_word;
	float m_value;
};

// an object of the sweep and prune: the indices of its endpoints on each axis and the object
struct SAPBox
{
	unsigned int m_min[3];
	unsigned int m_max[3];
	SlSAPObject* m_pObject;               // +0x18
};

class SlCollisionSweepAndPrune;

// what the sweep and prune tells about pairs of objects that start or stop overlapping: the
// interface hands them to its pair manager (a pair of an object with itself is ignored)
class SlCollisionSAPPairAddInterface
{
public:
	SlCollisionSAPPairAddInterface() {}
	virtual ~SlCollisionSAPPairAddInterface() {}  // deleting destructor
	virtual void AddPair(unsigned short idA, unsigned short idB, SlSAPObject* objectA, SlSAPObject* objectB);      // 0x00433880
	virtual void RemovePair(unsigned short idA, unsigned short idB, SlSAPObject* objectA, SlSAPObject* objectB);   // 0x004338B0

	SlCollisionPairManager* m_pPairManager;   // +0x04
};

// the endpoints of one axis, kept sorted by value; moving an endpoint past another may start or end
// the overlap of their boxes
class SAPEndPointArray
{
public:
	// out of line through the vector constructor (folded with an identical zeroing body, 0x00746CC0)
	SAPEndPointArray()
	{
		m_pData = 0;
		m_count = 0;
		m_capacity = 0;
	}
	~SAPEndPointArray();                                            // folded with DeleteAll (0x004338D0)
	void DeleteAll();                                               // 0x004338D0
	void GrowTo(unsigned int capacity);                             // 0x00433900
	// the first endpoint not below the value (a binary search; no out-of-line copy on the PC build)
	unsigned int FindIndex(float value)
	{
		int low = -1;
		int high = static_cast<int>(m_count);
		while (high - low > 1)
		{
			const int middle = (low + high) >> 1;
			if (m_pData[middle].m_value < value)
			{
				low = middle;
			}
			else
			{
				high = middle;
			}
		}
		return static_cast<unsigned int>(high);
	}
	void SortUp(unsigned int position, SlCollisionSweepAndPrune& sap, ::eSlSAPAxis index, SlCollisionSAPPairAddInterface* pairs);     // 0x004339B0
	void SortDown(unsigned int position, SlCollisionSweepAndPrune& sap, ::eSlSAPAxis index, SlCollisionSAPPairAddInterface* pairs);   // 0x00433B50
	void InsertTwoSpaces(unsigned int minimum, unsigned int maximum, ::eSlSAPAxis index, SlCollisionSweepAndPrune& sap);           // 0x00433CC0
	void InsertManySpaces(int count, const unsigned int* positions, ::eSlSAPAxis index, SlCollisionSweepAndPrune& sap);            // 0x00433FA0
	void RemoveTwoPoints(unsigned int minimum, unsigned int maximum, ::eSlSAPAxis index, SlCollisionSweepAndPrune& sap);           // 0x00434060
	void RemoveManyPoints(int count, const unsigned int* positions, ::eSlSAPAxis index, SlCollisionSweepAndPrune& sap);            // 0x00434310
	void AddOverlapsBelow(::eSlSAPAxis index, unsigned int handle, unsigned int last, SlCollisionSweepAndPrune& sap, SlCollisionSAPPairAddInterface* pairs);      // 0x004343B0
	void AddOverlapsAbove(::eSlSAPAxis index, unsigned int handle, unsigned int first, SlCollisionSweepAndPrune& sap, SlCollisionSAPPairAddInterface* pairs);     // 0x00434490
	void RemoveOverlapsBelow(::eSlSAPAxis index, unsigned int handle, unsigned int last, SlCollisionSweepAndPrune& sap, SlCollisionSAPPairAddInterface* pairs);   // 0x00434570
	void RemoveOverlapsAbove(::eSlSAPAxis index, unsigned int handle, unsigned int first, SlCollisionSweepAndPrune& sap, SlCollisionSAPPairAddInterface* pairs);  // 0x00434650
	void ShuffleSpaces(unsigned int oldMinimum, unsigned int oldMaximum, unsigned int newMinimum, unsigned int newMaximum, ::eSlSAPAxis index, SlCollisionSweepAndPrune& sap);   // 0x00434930

	SAPEndPoint* m_pData;
	unsigned int m_count;
	unsigned int m_capacity;
};

// The sweep and prune broad phase: boxes sorted by their endpoints on three axes. New boxes can be
// batched (up to five) and removals deferred (up to ten) while it is busy; the pairs it finds go to
// the pair-add interface (its own, into its pair manager, unless the owner gives one). The lock word
// says pairs are being read; the lock listener (the world) is told around it.
class SlCollisionSweepAndPrune : public SlCoreLockable
{
public:
	explicit SlCollisionSweepAndPrune(SlCollisionSAPPairAddInterface* pairAdd);   // 0x00434AE0 (the object passed on the stack)
	~SlCollisionSweepAndPrune();                                    // 0x00434CC0

	unsigned short AddObject(const SlAABB_CE* aabb, SlSAPObject* object);     // 0x00434D70
	unsigned short SwapObject(const SlAABB_CE* aabb, SlSAPObject* object);    // 0x00434FC0
	void InsertObject(const SlAABB_CE* aabb, unsigned short handle);            // 0x00435360
	void AddDeferredObjects();                                      // 0x00435630
	void UpdateObject(const SlAABB_CE* aabb, unsigned short handle);            // 0x00435A50
	void RemoveObject(unsigned short handle);                       // 0x00435C50
	void RemoveDeferredObjects();                                   // 0x00435D70

	SlCollisionPairManager m_pairs;       // +0x08
	SlCoreArray<SAPBox > m_boxes;   // +0x2C
	SlCoreArray<unsigned int> m_freeHandles;     // +0x38
	SAPEndPointArray m_axes[3];           // +0x44
	SlCollisionSAPPairAddInterface m_defaultPairAdd;  // +0x68
	SlCollisionSAPPairAddInterface* m_pPairAdd;       // +0x70
	unsigned short m_deferredRemovals[10];  // +0x74
	int m_numDeferredRemovals;              // +0x88
	unsigned short m_deferredHandles[6];    // +0x8C
	float m_deferredMin[5][3];              // +0x98
	float m_deferredMax[5][3];              // +0xD4
	unsigned int m_numDeferredAdds;         // +0x110
	int m_batching;                         // +0x114
};

// the pair manager of the world's pairs whose shapes collide: each pair's result (the points between
// them) and the results' unique ids
class SlCollisionResultPairManager : public SlCollisionPairManager
{
public:
	SlCollisionResultPairManager() {}
	virtual ~SlCollisionResultPairManager();  // deleting destructor
	virtual void Empty();                                           // 0x0043A500
	virtual void GrowTo(unsigned int capacity);                     // 0x0043A490

	void RemoveResult(SlCollisionObject* object);                 // 0x0043A2D0
	SlCollisionResult* AddResult(const SlCollisionResultInfo& info);   // 0x0043A330
	void UpdateResults();                                           // 0x0043A420

	SlCoreArray<SlCollisionResult > m_results;  // +0x24
	SlCoreArray<unsigned int> m_freeResultIds;   // +0x30
};

// the world's pair callback: pairs of collidable objects (not both frozen) go to its pair manager; a
// phantom of the pair keeps the pair itself
class SlCollisionWorldSAPAddPairs : public SlCollisionSAPPairAddInterface
{
public:
	virtual void AddPair(unsigned short idA, unsigned short idB, SlSAPObject* objectA, SlSAPObject* objectB);      // 0x00431D40
	virtual void RemovePair(unsigned short idA, unsigned short idB, SlSAPObject* objectA, SlSAPObject* objectB);   // 0x00431DF0
};

// the result interface the world's update hands the algorithms: overlaps and penetrations become
// results in the result pair manager (a penetration also adds its contact point)
class SlCollisionResultWorldInterface : public SlCollisionResultInterface
{
public:
	explicit SlCollisionResultWorldInterface(SlCollisionResultPairManager& manager) : m_unknown8(0), m_pManager(&manager) {}
	virtual void AddOverlap(const SlCollisionResultInfo& info);  // 0x00431CB0
	virtual void AddPenetration(const SlCollisionResultInfo& info, const SlSimdMath::SlVector4& normal, const SlSimdMath::SlVector4& pointA, const SlSimdMath::SlVector4& pointB);   // 0x00431CC0

	unsigned int m_unknown8;                // +0x08 cleared by the constructor
	SlCollisionResultPairManager* m_pManager;     // +0x0C
};

// what is told after every world update
class SlCollisionWorldUpdateListener
{
public:
	virtual ~SlCollisionWorldUpdateListener() {}
	virtual void OnWorldUpdate(unsigned int detect) = 0;
};

// a deferred add (1) or removal (0) of an object while the sweep and prune is busy
struct SlCollisionDeferredAddRemoval
{
	SlSAPObject* m_pObject;
	unsigned int m_add;
};

// The collision world: its objects (all of them, and the moving ones updated each frame), the sweep
// and prune, the algorithm table (by the two shapes' kinds), the result pair manager, the free unique
// ids and the changes waiting for the sweep and prune.
class SlCollisionWorld : public SlCoreLockableListener
{
public:
	SlCollisionWorld();                                             // 0x00431E70
	virtual ~SlCollisionWorld();                                    // 0x00431FE0 (deleting 0x00431FA0)
	virtual void OnLock();                                          // 0x00432600
	virtual void OnUnlock();                                        // 0x00432600 (the same body)

	void Reset();                                                   // 0x004321B0
	void Update(unsigned int detect);                               // 0x00432360
	void Add(SlCollisionObjectBase* object);                      // 0x00432670
	void Remove(SlCollisionObjectBase* object);                   // 0x00432730
	int AddDeferredAddRemoval(SlSAPObject* object, unsigned int add);  // Defined in the class body.
	void UpdateDeferredAddRemoval();                                // 0x00432610 (the world arrives in EDI)

	SlCollisionSweepAndPrune* m_pSAP;     // +0x04
	SlCoreArray<SlCollisionObjectBase* > m_spareObjects;   // +0x08 never filled on PC
	SlCoreArray<SlCollisionObjectBase* > m_objects;        // +0x14
	SlCoreArray<SlCollisionObjectBase* > m_dynamicObjects; // +0x20
	SlCoreArray<SlCollisionDeferredAddRemoval > m_deferred; // +0x2C
	SlMutex m_deferredMutex;              // +0x38
	SlCollisionAlgorithmTable* m_pAlgorithmTable; // +0x54 by the two shapes' kinds (8 x 8)
	SlCollisionResultPairManager* m_pResultPairManager;          // +0x58
	SlCollisionWorldSAPAddPairs m_sapAddPairs;                    // +0x5C
	unsigned short m_nextUniqueID;          // +0x64
	SlCoreArray<unsigned int> m_freeUniqueIDs;   // +0x68
	SlCollisionWorldUpdateListener* m_pUpdateListener;            // +0x74
	SlMutex m_mutex;                      // +0x78
};
