// The sweep and prune broad phase: three sorted axes of endpoints {handle (bit 31 set for a
// maximum), value}, the boxes (each endpoint's index on every axis and the object), the free
// handles, and the pair-add interface (told when a pair starts and stops overlapping). While
// batching, new boxes wait in a deferred list and removals are deferred too. Everything runs under
// the global broad phase lock. Moving an endpoint past another updates the overlap of
// their boxes (checked on the two other axes by endpoint index).
// The endpoint moves are written as the equivalent sequence of slot inserts and removals. The box
// array helpers' names are descriptive (the original's SlCoreArray<SAPBox> members).
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include <algorithm>
#include <new>
#include <string.h>

#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

SlMutex g_SlCollisionSweepAndPrune_Lock;                           // 0x00EBEED4

void SAPBoxArray_GrowTo(SlCoreArray<SAPBox >* boxes, unsigned int capacity);
unsigned int SAPBoxArray_Add(SlCoreArray<SAPBox >* boxes, const SAPBox& box);

namespace
{
	// a deferred box's endpoint while the batch is merged in (sorted by value)
	struct AddHolder
	{
		float m_value;
		unsigned short m_handle;
		unsigned char m_isMax;
		unsigned char m_pad;

		bool operator<(const AddHolder& other) const
		{
			return m_value < other.m_value;
		}
	};

	const unsigned int kMaxBit = SAPEndPoint::kMaximum;
}

// The pair-add interface: a pair of two different objects goes to (or leaves) its pair manager

void SlCollisionSAPPairAddInterface::AddPair(unsigned short idA, unsigned short idB, SlSAPObject* objectA, SlSAPObject* objectB)
{
	if (objectA != objectB)
	{
		m_pPairManager->AddCollisionPair(idA, idB, objectA, objectB);
	}
}

void SlCollisionSAPPairAddInterface::RemovePair(unsigned short idA, unsigned short idB, SlSAPObject* objectA, SlSAPObject* objectB)
{
	if (objectA != objectB)
	{
		m_pPairManager->RemovePair(idA, idB);
	}
}

// every endpoint freed and the array emptied
void SAPEndPointArray::DeleteAll()
{
	m_capacity = 0;
	m_count = 0;
	if (m_pData != 0)
	{
		SlPhysicsAllocator::ms_pFreeFunc(m_pData);
	}
	m_pData = 0;
}

// folded on PC with DeleteAll (0x004338D0: the sweep and prune's __vec_delete of its axes calls it)
SAPEndPointArray::~SAPEndPointArray()
{
	DeleteAll();
}

void SAPEndPointArray::GrowTo(unsigned int capacity)
{
	const SlMutexLock lock(g_SlCollisionSweepAndPrune_Lock);
	if (m_capacity < capacity)
	{
		SAPEndPoint* const data = static_cast<SAPEndPoint*>(SlPhysicsAllocator::ms_pAllocateFunc(capacity * sizeof(SAPEndPoint), 0x10));
		memcpy(data, m_pData, m_capacity * sizeof(SAPEndPoint));
		if (m_pData != 0)
		{
			SlPhysicsAllocator::ms_pFreeFunc(m_pData);
		}
		m_pData = data;
		m_capacity = capacity;
	}
}

// an endpoint that grew moves up past smaller ones: a maximum passing a minimum starts an overlap
// (when the others agree), a minimum passing a maximum ends one
void SAPEndPointArray::SortUp(unsigned int position, SlCollisionSweepAndPrune& sap, ::eSlSAPAxis index, SlCollisionSAPPairAddInterface* pairs)
{
	if (m_count != 0 && m_count - 1 <= position)
	{
		return;
	}
	for (SAPEndPoint* e = m_pData + position; e[0].m_value > e[1].m_value || (e[1].m_value == e[0].m_value && (e[0].m_word & kMaxBit) != 0);)
	{
		const unsigned int a = e[0].m_word & ~kMaxBit;
		const unsigned int b = e[1].m_word & ~kMaxBit;
		SAPBox& ra = sap.m_boxes[a];
		SAPBox& rb = sap.m_boxes[b];
		if ((e[0].m_word & kMaxBit) == 0)
		{
			if ((e[1].m_word & kMaxBit) == 0)
			{
				--rb.m_min[index];
			}
			else
			{
				pairs->RemovePair(static_cast<unsigned short>(a), static_cast<unsigned short>(b), ra.m_pObject, rb.m_pObject);
				--rb.m_max[index];
			}
			++ra.m_min[index];
		}
		else if ((e[1].m_word & kMaxBit) == 0)
		{
			if (a != b)
			{
				const unsigned int axisA = index == ::eSlSAPAxis_X ? ::eSlSAPAxis_Y : ::eSlSAPAxis_X;
				const unsigned int axisB = index != ::eSlSAPAxis_Z ? ::eSlSAPAxis_Z : ::eSlSAPAxis_Y;
				if (rb.m_min[axisA] <= ra.m_max[axisA] && ra.m_min[axisA] <= rb.m_max[axisA] &&
					rb.m_min[axisB] <= ra.m_max[axisB] && ra.m_min[axisB] <= rb.m_max[axisB])
				{
					pairs->AddPair(static_cast<unsigned short>(a), static_cast<unsigned short>(b), ra.m_pObject, rb.m_pObject);
				}
			}
			--rb.m_min[index];
			++ra.m_max[index];
		}
		else
		{
			--rb.m_max[index];
			++ra.m_max[index];
		}
		std::swap(e[0], e[1]);
		++position;
		if (m_count - 1 <= position)
		{
			return;
		}
		e = m_pData + position;
	}
}

