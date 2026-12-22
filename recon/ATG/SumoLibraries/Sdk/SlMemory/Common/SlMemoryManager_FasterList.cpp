#include "SlMemory.h"
#include "SlMemoryManager_FasterList.h"
#include "SlMemoryManagerBase.h"
#include <string.h>
#include <windows.h>

namespace
{
	const unsigned int kGuardBegin = 0x7B474154;        // "TAG{"
	const unsigned int kGuardEnd = 0x5441477D;          // "}GAT"
	const unsigned int kDebugFill = 0xDE;

	typedef SlMemoryChunk Chunk;

	const unsigned int kStateFree = 0x80000000;
	const unsigned int kStateHigh = 0x00800000;
	const unsigned int kNumberMask = 0x007FFFFF;
	const unsigned int kSmallest = 32;
	const unsigned int kSmallestGap = sizeof(Chunk) + kSmallest;  // the least a chunk left before an aligned one takes
	const unsigned int kAllocFill = 0xCD;
	const unsigned int kFreeFill = 0xFE;

	// Free's free neighbours. Guessed: the names.
	enum
	{
		kMerge_None = 0,
		kMerge_Next = 1,
		kMerge_Previous = 2,
		kMerge_Both = 3
	};
}

// the debug heap's skip switch (SlDebugHeap.h): no tracking at all while set. Its owner: this object
// (beside its ValidateError statics).
bool gFastRun;  // 0x00E9A466

unsigned int SlMemoryManagerBase::m_sAllocTime;  // 0x00E98EC8

void SlMemoryManager_FasterList::Bind(void* memory, unsigned int size)
{
	m_pMemory = memory;
	m_uMemorySize = size;
	m_pBlockData = 0;
	m_allocCount = 0;

	// the first chunk's header its own size into the 64-byte aligned block, so its data is aligned
	unsigned char* const aligned = reinterpret_cast<unsigned char*>((reinterpret_cast<size_t>(memory) + 0x3F) & ~static_cast<size_t>(0x3F));
	SlMemoryChunk* const chunk = SlMemoryChunk::At(aligned + sizeof(SlMemoryChunk));

	m_sentinel.m_uSize = 0;
	m_sentinel.m_uState = 0;
	m_pFirstChunk = chunk;
	m_sentinel.m_uGuardBegin = kGuardBegin;
	m_sentinel.m_pNext = chunk;
	m_sentinel.m_pNextFree = chunk;
	m_sentinel.m_pPrevious = chunk;
	m_sentinel.m_pPreviousFree = chunk;
	m_sentinel.m_uGuardEnd = kGuardEnd;

	const int chunkSize = static_cast<int>(((reinterpret_cast<size_t>(memory) + size) & ~static_cast<size_t>(0x1F)) - reinterpret_cast<size_t>(chunk));
	m_iChunkSize = chunkSize;

	chunk->m_pNext = &m_sentinel;
	chunk->m_pPrevious = &m_sentinel;
	chunk->m_pNextFree = &m_sentinel;
	chunk->m_pPreviousFree = &m_sentinel;

	chunk->m_uGuardBegin = kGuardBegin;
	chunk->m_uState = kStateFree;
	chunk->m_uSize = chunkSize - sizeof(SlMemoryChunk);
	chunk->m_uGuardEnd = kGuardEnd;

	m_uUsedBytes = 0;
	const unsigned int available = chunk->m_uSize;
	m_uUsedBlocks = 0;
	m_uFreeBytes = available;
	m_uFreeBlocks = 1;

	if (m_bDebugFill)
	{
		memset(chunk->Data(), kDebugFill, chunk->m_uSize);
	}
}

// The heap's sanity check (SeMemoryManager::ValidateHeaps): the chunk walk itself is a separate
// function that takes the manager on the stack.
bool SlMemoryManager_FasterList::FullSanityCheck() const
{
	return CheckIntegrity(this);
}

