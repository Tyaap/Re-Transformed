#include "SlMemory/Common/SlMemory.h"
#include "SlSceneSortList.h"
#include "SlSceneTask.h"
#include "SlSceneAllocator.h"

// The list is in SlSceneSortList.h: its indices are sorted by a radix sort of the entries' keys a
// byte at a time, passing back and forth between the two index buffers (eight passes, so they end
// where they started).

SlSceneSortEntry SlSceneSortList::m_sDummySortEntry;                              // 0x00BC69A8

// an empty list (no capacity, no entries) whose platform part points back to it
SlSceneSortList::SlSceneSortList()
{
	m_capacity = 0;
	m_count = 0;
	m_highWater = 0;
	m_pEntries = 0;
	m_platform.m_pOwner = this;
}

// one byte of the keys: the indices counted per byte value, then placed in order
void SlSceneSortList::RadixPass(int byte, const unsigned int* from, unsigned int* to)
{
	unsigned int offsets[0x100];
	for (int i = 0; i < 0x100; ++i)
	{
		offsets[i] = 0;
	}
	const SlSceneSortEntry* const entries = m_pEntries;
	const unsigned int count = m_count;
	for (unsigned int i = 0; i < count; ++i)
	{
		++offsets[entries[i].m_keyBytes[byte]];
	}
	unsigned int total = 0;
	for (int i = 0; i < 0x100; ++i)
	{
		const unsigned int here = offsets[i];
		offsets[i] = total;
		total += here;
	}
	for (unsigned int i = 0; i < count; ++i)
	{
		const unsigned int index = from[i];
		to[offsets[entries[index].m_keyBytes[byte]]++] = index;
	}
}

SlSceneSortList::~SlSceneSortList()
{
	if (m_pEntries != 0)
	{
		g_SlSceneAllocator.m_pFree(m_pEntries);
	}
	if (m_pIndices != 0)
	{
		g_SlSceneAllocator.m_pFree(m_pIndices);
	}
	if (m_pScratch != 0)
	{
		g_SlSceneAllocator.m_pFree(m_pScratch);
	}
}

// room for `capacity` entries and both index buffers
void SlSceneSortList::Init(unsigned int capacity)
{
	m_pEntries = static_cast<SlSceneSortEntry*>(g_SlSceneAllocator.m_pAllocLow(capacity << 4, 0x80));
	m_pIndices = static_cast<unsigned int*>(g_SlSceneAllocator.m_pAllocLow(capacity * 4, 0x80));
	m_pScratch = static_cast<unsigned int*>(g_SlSceneAllocator.m_pAllocLow(capacity * 4, 0x80));
	m_capacity = capacity;
}