// an endpoint that shrank moves down past larger ones (the mirror of SortUp)
void SAPEndPointArray::SortDown(unsigned int position, SlCollisionSweepAndPrune& sap, ::eSlSAPAxis index, SlCollisionSAPPairAddInterface* pairs)
{
	while (position != 0)
	{
		SAPEndPoint* const e = m_pData + position;
		if (!(e[0].m_value < e[-1].m_value || (e[-1].m_value == e[0].m_value && (e[0].m_word & kMaxBit) == 0)))
		{
			return;
		}
		const unsigned int a = e[0].m_word & ~kMaxBit;
		const unsigned int b = e[-1].m_word & ~kMaxBit;
		SAPBox& ra = sap.m_boxes[a];
		SAPBox& rb = sap.m_boxes[b];
		if ((e[0].m_word & kMaxBit) == 0)
		{
			if ((e[-1].m_word & kMaxBit) == 0)
			{
				++rb.m_min[index];
			}
			else
			{
				if (a != b)
				{
					const unsigned int axisA = index == ::eSlSAPAxis_X ? ::eSlSAPAxis_Y : ::eSlSAPAxis_X;
					const unsigned int axisB = index != ::eSlSAPAxis_Z ? ::eSlSAPAxis_Z : ::eSlSAPAxis_Y;
					if (rb.m_min[axisA] <= ra.m_max[axisA] && ra.m_min[axisA] <= rb.m_max[axisA] &&
						rb.m_min[axisB] <= ra.m_max[axisB] && ra.m_min[axisB] <= rb.m_max[axisB])
					{
						pairs->AddPair(static_cast<unsigned short>(a), static_cast<unsigned short>(b), ra.m_pObject, rb.m_pObject);
					}
				}
				++rb.m_max[index];
			}
			--ra.m_min[index];
		}
		else if ((e[-1].m_word & kMaxBit) == 0)
		{
			pairs->RemovePair(static_cast<unsigned short>(a), static_cast<unsigned short>(b), ra.m_pObject, rb.m_pObject);
			++rb.m_min[index];
			--ra.m_max[index];
		}
		else
		{
			++rb.m_max[index];
			--ra.m_max[index];
		}
		std::swap(e[-1], e[0]);
		--position;
	}
}

// two slots opened for a box's endpoints (the maximum's position counted after the minimum's)
void SAPEndPointArray::InsertTwoSpaces(unsigned int minimum, unsigned int maximum, ::eSlSAPAxis index, SlCollisionSweepAndPrune& sap)
{
	m_count += 2;
	if (m_capacity == 0)
	{
		GrowTo(0x80);
	}
	else if (m_capacity <= m_count)
	{
		GrowTo(m_capacity * 2);
	}
	if (m_count == 2)
	{
		return;
	}
	// from the top down: what lies above the maximum's place moves two up, what lies between one up
	SAPEndPoint* from = m_pData + m_count - 3;
	SAPEndPoint* to = from + 2;
	for (SAPEndPoint* const upper = m_pData + maximum - 1; from >= upper; --from, --to)
	{
		*to = *from;
		{
			const unsigned int word = to->m_word;
			SAPBox& box = sap.m_boxes[word & ~kMaxBit];
			if ((word & kMaxBit) != 0)
			{
				box.m_max[index] += 2;
			}
			else
			{
				box.m_min[index] += 2;
			}
		}
	}
	--to;
	for (SAPEndPoint* const lower = m_pData + minimum; from >= lower; --from, --to)
	{
		*to = *from;
		{
			const unsigned int word = to->m_word;
			SAPBox& box = sap.m_boxes[word & ~kMaxBit];
			if ((word & kMaxBit) != 0)
			{
				++box.m_max[index];
			}
			else
			{
				++box.m_min[index];
			}
		}
	}
}

// slots opened at the sorted final positions
void SAPEndPointArray::InsertManySpaces(int count, const unsigned int* positions, ::eSlSAPAxis index, SlCollisionSweepAndPrune& sap)
{
	m_count += count;
	if (m_capacity == 0)
	{
		GrowTo(0x80);
	}
	else if (m_capacity <= m_count)
	{
		GrowTo(m_capacity * 2);
	}
	// from the top down: an endpoint moves up by the number of slots opened below its new place
	for (unsigned int i = m_count - count - 1; i >= positions[0]; --i)
	{
		while (count > 0 && i == positions[count - 1] - count)
		{
			--count;
		}
		m_pData[i + count] = m_pData[i];
		{
			const unsigned int word = m_pData[i + count].m_word;
			SAPBox& box = sap.m_boxes[word & ~kMaxBit];
			if ((word & kMaxBit) != 0)
			{
				box.m_max[index] += count;
			}
			else
			{
				box.m_min[index] += count;
			}
		}
	}
}