// from the bottom: the first free chunk (lowest address) that is big enough
void* SlMemoryManager_FasterList::AllocLow(unsigned int size)
{
	Chunk* const sentinel = &m_sentinel;
	size = (size + 0x1F) & 0xFFFFFFE0;
	Chunk* chunk = sentinel->m_pNextFree;
	while (chunk != sentinel && chunk->m_uSize < size)
	{
		chunk = chunk->m_pNextFree;
	}
	if (chunk == sentinel)
	{
		return 0;
	}
	m_uFreeBytes -= chunk->m_uSize;
	unsigned char* const data = chunk->Data();
	if (chunk->m_uSize - size <= sizeof(Chunk))
	{
		chunk->m_pPreviousFree->m_pNextFree = chunk->m_pNextFree;
		chunk->m_pNextFree->m_pPreviousFree = chunk->m_pPreviousFree;
		chunk->m_uState = SlMemoryManagerBase::m_sAllocTime & kNumberMask;
		--m_uFreeBlocks;
	}
	else
	{
		Chunk* const rest = Chunk::At(data + size);
		rest->m_uGuardBegin = kGuardBegin;
		rest->m_pNext = chunk->m_pNext;
		rest->m_pNext->m_pPrevious = rest;
		rest->m_pPrevious = chunk;
		rest->m_pNextFree = chunk->m_pNextFree;
		chunk->m_pNext = rest;
		rest->m_pNextFree->m_pPreviousFree = rest;
		rest->m_pPreviousFree = chunk->m_pPreviousFree;
		rest->m_pPreviousFree->m_pNextFree = rest;
		rest->m_uSize = chunk->m_uSize - size - sizeof(Chunk);
		rest->m_uState = kStateFree;
		rest->m_uGuardEnd = kGuardEnd;
		chunk->m_uSize = size;
		chunk->m_uState = SlMemoryManagerBase::m_sAllocTime & kNumberMask;
		m_uFreeBytes += rest->m_uSize;
	}
	m_uUsedBytes += chunk->m_uSize;
	++m_uUsedBlocks;
	++SlMemoryManagerBase::m_sAllocTime;
	if (m_bDebugFill)
	{
		memset(data, kAllocFill, chunk->m_uSize);
	}
	return data;
}

// from the bottom with an alignment over 32 bytes
void* SlMemoryManager_FasterList::AlignLow(unsigned int size, unsigned int alignment)
{
	if (alignment <= kSmallest)
	{
		return AllocLow(size);
	}
	size = (size + 0x1F) & 0xFFFFFFE0;
	Chunk* chunk;
	for (chunk = m_sentinel.m_pNextFree; chunk != &m_sentinel; chunk = chunk->m_pNextFree)
	{
		if (chunk->m_uSize < size)
		{
			continue;
		}
		unsigned char* const aligned = reinterpret_cast<unsigned char*>((reinterpret_cast<size_t>(chunk->Data()) + alignment - 1) & ~static_cast<size_t>(alignment - 1));
		const unsigned int gap = static_cast<unsigned int>(aligned - chunk->Data());
		if (gap == 0)
		{
			m_uFreeBytes -= chunk->m_uSize;
			--m_uFreeBlocks;
			break;
		}
		if (gap + size <= chunk->m_uSize)
		{
			m_uFreeBytes -= chunk->m_uSize;
			--m_uFreeBlocks;
			Chunk* const placed = Chunk::OfData(aligned);
			const Chunk old = *chunk;  // the new header may lie over the old one
			placed->m_uGuardBegin = kGuardBegin;
			if (gap < kSmallestGap)
			{
				placed->m_pPrevious = old.m_pPrevious;
				placed->m_pPrevious->m_pNext = placed;
				placed->m_pPreviousFree = old.m_pPreviousFree;
				placed->m_pPreviousFree->m_pNextFree = placed;
				placed->m_pNext = old.m_pNext;
				placed->m_pNext->m_pPrevious = placed;
				placed->m_pNextFree = old.m_pNextFree;
				placed->m_pNextFree->m_pPreviousFree = placed;
				placed->m_pPrevious->m_uSize += gap;
				placed->m_uSize = old.m_uSize - gap;
				m_uUsedBytes += gap;
			}
			else
			{
				placed->m_pNext = chunk->m_pNext;
				placed->m_pNext->m_pPrevious = placed;
				placed->m_pPrevious = chunk;
				chunk->m_pNext = placed;
				placed->m_pNextFree = chunk->m_pNextFree;
				placed->m_pNextFree->m_pPreviousFree = placed;
				placed->m_pPreviousFree = chunk;
				chunk->m_pNextFree = placed;
				placed->m_uSize = chunk->m_uSize - gap;
				chunk->m_uSize = gap - sizeof(Chunk);
				++m_uFreeBlocks;
				m_uFreeBytes += chunk->m_uSize;
			}
			placed->m_uGuardEnd = kGuardEnd;
			chunk = placed;
			break;
		}
	}
	if (chunk == &m_sentinel)
	{
		return 0;
	}
	unsigned char* const data = chunk->Data();
	if (chunk->m_uSize - size <= sizeof(Chunk))
	{
		chunk->m_pPreviousFree->m_pNextFree = chunk->m_pNextFree;
		chunk->m_pNextFree->m_pPreviousFree = chunk->m_pPreviousFree;
		chunk->m_uState = (FloorLog2(alignment) << 24) | (SlMemoryManagerBase::m_sAllocTime & kNumberMask);
	}
	else
	{
		Chunk* const rest = Chunk::At(data + size);
		rest->m_uGuardBegin = kGuardBegin;
		rest->m_pNext = chunk->m_pNext;
		rest->m_pNext->m_pPrevious = rest;
		rest->m_pPrevious = chunk;
		rest->m_pNextFree = chunk->m_pNextFree;
		chunk->m_pNext = rest;
		rest->m_pNextFree->m_pPreviousFree = rest;
		rest->m_pPreviousFree = chunk->m_pPreviousFree;
		rest->m_pPreviousFree->m_pNextFree = rest;
		rest->m_uSize = chunk->m_uSize - size - sizeof(Chunk);
		rest->m_uState = kStateFree;
		rest->m_uGuardEnd = kGuardEnd;
		chunk->m_uSize = size;
		chunk->m_uState = (FloorLog2(alignment) << 24) | (SlMemoryManagerBase::m_sAllocTime & kNumberMask);
		++m_uFreeBlocks;
		m_uFreeBytes += rest->m_uSize;
	}
	m_uUsedBytes += chunk->m_uSize;
	++m_uUsedBlocks;
	++SlMemoryManagerBase::m_sAllocTime;
	if (m_bDebugFill)
	{
		memset(data, kAllocFill, chunk->m_uSize);
	}
	return data;
}

