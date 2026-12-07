#pragma once
// Hand-written. The small block manager's tables (SlMemoryManager_SmallBlock.cpp):
//   - SlMemoryManager_SmallBlockSize: one entry of the sizes table a heap binds the manager with
//     (the block size, how many blocks, the most an allocation may waste);
//   - SlMemoryManager_SmallBlockElement: the pool record the manager keeps per size at the end of its
//     memory (SlMemoryManager_SmallBlock::m_pPools .. m_pPoolsEnd): the blocks' range, their size,
//     the waste limit and the free list;
//   - SlMemoryManager_SmallBlockFree: a free block, holding the next free block of its pool.

class SlMemoryManager_SmallBlockSize
{
public:
	unsigned int m_blockSize;   // +0x0
	unsigned int m_blockCount;  // +0x4
	unsigned int m_maxWaste;    // +0x8
};

struct SlMemoryManager_SmallBlockFree
{
	SlMemoryManager_SmallBlockFree* m_pNext;    // +0x0
};

struct SlMemoryManager_SmallBlockElement
{
	char* m_pFirst;                             // +0x0 the first block
	char* m_pEnd;                               // +0x4 past the last block
	unsigned int m_blockSize;                   // +0x8
	unsigned int m_maxWaste;                    // +0xC
	SlMemoryManager_SmallBlockFree* m_pFree;    // +0x10

	char* Init(char* memory, const SlMemoryManager_SmallBlockSize& size);    // no PC copy (in line in Bind)
	void Clear();                                                             // no PC copy (in line in Bind)
};
