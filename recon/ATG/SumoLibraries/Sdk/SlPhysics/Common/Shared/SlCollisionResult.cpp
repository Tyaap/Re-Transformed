// The result pair manager is a pair manager whose pairs each own a result (the points between the
// two objects) by index; the indices of results that ended are kept for reuse. Adding a result for
// two objects finds or adds their pair and gives it a result (its points emptied, room for four);
// the objects' listeners are told. Updating refreshes every result's points and ends the pairs
// whose results have none left; removing an object ends every pair it is in.
//
// The result array helpers' names are descriptive (the
// out-of-line copies of SlCoreArray<SlCollisionResult>'s members).
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/SlCollisionListener.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlCollisionWorldClasses.h"
#include "SlPhysicsArray.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>

#include "SlCollisionGlobalsClass.h"
#include "SlPhysics/Common/Shared/SlPhysicsManager.h"

// the shared (-1, -1, -1, -1) vector the reversed normal is multiplied by
extern const SlSimdMath::SlVector4 g_SlVector4_NegativeOne(-1.0f, -1.0f, -1.0f, -1.0f);

// the point of the same material nearest the local point within the merge distance; else a new one
// at the end (the array starting at 32 and doubling)
SlCollisionPoint* SlCollisionResult::GetInsertPoint(const unsigned int* material, const SlSimdMath::SlVector4& localA, unsigned int& isNew)
{
	float nearest = g_CollisionGlobals.m_mergeDistance * g_CollisionGlobals.m_mergeDistance;
	int best = -1;
	for (int i = 0; i < static_cast<int>(m_points.m_count); ++i)
	{
		const SlCollisionPoint& point = m_points[i];
		if (point.m_invalid != 0)
		{
			continue;
		}
		const float distance = SlSimdMath::LengthSq3(SlSimdMath::SlVec(point.m_localA) - SlSimdMath::SlVec(localA)).X();
		if (distance < nearest && point.m_material[0] == material[0] && point.m_material[1] == material[1])
		{
			nearest = distance;
			best = i;
		}
	}
	if (best != -1)
	{
		isNew = 0;
		return &m_points[best];
	}
	isNew = 1;
	return &m_points[m_points.Add()];
}

// the contact (turned round when the object is the result's first) taken into the two objects'
// shape spaces, merged into a point or made a new one; both listeners told
SlCollisionPoint* SlCollisionResult::AddNewPoint(SlCollisionObject* object, SlCollisionPointContact& contact)
{
	if (object == m_pObjectA)
	{
		const SlSimdMath::SlVec b(contact.m_pointB);
		contact.m_pointB = contact.m_pointA;
		b.Store(contact.m_pointA);
		(SlSimdMath::SlVec(contact.m_normal) * SlSimdMath::SlVec(g_SlVector4_NegativeOne)).Store(contact.m_normal);
	}
	SlSimdMath::InverseTransformPoint(contact.m_pointA, m_pObjectA->m_shapeTransform).Store(contact.m_pointA);
	SlSimdMath::InverseTransformPoint(contact.m_pointB, m_pObjectB->m_shapeTransform).Store(contact.m_pointB);
	unsigned int isNew = 0;
	SlCollisionPoint* const point = GetInsertPoint(contact.m_material, contact.m_pointA, isNew);
	if (point != 0)
	{
		point->AddNewPoint(m_pObjectA, m_pObjectB, contact, isNew);
		if (m_pObjectA->m_pListener != 0)
		{
			m_pObjectA->m_pListener->OnAddPoint(point);
		}
		if (m_pObjectB->m_pListener != 0)
		{
			m_pObjectB->m_pListener->OnAddPoint(point);
		}
	}
	return point;
}