// from the top: the last free chunk (highest address) that is big enough, its end taken
void* SlMemoryManager_FasterList::AllocHigh(unsigned int size)
{
	Chunk* const sentinel = &m_sentinel;
	size = (size + 0x1F) & 0xFFFFFFE0;
	Chunk* chunk = sentinel->m_pPreviousFree;
	while (chunk != sentinel && chunk->m_uSize < size)
	{
		chunk = chunk->m_pPreviousFree;
	}
	if (chunk == sentinel)
	{
		return 0;
	}
	m_uFreeBytes -= chunk->m_uSize;
	Chunk* taken;
	if (chunk->m_uSize - size <= sizeof(Chunk))
	{
		chunk->m_pPreviousFree->m_pNextFree = chunk->m_pNextFree;
		chunk->m_pNextFree->m_pPreviousFree = chunk->m_pPreviousFree;
		chunk->m_uState = (SlMemoryManagerBase::m_sAllocTime & kNumberMask) | kStateHigh;
		--m_uFreeBlocks;
		taken = chunk;
	}
	else
	{
		unsigned char* const data = chunk->Data() + chunk->m_uSize - size;
		taken = Chunk::OfData(data);
		taken->m_uGuardBegin = kGuardBegin;
		taken->m_pNext = chunk->m_pNext;
		taken->m_pNext->m_pPrevious = taken;
		chunk->m_pNext = taken;
		taken->m_pPrevious = chunk;
		chunk->m_uSize -= sizeof(Chunk) + size;
		m_uFreeBytes += chunk->m_uSize;
		taken->m_uSize = size;
		taken->m_uState = SlMemoryManagerBase::m_sAllocTime & kNumberMask;
		taken->m_uGuardEnd = kGuardEnd;
		chunk->m_uState |= kStateHigh;
	}
	m_uUsedBytes += taken->m_uSize;
	++m_uUsedBlocks;
	++SlMemoryManagerBase::m_sAllocTime;
	if (m_bDebugFill)
	{
		memset(taken->Data(), kAllocFill, taken->m_uSize);
	}
	return taken->Data();
}

