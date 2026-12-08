#include "KeyFrameManager.h"

// the table belongs to the load set's file: only forgotten
KeyFrameManager::~KeyFrameManager()
{
	if (m_pEntries != 0)
	{
		m_count = 0;
		m_pEntries = 0;
	}
}

// Binary search of the key frame table (m_count entries, sorted by their name hash) for `hash`;
// returns the entry or 0.
CKeyFrameEntry* KeyFrameManager::GetKeyFrameEntry(unsigned int hash) const
{
	if (m_count > 0)
	{
		int high = m_count - 1;
		int low = 0;
		while (low <= high)
		{
			const int middle = (high - low) / 2 + low;
			CKeyFrameEntry* const entry = &m_pEntries[middle];
			const unsigned int entryHash = entry->m_hash;
			if (entryHash < hash)
			{
				low = middle + 1;
			}
			else if (entryHash <= hash)
			{
				return entry;
			}
			else
			{
				high = middle - 1;
			}
		}
	}
	return 0;
}
