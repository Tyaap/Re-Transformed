// The collision world: its objects (and the moving ones, updated every frame), the sweep and prune
// (whose pairs come back through the world's pair callback), the algorithm table (by the two
// shapes' kinds), the result pair manager, and the changes waiting while the sweep and prune is
// locked (sorted by object, under their own mutex). An update reads the sweep and prune's pairs
// while it is locked, runs the algorithm of every pair of collidable active objects (at most one
// frozen) whose shapes accept each other's collision types, lets the moving objects do their own
// detection and refreshes the results.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/SlCollisionWorld.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include <malloc.h>
#include <new>
#include <string.h>
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysics.h"

void SlDeferredArray_InsertAt(SlCoreArray<SlCollisionDeferredAddRemoval>& list, unsigned int index, SlSAPObject* const& object);
int SlDeferredArray_Set(SlCoreArray<SlCollisionDeferredAddRemoval>& list, SlSAPObject* const& object, const unsigned int& add);

// The collision resource ("SlResourceCollision") is marked ready when it loads; unloading needs
// nothing (the other "return 1" functions).
unsigned int SlCollisionRegistration::RegisterCollision(void* data, unsigned int, void*, unsigned int, void*)
{
	SlResourceDatabase::SetReady(static_cast<SlResourceHeader*>(data), SlStringIdHash<20>::Calc("SlResourceCollision", kFnvOffsetBasis) >> 4);
	return 1;
}

unsigned int SlCollisionRegistration::UnRegisterCollision(void*, unsigned int, void*, unsigned int, void*)
{
	return 1;
}

void SlCollisionRegistration::Init()
{
	SlResourceDatabase::AddRegisterHandler(SlStringIdHash<20>::Calc("SlResourceCollision", kFnvOffsetBasis) >> 4, &RegisterCollision);
	SlResourceDatabase::AddUnRegisterHandler(SlStringIdHash<20>::Calc("SlResourceCollision", kFnvOffsetBasis) >> 4, &UnRegisterCollision);
}

// The update's result interface: an overlap becomes a result; a penetration also gets the contact
// worked out and added as a point for the second object

void SlCollisionResultWorldInterface::AddOverlap(const SlCollisionResultInfo& info)
{
	m_pManager->AddResult(info);
}

void SlCollisionResultWorldInterface::AddPenetration(const SlCollisionResultInfo& info, const SlSimdMath::SlVector4& normal, const SlSimdMath::SlVector4& pointA, const SlSimdMath::SlVector4& pointB)
{
	SlCollisionResult* const result = m_pManager->AddResult(info);
	SlCollisionPointContact contact;
	contact.m_material[3] = 0;
	contact.m_onTriangle = 0;
	GenerateContactInfo(contact, *result, normal, pointA, pointB);
	result->AddNewPoint(info.m_pObjectB, contact);
}

// The world's pair callback: pairs of two collidable objects (not both frozen) go to the pair
// manager; a phantom of the pair takes the pair into its own pairs (once for each phantom). Lost
// pairs leave the pair manager and the phantoms'.

void SlCollisionWorldSAPAddPairs::AddPair(unsigned short idA, unsigned short idB, SlSAPObject* objectA, SlSAPObject* objectB)
{
	if (objectA == objectB)
	{
		return;
	}
	if ((objectA->m_typeFlags & SlSAPObject::kType_Phantom) == 0 && (objectB->m_typeFlags & SlSAPObject::kType_Phantom) == 0)
	{
		if ((objectA->m_typeFlags & SlSAPObject::kType_CollisionObject) != 0 && (objectB->m_typeFlags & SlSAPObject::kType_CollisionObject) != 0)
		{
			const unsigned int frozenA = static_cast<SlCollisionObjectBase*>(objectA)->m_stateFlags & SlCollisionObjectBase::kState_Frozen;
			const unsigned int frozenB = static_cast<SlCollisionObjectBase*>(objectB)->m_stateFlags & SlCollisionObjectBase::kState_Frozen;
			if (frozenA != SlCollisionObjectBase::kState_Frozen || frozenB != frozenA)
			{
				SlCollisionSAPPairAddInterface::AddPair(idA, idB, objectA, objectB);
			}
		}
		return;
	}
	SlCollisionPhantom* phantoms[2] = { 0, 0 };
	if ((objectA->m_typeFlags & SlSAPObject::kType_Phantom) != 0)
	{
		phantoms[0] = static_cast<SlCollisionPhantom*>(objectA);
	}
	if ((objectB->m_typeFlags & SlSAPObject::kType_Phantom) != 0)
	{
		phantoms[1] = static_cast<SlCollisionPhantom*>(objectB);
	}
	for (unsigned int i = 0; i < 2; ++i)
	{
		if (phantoms[i] != 0)
		{
			phantoms[i]->AddCollisionPair(idA, idB, objectA, objectB);
		}
	}
}