// from the top with an alignment over 32 bytes: the highest aligned start that fits
void* SlMemoryManager_FasterList::AlignHigh(unsigned int size, unsigned int alignment)
{
	if (alignment <= kSmallest)
	{
		return AllocHigh(size);
	}
	size = (size + 0x1F) & 0xFFFFFFE0;
	Chunk* chunk;
	for (chunk = m_sentinel.m_pPreviousFree; chunk != &m_sentinel; chunk = chunk->m_pPreviousFree)
	{
		if (chunk->m_uSize < size)
		{
			continue;
		}
		unsigned char* const aligned = reinterpret_cast<unsigned char*>(reinterpret_cast<size_t>(chunk->Data() + chunk->m_uSize - size) & ~static_cast<size_t>(alignment - 1));
		if (aligned < chunk->Data())
		{
			continue;
		}
		const unsigned int gap = static_cast<unsigned int>(aligned - chunk->Data());
		if (gap == 0)
		{
			m_uFreeBytes -= chunk->m_uSize;
			--m_uFreeBlocks;
			break;
		}
		if (gap + size <= chunk->m_uSize)
		{
			m_uFreeBytes -= chunk->m_uSize;
			--m_uFreeBlocks;
			Chunk* const placed = Chunk::OfData(aligned);
			const Chunk old = *chunk;  // the new header may lie over the old one
			placed->m_uGuardBegin = kGuardBegin;
			if (gap < kSmallestGap)
			{
				placed->m_pPrevious = old.m_pPrevious;
				placed->m_pPrevious->m_pNext = placed;
				placed->m_pPreviousFree = old.m_pPreviousFree;
				placed->m_pPreviousFree->m_pNextFree = placed;
				placed->m_pNext = old.m_pNext;
				placed->m_pNext->m_pPrevious = placed;
				placed->m_pNextFree = old.m_pNextFree;
				placed->m_pNextFree->m_pPreviousFree = placed;
				placed->m_pPrevious->m_uSize += gap;
				placed->m_uSize = old.m_uSize - gap;
				m_uUsedBytes += gap;
			}
			else
			{
				placed->m_pNext = chunk->m_pNext;
				placed->m_pNext->m_pPrevious = placed;
				placed->m_pPrevious = chunk;
				chunk->m_pNext = placed;
				placed->m_pNextFree = chunk->m_pNextFree;
				placed->m_pNextFree->m_pPreviousFree = placed;
				placed->m_pPreviousFree = chunk;
				chunk->m_pNextFree = placed;
				placed->m_uSize = chunk->m_uSize - gap;
				chunk->m_uSize = gap - sizeof(Chunk);
				++m_uFreeBlocks;
				m_uFreeBytes += chunk->m_uSize;
			}
			placed->m_uGuardEnd = kGuardEnd;
			chunk = placed;
			break;
		}
	}
	if (chunk == &m_sentinel)
	{
		return 0;
	}
	unsigned char* const data = chunk->Data();
	if (chunk->m_uSize - size <= sizeof(Chunk))
	{
		chunk->m_pPreviousFree->m_pNextFree = chunk->m_pNextFree;
		chunk->m_pNextFree->m_pPreviousFree = chunk->m_pPreviousFree;
		chunk->m_uState = (FloorLog2(alignment) << 24) | (SlMemoryManagerBase::m_sAllocTime & kNumberMask) | kStateHigh;
	}
	else
	{
		Chunk* const rest = Chunk::At(data + size);
		rest->m_uGuardBegin = kGuardBegin;
		rest->m_pNext = chunk->m_pNext;
		rest->m_pNext->m_pPrevious = rest;
		rest->m_pPrevious = chunk;
		rest->m_pNextFree = chunk->m_pNextFree;
		chunk->m_pNext = rest;
		rest->m_pNextFree->m_pPreviousFree = rest;
		rest->m_pPreviousFree = chunk->m_pPreviousFree;
		rest->m_pPreviousFree->m_pNextFree = rest;
		rest->m_uSize = chunk->m_uSize - size - sizeof(Chunk);
		rest->m_uState = kStateFree;
		rest->m_uGuardEnd = kGuardEnd;
		chunk->m_uSize = size;
		chunk->m_uState = (FloorLog2(alignment) << 24) | (SlMemoryManagerBase::m_sAllocTime & kNumberMask) | kStateHigh;
		++m_uFreeBlocks;
		m_uFreeBytes += rest->m_uSize;
	}
	m_uUsedBytes += chunk->m_uSize;
	++m_uUsedBlocks;
	++SlMemoryManagerBase::m_sAllocTime;
	if (m_bDebugFill)
	{
		memset(data, kAllocFill, chunk->m_uSize);
	}
	return data;
}