// a box's two slots closed
void SAPEndPointArray::RemoveTwoPoints(unsigned int minimum, unsigned int maximum, ::eSlSAPAxis index, SlCollisionSweepAndPrune& sap)
{
	m_count -= 2;
	if (m_count == 0)
	{
		return;
	}
	// what lay between the two moves one down, what lay above the maximum two down
	SAPEndPoint* to = m_pData + minimum;
	SAPEndPoint* from = to + 1;
	for (SAPEndPoint* const upper = m_pData + maximum - 1; to < upper; ++to, ++from)
	{
		*to = *from;
		{
			const unsigned int word = to->m_word;
			SAPBox& box = sap.m_boxes[word & ~kMaxBit];
			if ((word & kMaxBit) != 0)
			{
				--box.m_max[index];
			}
			else
			{
				--box.m_min[index];
			}
		}
	}
	++from;
	for (SAPEndPoint* const end = m_pData + m_count; to < end; ++to, ++from)
	{
		*to = *from;
		{
			const unsigned int word = to->m_word;
			SAPBox& box = sap.m_boxes[word & ~kMaxBit];
			if ((word & kMaxBit) != 0)
			{
				box.m_max[index] -= 2;
			}
			else
			{
				box.m_min[index] -= 2;
			}
		}
	}
}

// the slots at the sorted positions closed
void SAPEndPointArray::RemoveManyPoints(int count, const unsigned int* positions, ::eSlSAPAxis index, SlCollisionSweepAndPrune& sap)
{
	m_count -= count;
	if (m_count == 0)
	{
		return;
	}
	// from the first closed slot up: an endpoint moves down by the number of slots closed below it
	int removed = 1;
	for (unsigned int i = positions[0]; i < m_count; ++i)
	{
		while (removed < count && i == positions[removed] - removed)
		{
			++removed;
		}
		m_pData[i] = m_pData[i + removed];
		{
			const unsigned int word = m_pData[i].m_word;
			SAPBox& box = sap.m_boxes[word & ~kMaxBit];
			if ((word & kMaxBit) != 0)
			{
				box.m_max[index] -= removed;
			}
			else
			{
				box.m_min[index] -= removed;
			}
		}
	}
}

void SAPEndPointArray::AddOverlapsBelow(::eSlSAPAxis index, unsigned int handle, unsigned int last, SlCollisionSweepAndPrune& sap, SlCollisionSAPPairAddInterface* pairs)
{
	const SAPBox& box = sap.m_boxes[handle];
	const SAPEndPoint* const end = &m_pData[last];
	for (const SAPEndPoint* point = m_pData; point <= end; ++point)
	{
		const unsigned int word = point->m_word;
		if ((word & kMaxBit) == 0)
		{
			const SAPBox& other = sap.m_boxes[word & ~kMaxBit];
			if (box.m_min[index] < other.m_max[index])
			{
				const unsigned int axisA = index == ::eSlSAPAxis_X ? ::eSlSAPAxis_Y : ::eSlSAPAxis_X;
				const unsigned int axisB = index != ::eSlSAPAxis_Z ? ::eSlSAPAxis_Z : ::eSlSAPAxis_Y;
				if (other.m_min[axisA] <= box.m_max[axisA] && box.m_min[axisA] <= other.m_max[axisA] &&
					other.m_min[axisB] <= box.m_max[axisB] && box.m_min[axisB] <= other.m_max[axisB])
				{
					pairs->AddPair(static_cast<unsigned short>(word & ~kMaxBit), static_cast<unsigned short>(handle), other.m_pObject, box.m_pObject);
				}
			}
		}
	}
}

void SAPEndPointArray::AddOverlapsAbove(::eSlSAPAxis index, unsigned int handle, unsigned int first, SlCollisionSweepAndPrune& sap, SlCollisionSAPPairAddInterface* pairs)
{
	const SAPBox& box = sap.m_boxes[handle];
	const SAPEndPoint* const end = &m_pData[m_count];
	for (const SAPEndPoint* point = &m_pData[first]; point < end; ++point)
	{
		const unsigned int word = point->m_word;
		if ((word & kMaxBit) != 0)
		{
			const SAPBox& other = sap.m_boxes[word & ~kMaxBit];
			if (other.m_min[index] < box.m_max[index])
			{
				const unsigned int axisA = index == ::eSlSAPAxis_X ? ::eSlSAPAxis_Y : ::eSlSAPAxis_X;
				const unsigned int axisB = index != ::eSlSAPAxis_Z ? ::eSlSAPAxis_Z : ::eSlSAPAxis_Y;
				if (other.m_min[axisA] <= box.m_max[axisA] && box.m_min[axisA] <= other.m_max[axisA] &&
					other.m_min[axisB] <= box.m_max[axisB] && box.m_min[axisB] <= other.m_max[axisB])
				{
					pairs->AddPair(static_cast<unsigned short>(word & ~kMaxBit), static_cast<unsigned short>(handle), other.m_pObject, box.m_pObject);
				}
			}
		}
	}
}