void SlCollisionWorldSAPAddPairs::RemovePair(unsigned short idA, unsigned short idB, SlSAPObject* objectA, SlSAPObject* objectB)
{
	if (objectA == objectB)
	{
		return;
	}
	m_pPairManager->RemovePair(idA, idB);
	if ((objectA->m_typeFlags & SlSAPObject::kType_Phantom) == 0 && (objectB->m_typeFlags & SlSAPObject::kType_Phantom) == 0)
	{
		return;
	}
	SlCollisionPhantom* phantoms[2] = { 0, 0 };
	if ((objectA->m_typeFlags & SlSAPObject::kType_Phantom) != 0)
	{
		phantoms[0] = static_cast<SlCollisionPhantom*>(objectA);
	}
	if ((objectB->m_typeFlags & SlSAPObject::kType_Phantom) != 0)
	{
		phantoms[1] = static_cast<SlCollisionPhantom*>(objectB);
	}
	for (unsigned int i = 0; i < 2; ++i)
	{
		if (phantoms[i] != 0)
		{
			phantoms[i]->RemoveCollisionPair(idA, idB, objectA, objectB);
		}
	}
}

// Construction and destruction

template SlCollisionResultPairManager* SlPhysicsAllocator::Construct<SlCollisionResultPairManager >();

// the sweep and prune (its pairs through the world's callback; the world told about its lock) and
// the algorithm table made, then the arrays and results sized
SlCollisionWorld::SlCollisionWorld()
{
	m_pResultPairManager = 0;
	m_pUpdateListener = 0;
	m_nextUniqueID = 0;
	void* const sapMemory = SlPhysicsAllocator::ms_pAllocateFunc(sizeof(SlCollisionSweepAndPrune), 0x10);
	m_pSAP = new (sapMemory) SlCollisionSweepAndPrune(&m_sapAddPairs);
	m_pSAP->m_pListener = this;
	m_pAlgorithmTable = SlPhysicsAllocator::Construct<SlCollisionAlgorithmTable>();
	Reset();
}

// every object out, the waiting changes dropped; the sweep and prune, the results and the
// algorithm table freed
SlCollisionWorld::~SlCollisionWorld()
{
	m_mutex.Lock();
	while (m_objects.m_count != 0)
	{
		Remove(m_objects.m_pData[m_objects.m_count - 1]);
	}
	while (m_dynamicObjects.m_count != 0)
	{
		Remove(m_dynamicObjects.m_pData[m_dynamicObjects.m_count - 1]);
	}
	m_dynamicObjects.m_count = 0;
	m_objects.m_count = 0;
	m_deferredMutex.Lock();
	m_deferred.m_count = 0;
	m_deferredMutex.Unlock();
	SlPhysicsAllocator::Destruct(m_pSAP);
	SlPhysicsAllocator::Destruct(m_pResultPairManager);
	SlPhysicsAllocator::Destruct(m_pAlgorithmTable);
	m_pUpdateListener = 0;
	m_mutex.Unlock();
}

// the arrays sized for the configured object count (the moving ones get an eighth), the result
// pair manager made anew for the configured pair count and the waiting changes given 16 entries
void SlCollisionWorld::Reset()
{
	m_mutex.Lock();
	m_freeUniqueIDs.Reserve(g_SlPhysics_MaxBodies);
	SlPhysicsAllocator::Destruct(m_pResultPairManager);
	m_pResultPairManager = SlPhysicsAllocator::Construct<SlCollisionResultPairManager >();
	m_pResultPairManager->GrowTo(g_SlCollisionWorld_maxPairs);
	m_objects.Reserve(g_SlPhysics_MaxBodies);
	m_dynamicObjects.Reserve(static_cast<unsigned int>(static_cast<int>(g_SlPhysics_MaxBodies) / 8));
	m_deferredMutex.Lock();
	m_deferred.Reserve(0x10);
	m_deferredMutex.Unlock();
	m_mutex.Unlock();
}

// The update

