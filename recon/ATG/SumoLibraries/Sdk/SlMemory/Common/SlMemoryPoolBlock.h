// A block of SlMemoryManager_SeparateListWithTagPool: every block is on the address-ordered list of
// the pool; those with free bytes behind their used bytes are also on the free list.
#pragma once

struct SlMemoryPoolBlock
{
	SlMemoryPoolBlock* m_pNext;       // +0x00 in address order
	SlMemoryPoolBlock* m_pPrev;       // +0x04
	SlMemoryPoolBlock* m_pNextFree;   // +0x08
	SlMemoryPoolBlock* m_pPrevFree;   // +0x0C
	char m_unknown10[4];
	unsigned int m_usedSize;            // +0x14
	unsigned int m_address;             // +0x18
	unsigned int m_freeSize;            // +0x1C
};