// a chunk given back merges with a free neighbour on either side (or both); alone it goes into the
// free list at its address
void SlMemoryManager_FasterList::Free(void* memory)
{
	if (memory == 0)
	{
		return;
	}
	Chunk* const chunk = Chunk::OfData(memory);
	int merge = kMerge_None;
	if ((chunk->m_pNext->m_uState & kStateFree) != 0)
	{
		merge = kMerge_Next;
	}
	if ((chunk->m_pPrevious->m_uState & kStateFree) != 0)
	{
		merge |= kMerge_Previous;
	}
	unsigned int fillSize = chunk->m_uSize;
	unsigned char* fill = static_cast<unsigned char*>(memory);
	m_uUsedBytes -= chunk->m_uSize;
	--m_uUsedBlocks;
	switch (merge)
	{
	case kMerge_None:
	{
		m_uFreeBytes += chunk->m_uSize;
		++m_uFreeBlocks;
		Chunk* const sentinel = &m_sentinel;
		Chunk* before = sentinel;
		Chunk* after = sentinel->m_pNextFree;
		while (after != sentinel && after < chunk)
		{
			before = after;
			after = after->m_pNextFree;
		}
		chunk->m_uState = kStateFree;
		chunk->m_pPreviousFree = before;
		chunk->m_pNextFree = after;
		before->m_pNextFree = chunk;
		after->m_pPreviousFree = chunk;
	}
	break;
	case kMerge_Next:
	{
		m_uFreeBytes += chunk->m_uSize + sizeof(Chunk);
		Chunk* const next = chunk->m_pNext;
		chunk->m_pPreviousFree = next->m_pPreviousFree;
		chunk->m_pPreviousFree->m_pNextFree = chunk;
		chunk->m_pNext = next->m_pNext;
		chunk->m_pNext->m_pPrevious = chunk;
		chunk->m_pNextFree = next->m_pNextFree;
		chunk->m_pNextFree->m_pPreviousFree = chunk;
		chunk->m_uSize += next->m_uSize + sizeof(Chunk);
		chunk->m_uState = kStateFree;
	}
	break;
	case kMerge_Previous:
	{
		m_uFreeBytes += chunk->m_uSize + sizeof(Chunk);
		Chunk* const next = chunk->m_pNext;
		Chunk* const previous = chunk->m_pPrevious;
		previous->m_pNext = next;
		next->m_pPrevious = previous;
		fillSize = chunk->m_uSize + sizeof(Chunk);
		previous->m_uSize += chunk->m_uSize + sizeof(Chunk);
		chunk->m_pNext = 0;
		fill = chunk->Data() - sizeof(Chunk);
	}
	break;
	case kMerge_Both:
	{
		m_uFreeBytes += chunk->m_uSize + 2 * sizeof(Chunk);
		--m_uFreeBlocks;
		Chunk* const next = chunk->m_pNext;
		Chunk* const previous = chunk->m_pPrevious;
		previous->m_pNext = next->m_pNext;
		previous->m_pNext->m_pPrevious = previous;
		previous->m_pNextFree = next->m_pNextFree;
		previous->m_pNextFree->m_pPreviousFree = previous;
		fillSize = chunk->m_uSize + sizeof(Chunk);
		previous->m_uSize += next->m_uSize + chunk->m_uSize + 2 * sizeof(Chunk);
		chunk->m_pNext = 0;
		fill = chunk->Data() - sizeof(Chunk);
	}
	break;
	}
	if (m_bDebugFill)
	{
		memset(fill, kFreeFill, fillSize);
	}
}

// The full check: walking the chunks in memory order, every header has its guards, lies inside the
// block, touches the next one and points back at the one before;
// the free list visits the free chunks in the same order. Then a second walk counts the used and
// free chunks and bytes against the manager's counters (two free chunks may not touch). Anything
// wrong stops in the debugger when one is attached and answers false.
static bool ValidateError()
{
	if (IsDebuggerPresent())
	{
		__debugbreak();
	}
	return false;
}