void SlCollisionWorld::Update(unsigned int detect)
{
	m_mutex.Lock();
	if (detect != 0)
	{
		m_pSAP->Lock();
		const unsigned int pairCount = m_pSAP->m_pairs.m_numPairs;
		const SlCollisionPair* const source = m_pSAP->m_pairs.m_pPairs;
		SlCollisionPair* const pairs = static_cast<SlCollisionPair*>(_alloca(pairCount * sizeof(SlCollisionPair)));
		for (unsigned int i = 0; i < pairCount; ++i)
		{
			pairs[i] = source[i];
		}
		m_pSAP->Unlock();

		SlCollisionResultWorldInterface results(*m_pResultPairManager);
		SlCollisionAlgorithmData data;
		data.m_pTable = m_pAlgorithmTable;
		data.m_pResultInterface = &results;
		data.m_update = 1;
		for (unsigned int i = 0; i < pairCount; ++i)
		{
			SlCollisionObject* const a = static_cast<SlCollisionObject*>(pairs[i].m_pObjectA);
			SlCollisionObject* const b = static_cast<SlCollisionObject*>(pairs[i].m_pObjectB);
			if ((a->m_typeFlags & SlSAPObject::kType_CollisionObject) == 0 || (b->m_typeFlags & SlSAPObject::kType_CollisionObject) == 0)
			{
				continue;
			}
			const unsigned int frozen = (((a->m_stateFlags & SlCollisionObjectBase::kState_Frozen) == SlCollisionObjectBase::kState_Frozen || (a->m_stateFlags & 2) != 0)) + (((b->m_stateFlags & SlCollisionObjectBase::kState_Frozen) == SlCollisionObjectBase::kState_Frozen || (b->m_stateFlags & 2) != 0));
			if ((a->m_stateFlags & SlCollisionObjectBase::kState_Active) == 0 || (b->m_stateFlags & SlCollisionObjectBase::kState_Active) == 0 || frozen >= 2)
			{
				continue;
			}
			SlCollShape* const shapeA = a->m_pShape;
			SlCollShape* const shapeB = b->m_pShape;
			if ((shapeB->m_collisionFlags & shapeA->m_collisionType) == 0 || (shapeA->m_collisionFlags & shapeB->m_collisionType) == 0)
			{
				continue;
			}
			const SlCollisionAlgorithm* const algorithm = m_pAlgorithmTable->m_table[shapeB->m_shapeType + shapeA->m_shapeType * 8];
			if (algorithm == 0)
			{
				continue;
			}
			data.m_info.m_pObjectA = a;
			data.m_info.m_pObjectB = b;
			data.m_info.m_pShapeA = shapeA;
			data.m_info.m_pShapeB = shapeB;
			data.m_info.m_idA = pairs[i].m_idA;
			data.m_info.m_idB = pairs[i].m_idB;
			algorithm->ProcessCollision(data);
		}

		m_pSAP->Lock();
		for (unsigned int i = 0; i < m_dynamicObjects.m_count; ++i)
		{
			SlCollisionObjectBase* const object = m_dynamicObjects.m_pData[i];
			if ((object->m_stateFlags & SlCollisionObjectBase::kState_Active) != 0)
			{
				object->UserCollisionDetect();
			}
		}
		m_pSAP->Unlock();
	}
	if (m_pUpdateListener != 0)
	{
		m_pUpdateListener->OnWorldUpdate(detect);
	}
	m_pResultPairManager->UpdateResults();
	m_mutex.Unlock();
}

// both lock hooks carry out the changes that waited
void SlCollisionWorld::OnLock()
{
	UpdateDeferredAddRemoval();
}

void SlCollisionWorld::OnUnlock()
{
	UpdateDeferredAddRemoval();
}

void SlCollisionWorld::UpdateDeferredAddRemoval()
{
	m_deferredMutex.Lock();
	for (SlCollisionDeferredAddRemoval* entry = m_deferred.m_pData; entry != m_deferred.m_pData + m_deferred.m_count; ++entry)
	{
		if (entry->m_add != 0)
		{
			Add(static_cast<SlCollisionObjectBase*>(entry->m_pObject));
		}
		else
		{
			Remove(static_cast<SlCollisionObjectBase*>(entry->m_pObject));
		}
	}
	m_deferred.m_count = 0;
	m_deferredMutex.Unlock();
}