void SAPEndPointArray::RemoveOverlapsBelow(::eSlSAPAxis index, unsigned int handle, unsigned int last, SlCollisionSweepAndPrune& sap, SlCollisionSAPPairAddInterface* pairs)
{
	const SAPBox& box = sap.m_boxes[handle];
	const SAPEndPoint* const end = &m_pData[last];
	for (const SAPEndPoint* point = m_pData; point <= end; ++point)
	{
		const unsigned int word = point->m_word;
		if ((word & kMaxBit) == 0)
		{
			const SAPBox& other = sap.m_boxes[word & ~kMaxBit];
			if (box.m_min[index] < other.m_max[index])
			{
				const unsigned int axisA = index == ::eSlSAPAxis_X ? ::eSlSAPAxis_Y : ::eSlSAPAxis_X;
				const unsigned int axisB = index != ::eSlSAPAxis_Z ? ::eSlSAPAxis_Z : ::eSlSAPAxis_Y;
				if (other.m_min[axisA] <= box.m_max[axisA] && box.m_min[axisA] <= other.m_max[axisA] &&
					other.m_min[axisB] <= box.m_max[axisB] && box.m_min[axisB] <= other.m_max[axisB])
				{
					pairs->RemovePair(static_cast<unsigned short>(word & ~kMaxBit), static_cast<unsigned short>(handle), other.m_pObject, box.m_pObject);
				}
			}
		}
	}
}

void SAPEndPointArray::RemoveOverlapsAbove(::eSlSAPAxis index, unsigned int handle, unsigned int first, SlCollisionSweepAndPrune& sap, SlCollisionSAPPairAddInterface* pairs)
{
	const SAPBox& box = sap.m_boxes[handle];
	const SAPEndPoint* const end = &m_pData[m_count];
	for (const SAPEndPoint* point = &m_pData[first]; point < end; ++point)
	{
		const unsigned int word = point->m_word;
		if ((word & kMaxBit) != 0)
		{
			const SAPBox& other = sap.m_boxes[word & ~kMaxBit];
			if (other.m_min[index] < box.m_max[index])
			{
				const unsigned int axisA = index == ::eSlSAPAxis_X ? ::eSlSAPAxis_Y : ::eSlSAPAxis_X;
				const unsigned int axisB = index != ::eSlSAPAxis_Z ? ::eSlSAPAxis_Z : ::eSlSAPAxis_Y;
				if (other.m_min[axisA] <= box.m_max[axisA] && box.m_min[axisA] <= other.m_max[axisA] &&
					other.m_min[axisB] <= box.m_max[axisB] && box.m_min[axisB] <= other.m_max[axisB])
				{
					pairs->RemovePair(static_cast<unsigned short>(word & ~kMaxBit), static_cast<unsigned short>(handle), other.m_pObject, box.m_pObject);
				}
			}
		}
	}
}

namespace
{
	// endpoints [from + count .. to] moved down by count / [from .. to - count] up by count, their boxes
	// told their new indices
	// kept: a function of the original's anonymous namespace.
	void ShuffleDown(unsigned int from, unsigned int to, SAPEndPoint* endpoints, int count, ::eSlSAPAxis index, SlCollisionSweepAndPrune& sap)
	{
		for (unsigned int i = from; i <= to - count; ++i)
		{
			endpoints[i].m_value = endpoints[i + count].m_value;
			endpoints[i].m_word = endpoints[i + count].m_word;
			{
				const unsigned int word = endpoints[i].m_word;
				SAPBox& box = sap.m_boxes[word & ~kMaxBit];
				if ((word & kMaxBit) != 0)
				{
					box.m_max[index] = i;
				}
				else
				{
					box.m_min[index] = i;
				}
			}
		}
	}

	void ShuffleUp(unsigned int to, unsigned int from, SAPEndPoint* endpoints, int count, ::eSlSAPAxis index, SlCollisionSweepAndPrune& sap)
	{
		for (unsigned int i = to; i >= from + count; --i)
		{
			endpoints[i].m_value = endpoints[i - count].m_value;
			endpoints[i].m_word = endpoints[i - count].m_word;
			{
				const unsigned int word = endpoints[i].m_word;
				SAPBox& box = sap.m_boxes[word & ~kMaxBit];
				if ((word & kMaxBit) != 0)
				{
					box.m_max[index] = i;
				}
				else
				{
					box.m_min[index] = i;
				}
			}
		}
	}
}

