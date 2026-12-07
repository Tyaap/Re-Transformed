#pragma once
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"
// Hand-written (docs/Overrides.csv: hand). The particle libraries' array of pointers: the items, their count
// and room, and the step it grows by when full; its storage comes from the particle allocator.
// Known: the layout (0x20 apart wherever it is embedded), the methods named by hand, and the destructor (its
// body is expanded in SlInstanceParticleAffector's destructor). Assumed: the member names. Not verified
// against the running game.

#include "SlParticle/Common/SlParticleAllocator.h"

class SePointerArray
{
public:
	SePointerArray() : m_uCount(0), m_uCapacity(0), m_uGrowBy(0x10), m_unknown14(0xADADADAD) {}

	// the storage given back, empty
	~SePointerArray()                                               // 0x0061CAC0
	{
		if (m_ppData != 0)
		{
			g_SlParticleAllocator.m_pFree(m_ppData);
			m_ppData = 0;
		}
		m_uCount = 0;
		m_uCapacity = 0;
	}

	// an item's index by a pointer walk, -1 when absent (AddUnique's users test the result against -1). Name
	// guessed
	int Find(const void* item) const
	{
		if (m_ppData != 0)
		{
			int index = 0;
			for (void** at = m_ppData; at != m_ppData + m_uCount; ++at, ++index)
			{
				if (*at == item)
				{
					return index;
				}
			}
		}
		return -1;
	}

	// an item added at the end, the storage grown by its step when full (in line at every site). Name guessed
	void Add(void* item)
	{
		if ((m_uCount < m_uCapacity || Add_grow() != 0) && m_uCount < m_uCapacity)
		{
			m_ppData[m_uCount] = item;
			++m_uCount;
		}
	}
	int Add_grow();                                                 // 0x0051E680
	void Remove(void* item);                                        // 0x0051EF80
	void Reserve(unsigned int capacity);                            // 0x0061CAF0

	SeWeakPtr<void*> m_ppData;      // +0x00 (8 bytes)
	unsigned int m_uCount;                  // +0x08
	unsigned int m_uCapacity;               // +0x0C
	unsigned int m_uGrowBy;                 // +0x10
	unsigned int m_unknown14;              // +0x14
	char m_unknown18[0x8];
};
