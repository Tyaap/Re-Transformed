// The second heap's manager (SeMemoryManager::ValidateHeaps checks it under the heap's lock): the
// list walk takes the manager on the stack.
#include "SlMemory/Common/SlMemory.h"
#include "SlMemoryManager_SeparateListWithTagPool.h"
#include <windows.h>

bool SlMemoryManager_SeparateListWithTagPool::FullSanityCheck() const
{
	return CheckIntegrity(this);
}

static bool ValidateError()
{
	if (IsDebuggerPresent())
	{
		__debugbreak();
	}
	return false;
}

// Two walks of the pool's blocks. The first follows the addresses: each block ends where the next
// begins, the links agree, and free blocks are exactly the free list, in order, and all the bytes
// add up to the pool. The second adds up the counters and allows no two empty blocks in a row.
bool SlMemoryManager_SeparateListWithTagPool::CheckIntegrity(const SlMemoryManager_SeparateListWithTagPool* pool)
{
	const SlMemoryPoolBlock* const head = &pool->m_blocks;
	const unsigned int base = pool->m_base;
	const unsigned int size = pool->m_size;
	const unsigned int end = base + size;
	const SlMemoryPoolBlock* free = pool->m_blocks.m_pNextFree;
	const SlMemoryPoolBlock* previous = head;
	const SlMemoryPoolBlock* previousFree = head;
	unsigned int total = 0;
	for (const SlMemoryPoolBlock* block = pool->m_blocks.m_pNext; block != head;)
	{
		const SlMemoryPoolBlock* const next = block->m_pNext;
		const unsigned int freeSize = block->m_freeSize;
		const unsigned int span = block->m_usedSize + freeSize;
		total += span;
		if (next != head)
		{
			const unsigned int address = next->m_address;
			if (!(address >= base && address <= end && address >= block->m_address && address - block->m_address == span))
			{
				return ValidateError();
			}
		}
		else
		{
			if (!(block->m_address + block->m_usedSize + freeSize == head->m_pNext->m_address + size))
			{
				return ValidateError();
			}
		}
		if (!(block->m_pPrev == previous))
		{
			return ValidateError();
		}
		if (!(free == head || block->m_address <= free->m_address))
		{
			return ValidateError();
		}
		if (block == free)
		{
			if (!(freeSize != 0 && free->m_pPrevFree == previousFree))
			{
				return ValidateError();
			}
			previousFree = free;
			free = free->m_pNextFree;
		}
		else
		{
			if (!(freeSize == 0))
			{
				return ValidateError();
			}
		}
		previous = block;
		block = next;
	}
	if (!(previous == pool->m_blocks.m_pPrev && previousFree == pool->m_blocks.m_pPrevFree && total == size))
	{
		return ValidateError();
	}

	free = pool->m_blocks.m_pNextFree;
	previous = head;
	previousFree = head;
	unsigned int address = base;
	bool wasEmpty = false;
	unsigned int usedBlocks = 0;
	unsigned int freeBlocks = 0;
	unsigned int usedBytes = 0;
	unsigned int freeBytes = 0;
	for (const SlMemoryPoolBlock* block = head->m_pNext; block != head; block = block->m_pNext)
	{
		if (!(block->m_pPrev == previous))
		{
			return ValidateError();
		}
		if (block->m_freeSize != 0)
		{
			if (!(free == block && block->m_pPrevFree == previousFree))
			{
				return ValidateError();
			}
			++freeBlocks;
			previousFree = free;
			free = free->m_pNextFree;
		}
		else
		{
			if (!(free != block))
			{
				return ValidateError();
			}
		}
		if (!(block->m_address == address))
		{
			return ValidateError();
		}
		const unsigned int used = block->m_usedSize;
		const unsigned int unused = block->m_freeSize;
		usedBytes += used;
		freeBytes += unused;
		address += used + unused;
		if (used == 0)
		{
			if (!(!wasEmpty))
			{
				return ValidateError();
			}
			wasEmpty = true;
		}
		else
		{
			++usedBlocks;
			wasEmpty = false;
		}
		previous = block;
	}
	if (!(previous == pool->m_blocks.m_pPrev && free == head && previousFree == pool->m_blocks.m_pPrevFree))
	{
		return ValidateError();
	}
	if (!(address - size == base && usedBlocks == pool->m_usedBlocks && freeBlocks == pool->m_freeBlocks))
	{
		return ValidateError();
	}
	if (!(usedBytes == pool->m_usedBytes && freeBytes == pool->m_freeBytes))
	{
		return ValidateError();
	}
	return true;
}