// a box's two endpoints taken from their old slots and slots opened at the new ones (the caller
// then writes them)
void SAPEndPointArray::ShuffleSpaces(unsigned int oldMinimum, unsigned int oldMaximum, unsigned int newMinimum, unsigned int newMaximum, ::eSlSAPAxis index, SlCollisionSweepAndPrune& sap)
{
	if (newMinimum > oldMinimum)
	{
		if (newMinimum >= oldMaximum)
		{
			if (oldMaximum > oldMinimum + 1)
			{
				ShuffleDown(oldMinimum, oldMaximum, m_pData, 1, index, sap);
				ShuffleDown(oldMaximum - 1, newMinimum + 1, m_pData, 2, index, sap);
			}
			else
			{
				ShuffleDown(oldMinimum, newMinimum + 1, m_pData, 2, index, sap);
			}
			ShuffleDown(newMinimum + 1, newMaximum, m_pData, 1, index, sap);
		}
		else if (newMaximum > oldMaximum)
		{
			ShuffleDown(oldMinimum, newMinimum, m_pData, 1, index, sap);
			ShuffleDown(oldMaximum, newMaximum, m_pData, 1, index, sap);
		}
		else
		{
			ShuffleDown(oldMinimum, newMinimum, m_pData, 1, index, sap);
			ShuffleUp(oldMaximum, newMaximum, m_pData, 1, index, sap);
		}
	}
	else if (oldMinimum >= newMaximum)
	{
		if (oldMaximum > oldMinimum + 1)
		{
			ShuffleUp(oldMaximum, oldMinimum, m_pData, 1, index, sap);
			ShuffleUp(oldMinimum + 1, newMaximum - 1, m_pData, 2, index, sap);
		}
		else
		{
			ShuffleUp(oldMaximum, newMaximum - 1, m_pData, 2, index, sap);
		}
		ShuffleUp(newMaximum - 1, newMinimum, m_pData, 1, index, sap);
	}
	else if (oldMaximum > newMaximum)
	{
		ShuffleUp(oldMinimum, newMinimum, m_pData, 1, index, sap);
		ShuffleUp(oldMaximum, newMaximum, m_pData, 1, index, sap);
	}
	else
	{
		ShuffleUp(oldMinimum, newMinimum, m_pData, 1, index, sap);
		ShuffleDown(oldMaximum, newMaximum, m_pData, 1, index, sap);
	}
}

// room for 0x400 boxes, 0x100 free handles, 0x400 pairs and 0x800 endpoints per axis; the pairs go
// to the given pair-add interface (else the sweep and prune's own), whose pair manager is this one's
SlCollisionSweepAndPrune::SlCollisionSweepAndPrune(SlCollisionSAPPairAddInterface* pairAdd)
{
	SAPBoxArray_GrowTo(&m_boxes, 0x400);
	m_freeHandles.Reserve(0x100);
	m_pairs.GrowTo(0x400);
	for (unsigned int axis = 0; axis < 3; ++axis)
	{
		m_axes[axis].GrowTo(0x800);
	}
	m_pPairAdd = &m_defaultPairAdd;
	if (pairAdd != 0)
	{
		m_pPairAdd = pairAdd;
	}
	m_pPairAdd->m_pPairManager = &m_pairs;
	m_numDeferredRemovals = 0;
	m_numDeferredAdds = 0;
	m_batching = 0;
}

SlCollisionSweepAndPrune::~SlCollisionSweepAndPrune()
{
	m_pPairAdd = 0;
}

// a new box: a deferred removal's handle reused when there is one (SwapObject), else a free handle
// or a new box; placed at once, or added to the deferred batch
unsigned short SlCollisionSweepAndPrune::AddObject(const SlAABB_CE* aabb, SlSAPObject* object)
{
	const SlMutexLock lock(g_SlCollisionSweepAndPrune_Lock);
	if (m_numDeferredRemovals != 0)
	{
		if (aabb != 0)
		{
			return SwapObject(aabb, object);
		}
		const SlAABB_CE empty = SlAABB_CE(SlSimdMath::SlVec(g_SlVector4_Zero), SlSimdMath::SlVec(g_SlVector4_Zero));
		return SwapObject(&empty, object);
	}
	unsigned int handle = 0xFFFF;
	if (m_freeHandles.m_count != 0)
	{
		--m_freeHandles.m_count;
		handle = static_cast<unsigned short>(m_freeHandles.m_pData[m_freeHandles.m_count]);
	}
	if (handle == 0xFFFF)
	{
		const SAPBox blank = { { 0, 0, 0 },{ 0, 0, 0 }, 0 };
		handle = SAPBoxArray_Add(&m_boxes, blank) & 0xFFFF;
	}
	m_boxes[handle].m_pObject = object;
	if (m_batching == 0)
	{
		if (aabb != 0)
		{
			InsertObject(aabb, static_cast<unsigned short>(handle));
		}
		else
		{
			const SlAABB_CE empty = SlAABB_CE(SlSimdMath::SlVec(g_SlVector4_Zero), SlSimdMath::SlVec(g_SlVector4_Zero));
			InsertObject(&empty, static_cast<unsigned short>(handle));
		}
	}
	else
	{
		SlSimdMath::SlVector4 minimum;
		SlSimdMath::SlVector4 maximum;
		if (aabb != 0)
		{
			const SlSimdMath::SlVec centre(aabb->m_centre);
			minimum = centre - SlSimdMath::SlVec(aabb->m_extent);
			maximum = centre + SlSimdMath::SlVec(aabb->m_extent);
		}
		else
		{
			minimum = SlSimdMath::SlVec(g_SlVector4_Zero2);
			maximum = SlSimdMath::SlVec(g_SlVector4_Zero2);
		}
		for (int i = 0; i < 3; ++i)
		{
			m_deferredMin[m_numDeferredAdds][i] = minimum[i];
			m_deferredMax[m_numDeferredAdds][i] = maximum[i];
		}
		m_deferredHandles[m_numDeferredAdds] = static_cast<unsigned short>(handle);
		++m_numDeferredAdds;
	}
	return static_cast<unsigned short>(handle);
}

