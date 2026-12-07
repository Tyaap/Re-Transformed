// after it, named from the original's symbols.
// Selects the furniture set (the second argument is not used on PC). The classes are in TrackSideObjects.h.
#include "TrackSideObjects.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"

void TrackSideObjectManager::UseFurnitureSet(::eFurnitureSet set, SeInstanceNode* parent)
{
	if (static_cast<int>(set) != m_currentSet)
	{
		m_currentSet = static_cast<int>(set);
	}
}

// the node dropped, the entries deleted and the array emptied
void GtiClubFurnitureInstance::Reset()
{
	m_node = 0;
	for (unsigned int i = 0; i < m_entries.GetSize(); ++i)
	{
		delete m_entries[i];
	}
	m_entries.FreeStorage();
}

GtiClubFurnitureInstance::~GtiClubFurnitureInstance()
{
	Reset();
}

// every set's instances reset and the definitions' nodes released inline (the first seven: one per set)
TrackSideObjectManager::~TrackSideObjectManager()
{
	for (int i = 0; i < 7; ++i)
	{
		for (int j = 0; j < 9; ++j)
		{
			m_sets[i].m_instances[j].Reset();
		}
		m_defs[i].m_first.Release();
		m_defs[i].m_second.Release();
	}
	m_loaded = 0;
	m_currentSet = 7;
}

TrackSideObjectManager::TrackSideObjectManager()
{
	m_loaded = 0;
	m_currentSet = 7;
}

void TrackSideObjectManager::Update(float)
{
}