bool SlMemoryManager_FasterList::CheckIntegrity(const SlMemoryManager_FasterList* manager)
{
	SlMemoryManager_FasterList* const self = const_cast<SlMemoryManager_FasterList*>(manager);
	Chunk* const sentinel = &self->m_sentinel;
	const unsigned int blockSize = self->m_iChunkSize;
	Chunk* const block = self->m_pFirstChunk;

	unsigned int total = 0;
	Chunk* previous = sentinel;
	Chunk* previousFree = sentinel;
	Chunk* expectedFree = self->m_sentinel.m_pNextFree;
	for (Chunk* chunk = self->m_sentinel.m_pNext; chunk != sentinel; )
	{
		total += chunk->m_uSize + sizeof(Chunk);
		if (chunk->m_uGuardBegin != kGuardBegin || chunk->m_uGuardEnd != kGuardEnd)
		{
			return ValidateError();
		}
		Chunk* const next = chunk->m_pNext;
		if (next == sentinel)
		{
			if (chunk->Data() + chunk->m_uSize != reinterpret_cast<unsigned char*>(self->m_sentinel.m_pNext) + blockSize)
			{
				return ValidateError();
			}
		}
		else if (next < block || block->Data() + blockSize - 2 * sizeof(Chunk) < next->Data() - sizeof(Chunk) || next < chunk ||
			static_cast<unsigned int>(next->Data() - chunk->Data()) != chunk->m_uSize + sizeof(Chunk))
		{
			return ValidateError();
		}
		if (chunk->m_pPrevious != previous || (expectedFree != sentinel && expectedFree < chunk))
		{
			return ValidateError();
		}
		previous = chunk;
		if (chunk == expectedFree)
		{
			if (expectedFree->m_pPreviousFree != previousFree)
			{
				return ValidateError();
			}
			previousFree = expectedFree;
			expectedFree = expectedFree->m_pNextFree;
		}
		chunk = next;
	}
	if (previous != self->m_sentinel.m_pPrevious || previousFree != self->m_sentinel.m_pPreviousFree || total != blockSize)
	{
		return ValidateError();
	}

	unsigned int usedCount = 0;
	unsigned int usedBytes = 0;
	unsigned int freeCount = 0;
	unsigned int freeBytes = 0;
	bool lastWasFree = false;
	Chunk* at = block;
	Chunk* before = sentinel;
	Chunk* lastFree = sentinel;
	Chunk* nextFree = self->m_sentinel.m_pNextFree;
	for (Chunk* chunk = self->m_sentinel.m_pNext; chunk != sentinel; )
	{
		if (chunk != at || chunk->m_pPrevious != before)
		{
			return ValidateError();
		}
		Chunk* following = nextFree;
		if ((chunk->m_uState & kStateFree) == 0)
		{
			if (nextFree == chunk)
			{
				return ValidateError();
			}
			usedBytes += chunk->m_uSize;
			++usedCount;
			lastWasFree = false;
		}
		else
		{
			if (nextFree != chunk || chunk->m_pPreviousFree != lastFree)
			{
				return ValidateError();
			}
			++freeCount;
			freeBytes += chunk->m_uSize;
			if (lastWasFree)
			{
				return ValidateError();
			}
			lastWasFree = true;
			following = nextFree->m_pNextFree;
			lastFree = nextFree;
		}
		Chunk* const next = chunk->m_pNext;
		Chunk* const end = Chunk::At(at->Data() + chunk->m_uSize);
		if (next != sentinel && end != next)
		{
			return ValidateError();
		}
		at = end;
		before = chunk;
		chunk = next;
		nextFree = following;
	}
	if (before == self->m_sentinel.m_pPrevious && nextFree == sentinel && self->m_sentinel.m_pPreviousFree == lastFree &&
		at->Data() - blockSize == block->Data() && usedCount == self->m_uUsedBlocks && self->m_uFreeBlocks == freeCount &&
		usedBytes == self->m_uUsedBytes && freeBytes == self->m_uFreeBytes)
	{
		return true;
	}
	return ValidateError();
}