// the last deferred removal's handle taken over by a new object: its old pairs end, its endpoints
// move to the new bounds and its new pairs start
unsigned short SlCollisionSweepAndPrune::SwapObject(const SlAABB_CE* aabb, SlSAPObject* object)
{
	const SlMutexLock lock(g_SlCollisionSweepAndPrune_Lock);
	--m_numDeferredRemovals;
	const unsigned int handle = m_deferredRemovals[m_numDeferredRemovals];
	{
		const SAPBox& box = m_boxes[handle];
		if (m_axes[0].m_count - box.m_min[0] < box.m_max[0])
		{
			m_axes[0].RemoveOverlapsAbove(::kSAPAxis_X, handle, box.m_min[0] + 1, *this, m_pPairAdd);
		}
		else
		{
			m_axes[0].RemoveOverlapsBelow(::kSAPAxis_X, handle, box.m_max[0] - 1, *this, m_pPairAdd);
		}
	}
	m_boxes[handle].m_pObject = object;
	float minimum[3];
	float maximum[3];
	{
		const SlSimdMath::SlVec centre(aabb->m_centre);
		const SlSimdMath::SlVec extent(aabb->m_extent);
		SlSimdMath::SlVector4 low;
		SlSimdMath::SlVector4 high;
		(centre - extent).Store(low);
		(centre + extent).Store(high);
		for (int i = 0; i < 3; ++i)
		{
			minimum[i] = low[i];
			maximum[i] = high[i];
		}
	}
	for (unsigned int index = 0; index < 3; ++index)
	{
		SAPEndPointArray& axis = m_axes[index];
		SAPBox& box = m_boxes[handle];
		const unsigned int oldMin = box.m_min[index];
		const unsigned int oldMax = box.m_max[index];
		unsigned int low = axis.FindIndex(minimum[index]);
		unsigned int high = axis.FindIndex(maximum[index]);
		while (low != 0 && axis.m_pData[low - 1].m_value == minimum[index])
		{
			--low;
		}
		while (static_cast<int>(high) < static_cast<int>(axis.m_count) - 1 && axis.m_pData[high + 1].m_value == maximum[index])
		{
			++high;
		}
		if (oldMin < low)
		{
			--low;
			--high;
		}
		else if (oldMin < high)
		{
			--high;
		}
		if (oldMax <= low)
		{
			--low;
			--high;
		}
		else if (oldMax <= high)
		{
			--high;
		}
		++high;
		axis.ShuffleSpaces(oldMin, oldMax, low, high, static_cast<::eSlSAPAxis>(index), *this);
		axis.m_pData[low].m_value = minimum[index];
		axis.m_pData[low].m_word = handle;
		axis.m_pData[high].m_value = maximum[index];
		axis.m_pData[high].m_word = handle | kMaxBit;
		box.m_min[index] = low;
		box.m_max[index] = high;
		if (index == ::eSlSAPAxis_Z)
		{
			if (axis.m_count - low < high)
			{
				axis.AddOverlapsAbove(static_cast<::eSlSAPAxis>(index), handle, low + 1, *this, m_pPairAdd);
			}
			else
			{
				axis.AddOverlapsBelow(static_cast<::eSlSAPAxis>(index), handle, high, *this, m_pPairAdd);
			}
		}
	}
	return static_cast<unsigned short>(handle);
}

// a box's endpoints placed on every axis (after equal values), then its pairs found
void SlCollisionSweepAndPrune::InsertObject(const SlAABB_CE* aabb, unsigned short handle)
{
	const SlMutexLock lock(g_SlCollisionSweepAndPrune_Lock);
	float minimum[3];
	float maximum[3];
	{
		const SlSimdMath::SlVec centre(aabb->m_centre);
		const SlSimdMath::SlVec extent(aabb->m_extent);
		SlSimdMath::SlVector4 low;
		SlSimdMath::SlVector4 high;
		(centre - extent).Store(low);
		(centre + extent).Store(high);
		for (int i = 0; i < 3; ++i)
		{
			minimum[i] = low[i];
			maximum[i] = high[i];
		}
	}
	for (unsigned int index = 0; index < 3; ++index)
	{
		SAPEndPointArray& axis = m_axes[index];
		unsigned int low = axis.FindIndex(minimum[index]);
		unsigned int high = axis.FindIndex(maximum[index]);
		while (low != 0 && axis.m_pData[low - 1].m_value == minimum[index])
		{
			--low;
		}
		while (static_cast<int>(high) < static_cast<int>(axis.m_count) - 1 && axis.m_pData[high].m_value == maximum[index])
		{
			++high;
		}
		++high;
		axis.InsertTwoSpaces(low, high, static_cast<::eSlSAPAxis>(index), *this);
		SAPBox& box = m_boxes[handle];
		box.m_min[index] = low;
		box.m_max[index] = high;
		axis.m_pData[low].m_value = minimum[index];
		axis.m_pData[low].m_word = handle;
		axis.m_pData[high].m_value = maximum[index];
		axis.m_pData[high].m_word = handle | kMaxBit;
		if (index == ::eSlSAPAxis_Z)
		{
			if (axis.m_count - low < high)
			{
				axis.AddOverlapsAbove(static_cast<::eSlSAPAxis>(index), handle, low + 1, *this, m_pPairAdd);
			}
			else
			{
				axis.AddOverlapsBelow(static_cast<::eSlSAPAxis>(index), handle, high, *this, m_pPairAdd);
			}
		}
	}
}

