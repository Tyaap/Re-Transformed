// The small block manager's sanity check (called by SeMemoryManager::ValidateHeaps): the free list
// walk checks each free block against its pool; a broken block calls ValidateError, which stops in
// the debugger when one is attached and answers false.
#include "SlMemory.h"
#include "SlMemoryManager_SmallBlock.h"
#include <windows.h>
#include <string.h>

static bool ValidateError()
{
	if (IsDebuggerPresent())
	{
		__debugbreak();
	}
	return false;
}

bool SlMemoryManager_SmallBlock::FullSanityCheck() const
{
	return CheckIntegrity(this);
}

// a pool over the memory at the cursor: its blocks linked as the free list; returns the pool's end
char* SlMemoryManager_SmallBlockElement::Init(char* memory, const SlMemoryManager_SmallBlockSize& size)
{
	m_blockSize = size.m_blockSize;
	m_pFirst = memory;
	m_maxWaste = size.m_maxWaste;
	m_pEnd = memory + m_blockSize * size.m_blockCount;
	Clear();
	return m_pEnd;
}

// every block free again: each holds the next, the last none
void SlMemoryManager_SmallBlockElement::Clear()
{
	char* block = m_pFirst;
	unsigned int n = static_cast<unsigned int>(m_pEnd - m_pFirst) / m_blockSize;
	if (n == 0)  // not in the original: a pool with no blocks (it wrote on without end)
	{
		m_pFree = 0;
		return;
	}
	while (--n != 0)
	{
		char* const next = block + m_blockSize;
		reinterpret_cast<SlMemoryManager_SmallBlockFree*>(block)->m_pNext = reinterpret_cast<SlMemoryManager_SmallBlockFree*>(next);
		block = next;
	}
	if (block != 0)
	{
		reinterpret_cast<SlMemoryManager_SmallBlockFree*>(block)->m_pNext = 0;
	}
	m_pFree = reinterpret_cast<SlMemoryManager_SmallBlockFree*>(m_pFirst);
}

// the memory the pools need (with their records) and the largest power-of-two block size
void SlMemoryManager_SmallBlock::GetBlockDataSizeAndAlignment(const SlMemoryManager_SmallBlockSize* sizes, int count, unsigned int& size, unsigned int& alignment)
{
	size = 0;
	alignment = 0;
	for (int i = 0; i < count; ++i)
	{
		if ((sizes[i].m_blockSize & (sizes[i].m_blockSize - 1)) == 0 && alignment < sizes[i].m_blockSize)
		{
			alignment = sizes[i].m_blockSize;
		}
		size += sizes[i].m_blockCount * sizes[i].m_blockSize;
	}
	size += count * sizeof(SlMemoryManager_SmallBlockElement);
}

// the pools laid out in the memory: the records at its end, the power-of-two pools first (the
// table walked from its last size), then the others
void SlMemoryManager_SmallBlock::Bind(void* memory, unsigned int size, const SlMemoryManager_SmallBlockSize* sizes, int count)
{
	if (m_bDebugFill)
	{
		memset(memory, 0xDE, size);
	}
	m_uUsedBytes = 0;
	m_uFreeBytes = 0;
	m_uUsedBlocks = 0;
	m_uFreeBlocks = 0;
	SlMemoryManager_SmallBlockElement* const pools = reinterpret_cast<SlMemoryManager_SmallBlockElement*>(static_cast<char*>(memory) + size) - count;
	m_pPools = pools;
	m_pPoolsEnd = pools + count;
	char* cursor = static_cast<char*>(memory);
	for (int i = count; i != 0; --i)
	{
		if ((sizes[i - 1].m_blockSize & (sizes[i - 1].m_blockSize - 1)) == 0)
		{
			cursor = m_pPools[i - 1].Init(cursor, sizes[i - 1]);
			m_uFreeBytes += sizes[i - 1].m_blockSize * sizes[i - 1].m_blockCount;
			m_uFreeBlocks += sizes[i - 1].m_blockCount;
		}
	}
	for (int i = count; i != 0; --i)
	{
		if ((sizes[i - 1].m_blockSize & (sizes[i - 1].m_blockSize - 1)) != 0)
		{
			cursor = m_pPools[i - 1].Init(cursor, sizes[i - 1]);
			m_uFreeBytes += sizes[i - 1].m_blockSize * sizes[i - 1].m_blockCount;
			m_uFreeBlocks += sizes[i - 1].m_blockCount;
		}
	}
	m_pMemory = memory;
	m_uMemorySize = size;
	m_pBlockData = m_pPools;
	m_allocCount = count;
}

