#include "SlMemory/Common/SlMemory.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/TextManager.h"

void SiffTextManager::RegisterTextPack(Siff::Text::Header* header, const char* name)
{
	m_textPacks.InsertStart(header);
}

void SiffTextManager::UnregisterTextPack(Siff::Text::Header* header)
{
	m_textPacks.Remove(header);
}

const char* SiffTextManager::GetString(unsigned int hash) const
{
	const char* result = 0;
	const Siff::Text::Header* table = m_textPacks.m_pHead;

	while (table != 0 && result == 0)
	{
		const unsigned int bucket = (table->m_pStarts[hash % table->m_buckets] ^ hash) % table->m_buckets;
		if (hash == table->m_pEntries[bucket].m_hash)
		{
			result = table->m_pEntries[bucket].m_pString;
		}
		else
		{
			result = 0;
		}
		table = table->m_pNext;
	}
	return result;
}

SiffTextManager::~SiffTextManager()
{
}