// the deferred boxes merged in, one axis at a time: their endpoints sorted, their slots found and
// opened together; then each box's pairs (on the first axis)
void SlCollisionSweepAndPrune::AddDeferredObjects()
{
	const int count = static_cast<int>(m_numDeferredAdds);
	if (count == 0)
	{
		return;
	}
	const SlMutexLock lock(g_SlCollisionSweepAndPrune_Lock);
	AddHolder endpoints[18];
	unsigned int positions[18];
	for (unsigned int index = 0; index < 3; ++index)
	{
		SAPEndPointArray& axis = m_axes[index];
		for (int i = 0; i < count; ++i)
		{
			const unsigned short handle = m_deferredHandles[i];
			endpoints[i * 2].m_value = m_deferredMin[i][index];
			endpoints[i * 2].m_handle = handle;
			endpoints[i * 2].m_isMax = 0;
			endpoints[i * 2 + 1].m_value = m_deferredMax[i][index];
			endpoints[i * 2 + 1].m_handle = handle;
			endpoints[i * 2 + 1].m_isMax = 1;
		}
		std::sort(endpoints, endpoints + count * 2);
		for (int i = 0; i < count * 2; ++i)
		{
			positions[i] = axis.FindIndex(endpoints[i].m_value);
			if (endpoints[i].m_isMax != 0)
			{
				if (axis.m_count != 0)
				{
					const unsigned int last = axis.m_count - 1;
					while (positions[i] < last && axis.m_pData[positions[i]].m_value == endpoints[i].m_value)
					{
						++positions[i];
					}
				}
			}
			else
			{
				while (positions[i] != 0 && axis.m_pData[positions[i] - 1].m_value == endpoints[i].m_value)
				{
					--positions[i];
				}
			}
			positions[i] += i;
		}
		axis.InsertManySpaces(count * 2, positions, static_cast<::eSlSAPAxis>(index), *this);
		for (int i = 0; i < count * 2; ++i)
		{
			SAPEndPoint& slot = axis.m_pData[positions[i]];
			slot.m_word = endpoints[i].m_handle | (endpoints[i].m_isMax != 0 ? kMaxBit : 0);
			slot.m_value = endpoints[i].m_value;
			SAPBox& box = m_boxes[endpoints[i].m_handle];
			(endpoints[i].m_isMax != 0 ? box.m_max : box.m_min)[index] = positions[i];
		}
	}
	for (int i = 0; i < count; ++i)
	{
		const unsigned int handle = m_deferredHandles[i];
		unsigned int low = m_boxes[handle].m_min[0];
		unsigned int high = m_boxes[handle].m_max[0];
		if (m_axes[0].m_count - low < high)
		{
			while (low != 0 && m_axes[0].m_pData[low - 1].m_value == m_deferredMin[i][0])
			{
				--low;
			}
			m_axes[0].AddOverlapsAbove(::kSAPAxis_X, handle, low, *this, m_pPairAdd);
		}
		else
		{
			if (m_axes[0].m_count != 0)
			{
				const unsigned int last = m_axes[0].m_count - 1;
				while (high < last && m_axes[0].m_pData[high].m_value == m_deferredMax[i][0])
				{
					++high;
				}
			}
			m_axes[0].AddOverlapsBelow(::kSAPAxis_X, handle, high, *this, m_pPairAdd);
		}
	}
	m_numDeferredAdds = 0;
}

// a box's endpoints take its new bounds and sort into place (deferred work done first)
void SlCollisionSweepAndPrune::UpdateObject(const SlAABB_CE* aabb, unsigned short handle)
{
	const SlMutexLock lock(g_SlCollisionSweepAndPrune_Lock);
	if (m_numDeferredRemovals != 0)
	{
		RemoveDeferredObjects();
	}
	if (m_numDeferredAdds != 0)
	{
		AddDeferredObjects();
	}
	float minimum[3];
	float maximum[3];
	{
		const SlSimdMath::SlVec centre(aabb->m_centre);
		const SlSimdMath::SlVec extent(aabb->m_extent);
		SlSimdMath::SlVector4 low;
		SlSimdMath::SlVector4 high;
		(centre - extent).Store(low);
		(centre + extent).Store(high);
		for (int i = 0; i < 3; ++i)
		{
			minimum[i] = low[i];
			maximum[i] = high[i];
		}
	}
	SlCollisionSAPPairAddInterface* const pairs = m_pPairAdd;
	SAPBox& box = m_boxes[handle];
	for (unsigned int index = 0; index < 3; ++index)
	{
		SAPEndPointArray& axis = m_axes[index];
		if (box.m_min[index] >= axis.m_count)
		{
			continue;
		}
		const float oldMinimum = axis.m_pData[box.m_min[index]].m_value;
		const float oldMaximum = axis.m_pData[box.m_max[index]].m_value;
		axis.m_pData[box.m_min[index]].m_value = minimum[index];
		axis.m_pData[box.m_max[index]].m_value = maximum[index];
		if (minimum[index] < oldMinimum)
		{
			axis.SortDown(box.m_min[index], *this, static_cast<::eSlSAPAxis>(index), pairs);
		}
		if (maximum[index] < oldMaximum)
		{
			axis.SortDown(box.m_max[index], *this, static_cast<::eSlSAPAxis>(index), pairs);
		}
		else if (oldMaximum < maximum[index])
		{
			axis.SortUp(box.m_max[index], *this, static_cast<::eSlSAPAxis>(index), pairs);
		}
		if (minimum[index] > oldMinimum)
		{
			axis.SortUp(box.m_min[index], *this, static_cast<::eSlSAPAxis>(index), pairs);
		}
	}
}

