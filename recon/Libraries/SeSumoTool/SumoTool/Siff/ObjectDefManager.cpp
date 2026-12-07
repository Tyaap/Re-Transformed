#include "Libraries/SeSumoTool/SumoTool/Siff/SiffLoader.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectDefManager.h"

// the definition with that hash, or null: each library (newest first) looks it up with its
// two-level hash
Siff::Object::TableEntry* SiffObjectDefManager::GetObjectDef(unsigned int hash) const
{
	Siff::Object::TableEntry* found = 0;
	for (const Siff::Object::Header* library = m_libraries.m_pHead; library != 0 && found == 0; library = library->m_pNext)
	{
		const unsigned int count = library->m_count;
		Siff::Object::TableEntry* const entry = &library->m_pEntries[(library->m_pDisplacements[hash % count] ^ hash) % count];
		found = entry->m_id == hash ? entry : 0;
	}
	return found;
}

void SiffObjectDefManager::UnregisterObjectDefLibrary(Siff::Object::Header* library)
{
	m_libraries.Remove(library);
}

// a library put first in the load set's list, its definitions pointing at the load set
void SiffObjectDefManager::RegisterObjectDefLibrary(Siff::Object::Header* library, SiffLoadSet* loadSet)
{
	if (loadSet == 0)
	{
		return;
	}
	m_libraries.InsertStart(library);
	Siff::Object::TableEntry* const entries = library->m_pEntries;
	for (unsigned int i = 0; i < library->m_count; ++i)
	{
		entries[i].m_pLoadSet = loadSet;
	}
}

SiffObjectDefManager::~SiffObjectDefManager()
{
}