// a block from the first power-of-two pool big enough for the size and the alignment that wastes
// no more than the pool allows; none (0) when that pool is empty or too wasteful
void* SlMemoryManager_SmallBlock::Alloc(unsigned int size, unsigned int alignment)
{
	SlMemoryManager_SmallBlockElement* pool = m_pPools;
	if (pool == 0)
	{
		return 0;
	}
	for (; pool != m_pPoolsEnd; ++pool)
	{
		const unsigned int blockSize = pool->m_blockSize;
		if ((blockSize & (blockSize - 1)) != 0 || blockSize < size || blockSize < alignment)
		{
			continue;
		}
		if (pool->m_maxWaste <= blockSize - size)
		{
			return 0;
		}
		SlMemoryManager_SmallBlockFree* const block = pool->m_pFree;
		if (block == 0)
		{
			continue;
		}
		pool->m_pFree = block->m_pNext;
		if (m_bDebugFill)
		{
			memset(block, 0xCD, pool->m_blockSize);
		}
		++m_uUsedBlocks;
		--m_uFreeBlocks;
		m_uUsedBytes += pool->m_blockSize;
		m_uFreeBytes -= pool->m_blockSize;
		return block;
	}
	return 0;
}

// a block back on its pool's free list; false when the memory is not the manager's
bool SlMemoryManager_SmallBlock::Free(void* memory)
{
	char* const block = static_cast<char*>(memory);
	if (m_bDebugFill)
	{
		for (SlMemoryManager_SmallBlockElement* pool = m_pPools; pool != m_pPoolsEnd; ++pool)
		{
			if (block >= pool->m_pFirst && block < pool->m_pEnd)
			{
				memset(block, 0xFE, pool->m_blockSize);
				break;
			}
		}
	}
	for (SlMemoryManager_SmallBlockElement* pool = m_pPools; pool != m_pPoolsEnd; ++pool)
	{
		if (block >= pool->m_pFirst && block < pool->m_pEnd)
		{
			SlMemoryManager_SmallBlockFree* const freed = static_cast<SlMemoryManager_SmallBlockFree*>(memory);
			freed->m_pNext = pool->m_pFree;
			pool->m_pFree = freed;
			--m_uUsedBlocks;
			++m_uFreeBlocks;
			m_uUsedBytes -= pool->m_blockSize;
			m_uFreeBytes += pool->m_blockSize;
			return true;
		}
	}
	return false;
}

// every free list's blocks must lie on block boundaries inside their pool
bool SlMemoryManager_SmallBlock::CheckIntegrity(const SlMemoryManager_SmallBlock* manager)
{
	for (const SlMemoryManager_SmallBlockElement* pool = manager->m_pPools; pool != manager->m_pPoolsEnd; ++pool)
	{
		for (const SlMemoryManager_SmallBlockFree* free = pool->m_pFree; free != 0; free = free->m_pNext)
		{
			const char* const block = reinterpret_cast<const char*>(free);
			if (static_cast<unsigned int>(block - pool->m_pFirst) % pool->m_blockSize != 0 || block < pool->m_pFirst || pool->m_pEnd <= block)
			{
				if (!ValidateError())
				{
					return false;
				}
				break;
			}
		}
	}
	return true;
}