// a box out: its pairs end and its endpoints go (its handle freed), or the removal is deferred while
// batching (the PC passes the sweep and prune in ESI)
void SlCollisionSweepAndPrune::RemoveObject(unsigned short handle)
{
	const SlMutexLock lock(g_SlCollisionSweepAndPrune_Lock);
	if (m_batching == 0)
	{
		const SAPBox& box = m_boxes[handle];
		SAPEndPointArray* axis = m_axes;
		for (unsigned int index = 0; index < 3; ++index, ++axis)
		{
			const unsigned int minimum = box.m_min[index];
			const unsigned int maximum = box.m_max[index];
			if (index == ::eSlSAPAxis_X)
			{
				// the pairs the box leaves (on the first axis)
				if (axis->m_count - minimum < maximum)
				{
					axis->RemoveOverlapsAbove(::kSAPAxis_X, handle, minimum + 1, *this, m_pPairAdd);
				}
				else
				{
					axis->RemoveOverlapsBelow(::kSAPAxis_X, handle, maximum - 1, *this, m_pPairAdd);
				}
			}
			axis->RemoveTwoPoints(minimum, maximum, static_cast<::eSlSAPAxis>(index), *this);
		}
		m_freeHandles.PushBack(handle);
		return;
	}
	if (m_numDeferredRemovals >= 9)
	{
		RemoveDeferredObjects();
	}
	m_deferredRemovals[m_numDeferredRemovals] = handle;
	++m_numDeferredRemovals;
}

// the deferred removals done together: their pairs end, then each axis's endpoints are taken out in
// one pass (the PC passes the sweep and prune in EDI)
void SlCollisionSweepAndPrune::RemoveDeferredObjects()
{
	const int count = m_numDeferredRemovals;
	if (count == 0)
	{
		return;
	}
	unsigned int positions[3][20];
	for (int i = 0; i < count; ++i)
	{
		const unsigned int handle = m_deferredRemovals[i];
		{
			const SAPBox& box = m_boxes[handle];
			if (m_axes[0].m_count - box.m_min[0] < box.m_max[0])
			{
				m_axes[0].RemoveOverlapsAbove(::kSAPAxis_X, handle, box.m_min[0] + 1, *this, m_pPairAdd);
			}
			else
			{
				m_axes[0].RemoveOverlapsBelow(::kSAPAxis_X, handle, box.m_max[0] - 1, *this, m_pPairAdd);
			}
		}
		const SAPBox& box = m_boxes[handle];
		for (int index = 0; index < 3; ++index)
		{
			positions[index][i * 2] = box.m_min[index];
			positions[index][i * 2 + 1] = box.m_max[index];
		}
	}
	for (int index = 0; index < 3; ++index)
	{
		std::sort(positions[index], positions[index] + count * 2);
		m_axes[index].RemoveManyPoints(count * 2, positions[index], static_cast<::eSlSAPAxis>(index), *this);
	}
	m_numDeferredRemovals = 0;
}

// The boxes (32 to start, then doubling)

void SAPBoxArray_GrowTo(SlCoreArray<SAPBox >* boxes, unsigned int capacity)
{
	if (boxes->m_capacity < capacity)
	{
		SAPBox* const data = static_cast<SAPBox*>(SlPhysicsAllocator::ms_pAllocateFunc(capacity * sizeof(SAPBox), 0x10));
		if (boxes->m_pData != 0)
		{
			memcpy(data, boxes->m_pData, boxes->m_capacity * sizeof(SAPBox));
			if (boxes->m_pData != 0)
			{
				SlPhysicsAllocator::ms_pFreeFunc(boxes->m_pData);
			}
		}
		boxes->m_pData = data;
		boxes->m_capacity = capacity;
	}
}

unsigned int SAPBoxArray_Add(SlCoreArray<SAPBox >* boxes, const SAPBox& box)
{
	if (boxes->m_capacity == 0)
	{
		SAPBoxArray_GrowTo(boxes, 0x20);
	}
	else if (boxes->m_capacity <= boxes->m_count)
	{
		SAPBoxArray_GrowTo(boxes, boxes->m_capacity * 2);
	}
	boxes->m_pData[boxes->m_count] = box;
	return boxes->m_count++;
}
