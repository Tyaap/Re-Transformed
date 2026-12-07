#pragma once
// Hand-written: the scene sort list (0x20 bytes from the scene allocator). Entries are 0x10 bytes:
// an 8-byte sort key, the renderable and a word of its data. The platform part (+0x18) sorts the
// indices of the entries by a radix sort of the keys a byte at a time, passing them back and
// forth between the two index buffers. What does not fit is counted (+0x1C) and written to a
// spare entry instead.
// Known: every field from the constructor, Init, the destructor, the sort and the gatherers.
// Guessed: the names. Not verified against the running game.
#include <string.h>

class SlSceneEntity;
class SlSceneSortList;

struct SlSceneSortEntry
{
	union
	{
		unsigned int m_key[2];              // +0x00 the low word sorts first
		float m_depthKey;                   // +0x00 the low word as a depth
		unsigned char m_keyBytes[8];
		unsigned __int64 m_sortKey;         // the two words as one: high word = layer, low = depth/model
	};
	SlSceneEntity* m_pEntity;             // +0x08
	unsigned int m_data;                    // +0x0C

	// a draw's key: opaque things front to back, others back to front (layer + 0x80 high, depth low)
	static unsigned __int64 MakeKey(int opaque, int layer, float depth);  // 0x0045FEC0
};

inline unsigned __int64 SlSceneSortEntry::MakeKey(int opaque, int layer, float depth)
{
	const float key = opaque == 0 ? depth + 1e6f : 1e6f - depth;
	unsigned int bits;
	memcpy(&bits, &key, sizeof(bits));
	return static_cast<unsigned __int64>(static_cast<unsigned int>(layer + 0x80)) << 32 | bits;
}

class SlSceneSortList_Platform
{
public:
	void Sort();                                                        // 0x0064E840

	SlSceneSortList* m_pOwner;            // +0x00 the list this is part of
};

class SlSceneSortList
{
public:
	static SlSceneSortEntry m_sDummySortEntry;  // 0x00BC69A8
	SlSceneSortList();                                                  // 0x0062AF50
	~SlSceneSortList();                                                 // 0x0062B040
	void Init(unsigned int capacity);                                   // 0x0062B080
	void RadixPass(int byte, const unsigned int* from, unsigned int* to);   // 0x0062AF70

	// the next entry, or the spare one (counted) when the list is full
	SlSceneSortEntry* Add();
	// the entry at a place in the gathered (unsorted) order, none past the end
	SlSceneSortEntry* GetEntry(unsigned int index) const
	{
		return index < m_count ? &m_pEntries[index] : 0;
	}
	// the entry at a place in the sorted order, none past the end
	SlSceneSortEntry* GetSorted(unsigned int place) const
	{
		return place < m_count ? &m_pEntries[m_pIndices[place]] : 0;
	}

	unsigned int m_capacity;                // +0x00
	unsigned int m_count;                   // +0x04
	unsigned int m_highWater;               // +0x08 the most entries a frame has used
	SlSceneSortEntry* m_pEntries;         // +0x0C
	unsigned int* m_pIndices;               // +0x10
	unsigned int* m_pScratch;               // +0x14
	SlSceneSortList_Platform m_platform;  // +0x18
	unsigned int m_overflow;                // +0x1C entries that did not fit
};

inline SlSceneSortEntry* SlSceneSortList::Add()
{
	if (m_count < m_capacity)
	{
		++m_count;
		return &m_pEntries[m_count - 1];
	}
	++m_overflow;
	return &SlSceneSortList::m_sDummySortEntry;
}