// every point brought up to date; a point is dropped (the last taking its place) when both objects
// are frozen, when it was marked invalid, or once it has aged and its objects have parted (its depth
// or its drift beyond the merge distance)
void SlCollisionResult::RefreshPoints()
{
	unsigned int frozen = 0;
	if ((m_pObjectA->m_stateFlags & SlCollisionObjectBase::kState_Frozen) == SlCollisionObjectBase::kState_Frozen || (m_pObjectA->m_stateFlags & 2) != 0)
	{
		++frozen;
	}
	if ((m_pObjectB->m_stateFlags & SlCollisionObjectBase::kState_Frozen) == SlCollisionObjectBase::kState_Frozen || (m_pObjectB->m_stateFlags & 2) != 0)
	{
		++frozen;
	}
	const bool bothFrozen = frozen >= 2;
	unsigned int index = 0;
	while (index < m_points.m_count)
	{
		SlCollisionPoint& point = m_points[index];
		bool drop = bothFrozen;
		if (!drop && point.m_age > 0.0f)
		{
			if (point.m_invalid != 0)
			{
				drop = true;
			}
			else
			{
				point.UpdatePoint(0, 0);
				const float depth = SlFabsf(point.m_depth);
				const float limit = g_CollisionGlobals.m_mergeDistance;
				if (limit < depth)
				{
					drop = true;
				}
				else
				{
					using namespace SlSimdMath;
					const SlVec offset = SlVec(point.m_worldA) - (SlVec(point.m_worldB) - SlVec::Splat(point.m_depth) * SlVec(point.m_normal));
					drop = limit * limit < LengthSq3(offset).X();
				}
			}
		}
		if (!drop)
		{
			++index;
			continue;
		}
		const SlCollisionPoint dropped(point);
		point = m_points[m_points.m_count - 1];
		m_points[m_points.m_count - 1] = dropped;
		--m_points.m_count;
	}
}

void SlCollisionResultArray_Free(SlCoreArray<SlCollisionResult >* results)
{
	SlPhysicsAllocator::DestructArray(results->m_pData, results->m_capacity);
	results->m_count = 0;
	results->m_capacity = 0;
	results->m_pData = 0;
}

void SlCollisionResultArray_Reserve(SlCoreArray<SlCollisionResult >* results, unsigned int capacity)
{
	results->Reserve(capacity);
}

SlCollisionResultPairManager::~SlCollisionResultPairManager()
{
}

// every pair the object is in ends (its result's id freed first); a removed pair's place takes the
// last pair, so the same index is looked at again
void SlCollisionResultPairManager::RemoveResult(SlCollisionObject* object)
{
	unsigned int index = 0;
	while (index < m_numPairs)
	{
		const SlCollisionPair& pair = m_pPairs[index];
		if (pair.m_pObjectA == object || pair.m_pObjectB == object)
		{
			if (pair.m_resultIndex != -1)
			{
				m_freeResultIds.PushBack(pair.m_resultIndex);
			}
			RemovePair(pair.m_idA, pair.m_idB);
		}
		else
		{
			++index;
		}
	}
}

SlCollisionResult* SlCollisionResultPairManager::AddResult(const SlCollisionResultInfo& info)
{
	SlCollisionPair* const pair = AddCollisionPair(info.m_pObjectA->m_uniqueID, info.m_pObjectB->m_uniqueID, info.m_pObjectA, info.m_pObjectB);
	if (pair->m_resultIndex == -1)
	{
		unsigned int id;
		if (m_freeResultIds.m_count != 0)
		{
			--m_freeResultIds.m_count;
			id = m_freeResultIds.m_pData[m_freeResultIds.m_count];
		}
		else
		{
			id = m_results.Add();
		}
		pair->m_resultIndex = static_cast<int>(id);
		SlCollisionResult& result = m_results[id];
		result.m_points.m_count = 0;
		result.m_points.Reserve(4);
		result.m_pObjectA = info.m_pObjectA;
		result.m_pObjectB = info.m_pObjectB;
	}
	SlCollisionResult* const result = &m_results[pair->m_resultIndex];
	if (info.m_pObjectA != 0 && info.m_pObjectA->m_pListener != 0)
	{
		info.m_pObjectA->m_pListener->OnAddResult(info);
	}
	if (info.m_pObjectB != 0 && info.m_pObjectB->m_pListener != 0)
	{
		info.m_pObjectB->m_pListener->OnAddResult(info);
	}
	return result;
}

// every result's points refreshed; a pair whose result has no points left ends (its id freed)
void SlCollisionResultPairManager::UpdateResults()
{
	unsigned int index = 0;
	while (index < m_numPairs)
	{
		const SlCollisionPair& pair = m_pPairs[index];
		SlCollisionResult& result = m_results[pair.m_resultIndex];
		result.RefreshPoints();
		if (m_results[pair.m_resultIndex].m_points.m_count == 0)
		{
			m_freeResultIds.PushBack(pair.m_resultIndex);
			RemovePair(pair.m_idA, pair.m_idB);
		}
		else
		{
			++index;
		}
	}
}

// room for the capacity in the free ids, the results and the pairs
void SlCollisionResultPairManager::GrowTo(unsigned int capacity)
{
	m_freeResultIds.Reserve(capacity);
	SlCollisionResultArray_Reserve(&m_results, capacity);
	SlCollisionPairManager::GrowTo(capacity);
}

void SlCollisionResultPairManager::Empty()
{
	m_freeResultIds.m_count = 0;
	m_results.m_count = 0;
	SlCollisionPairManager::Empty();
}