// Add / Remove: while the sweep and prune is locked the change waits (1 add, 0 remove); otherwise
// the object joins the objects (and the moving ones when it moves, state bit 0x20), learns its
// world, is told it was added and enters the sweep and prune (as active as it is). Removal does the
// reverse and drops the object's results.

void SlCollisionWorld::Add(SlCollisionObjectBase* object)
{
	if (object == 0)
	{
		return;
	}
	if (m_pSAP != 0 && InterlockedExchangeAdd(&m_pSAP->m_lock, 0) != 0)
	{
		AddDeferredAddRemoval(object, 1);
		return;
	}
	m_mutex.Lock();
	m_objects.Append(object);
	if ((object->m_stateFlags & 0x20) != 0)
	{
		m_dynamicObjects.Append(object);
	}
	object->m_pWorld = this;
	m_mutex.Unlock();
	object->OnAddToWorld();
	m_mutex.Lock();
	object->UpdateSAPVisibility(object->m_stateFlags & SlCollisionObjectBase::kState_Active);
	m_mutex.Unlock();
}

void SlCollisionWorld::Remove(SlCollisionObjectBase* object)
{
	if (object == 0)
	{
		return;
	}
	if (m_pSAP != 0 && InterlockedExchangeAdd(&m_pSAP->m_lock, 0) != 0)
	{
		AddDeferredAddRemoval(object, 0);
		return;
	}
	m_mutex.Lock();
	m_objects.Remove(object);
	m_dynamicObjects.Remove(object);
	object->UpdateSAPVisibility(0);
	m_mutex.Unlock();
	object->OnRemoveFromWorld();
	m_mutex.Lock();
	object->m_pWorld = 0;
	if ((object->m_typeFlags & SlSAPObject::kType_CollisionObject) != 0)
	{
		m_pResultPairManager->RemoveResult(static_cast<SlCollisionObject*>(object));
	}
	m_mutex.Unlock();
}

// The array helpers: unordered removal (the last element takes the slot; the removed one is
// returned), and the waiting changes (sorted by object; a second change of the same object
// replaces the first).

void SlDeferredArray_InsertAt(SlCoreArray<SlCollisionDeferredAddRemoval>& list, unsigned int index, SlSAPObject* const& object)
{
	if (list.m_capacity == 0)
	{
		list.Reserve(0x10);
	}
	else if (list.m_count >= list.m_capacity)
	{
		list.Reserve(list.m_capacity * 2);
	}
	for (unsigned int i = list.m_count; i > index; --i)
	{
		list.m_pData[i] = list.m_pData[i - 1];
	}
	list.m_pData[index].m_pObject = object;
	++list.m_count;
}

int SlDeferredArray_Set(SlCoreArray<SlCollisionDeferredAddRemoval>& list, SlSAPObject* const& object, const unsigned int& add)
{
	SlCollisionDeferredAddRemoval* const entries = list.m_pData;
	const unsigned int key = reinterpret_cast<unsigned int>(object);
	unsigned int low = 0;
	unsigned int high = list.m_count;
	unsigned int middle = list.m_count >> 1;
	while (low < high)
	{
		const unsigned int found = reinterpret_cast<unsigned int>(entries[middle].m_pObject);
		if (found < key)
		{
			low = middle + 1;
		}
		else if (found <= key)
		{
			break;
		}
		else
		{
			high = middle;
		}
		middle = (low + high) >> 1;
	}
	if (middle < list.m_count && entries[middle].m_pObject == object)
	{
		entries[middle].m_add = add;
		return 0;
	}
	SlDeferredArray_InsertAt(list, middle, object);
	list.m_pData[middle].m_add = add;
	return 1;
}

// an add (1) or removal (0) recorded for the next update, under the deferred list's lock
int SlCollisionWorld::AddDeferredAddRemoval(SlSAPObject* object, unsigned int add)
{
	m_deferredMutex.Lock();
	const int added = SlDeferredArray_Set(m_deferred, object, add);
	m_deferredMutex.Unlock();
	return added;
}

// a value added at the end of the array (the free ids: an object's unique id given back). Wii U
// SlCollisionWorld::RemoveUniqueID 02EAC7B0 has it inline.
template <typename T>
void SlCoreArray<T>::PushBack(const T& value)
{
	if (m_capacity == 0)
	{
		Reserve(0x20);
	}
	else if (m_count >= m_capacity)
	{
		Reserve(m_capacity * 2);
	}
	m_pData[m_count] = value;
	++m_count;
}
template void SlCoreArray<unsigned int>::PushBack(const unsigned int& value);
