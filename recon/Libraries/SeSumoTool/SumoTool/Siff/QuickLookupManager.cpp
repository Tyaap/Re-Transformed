// Puts a scene object into the quick lookup table that has a slot for its name hash: the
// libraries form a chain; each has a hash table of {key, object} pairs;
// the first table whose slot for the object's hash already holds that hash gets the object
// pointer stored there. The object's hash is the first word of its record.
// The table layout names are
// descriptive (the table layout is read from the indexing: word 0 the bucket count, word 1 the
// seed, then {key, value} pairs from word 2 with the value at word 3).
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include "QuickLookupManager.h"
#include "SiffKeyFrame.h"

QuickLookupManager g_quicklook_manager;                                   // 0x00EC1F4C

void QuickLookupManager::RegisterQuickLookupLibrary(Siff::QuickLookup::Header* header)
{
	m_libraries.InsertStart(header);
}

void QuickLookupManager::UnregisterQuickLookupLibrary(Siff::QuickLookup::Header* header)
{
	m_libraries.Remove(header);
}

void QuickLookupManager::LinkObjectToQuickList(CObjectEntry* object)
{
	if (object == 0)
	{
		return;
	}

	for (const Siff::QuickLookup::Header* node = m_libraries.m_pHead; node != 0; node = node->m_pNext)
	{
		unsigned int* const table = node->m_pTable;
		if (table == 0)
		{
			continue;
		}

		const unsigned int hash = object->m_pTableEntry->m_id;
		const unsigned int buckets = table[0];
		const unsigned int bucket = (table[((table[1] ^ hash) % buckets) * 2 + 2] ^ hash) % buckets;
		if (table[bucket * 2 + 3] == hash)
		{
			table[bucket * 2 + 3] = reinterpret_cast<unsigned int>(object);
			return;
		}
	}
}