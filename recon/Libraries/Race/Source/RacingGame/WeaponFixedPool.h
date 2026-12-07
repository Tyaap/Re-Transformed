#pragma once
// Hand-written. WeaponFixedPool<T> (the original's name): a fixed array of items (from new[]) and its length. An item holds the
// object, the object's type (AddType's argument) and the in-use word (1 = live). The pools: WeaponManager's weapons
// (WeaponObject), its launchers (WeaponLauncherManager, WeaponLauncherBase) and GameAudioManager's weapon sounds
// (AudioFixedPoolItem). T derives from FixedPoolObjectBase<T> (the pool's create hook, its destroy hook, the destructor).
// Known: the layout, the constructor (the length, then the cleared items), the destructor (the items freed with the array
// delete), UseType and Free. Guessed: the member names.
// Not verified against the running game.
#include "SlMemory/Common/SlMemory.h"
#include "FixedPoolObjectBase.h"

template <class T>
struct WeaponFixedPoolItem
{
	// empty: no object, not in use (the type is left as it is)
	WeaponFixedPoolItem() : m_pObject(0), m_inUse(0)
	{
	}

	T* m_pObject;   // +0x0
	int m_type;     // +0x4
	int m_inUse;    // +0x8 1: taken
};

template <class T>
class WeaponFixedPool
{
public:
	typedef WeaponFixedPoolItem<T> Item;

	explicit WeaponFixedPool(int count)                                 // 0x006CDA00 (AudioFixedPoolItem)
	{
		m_poolCount = count;
		m_pSlots = new Item[count];
	}

	~WeaponFixedPool()                                                  // 0x006F0620 (folded)
	{
		delete[] m_pSlots;
	}

	// a free object of the type, taken (its create hook run); written in GameAudioManager.cpp,
	// which emits it for every pool
	T* UseType(int type);                                               // 0x006F0C20 (folded)

	// the object given back (its destroy hook run with the reason)
	void Free(T* object, unsigned int reason)                           // 0x006F9760
	{
		if (object == 0)
		{
			return;
		}
		for (int i = 0; i < m_poolCount; ++i)
		{
			if (m_pSlots[i].m_pObject == object)
			{
				m_pSlots[i].m_pObject->OnDestroy(reason);
				m_pSlots[i].m_inUse = 0;
				return;
			}
		}
	}

	// every object destroyed (its deleting destructor) and its item emptied (the map names it WeaponLauncherManager::DestroyAll,
	// whose pool is the first field)
	void DestroyAll()
	{
		for (int i = 0; i < m_poolCount; ++i)
		{
			Item& item = m_pSlots[i];
			if (item.m_pObject != 0)
			{
				delete item.m_pObject;
			}
			item.m_pObject = 0;
			item.m_inUse = 0;
		}
	}

	// an object put in the first empty item (its type cleared, left free)
	void Add(T* object)
	{
		for (int i = 0; i < m_poolCount; ++i)
		{
			if (m_pSlots[i].m_pObject == 0)
			{
				m_pSlots[i].m_pObject = object;
				m_pSlots[i].m_type = 0;
				return;
			}
		}
	}

	// the next object in use from *index on (*index moves past it; a miss leaves it alone).
	// The signature is the original's.
	unsigned int GetNextInUseObject(unsigned int* index, FixedPoolObjectBase<T>** object) const
	{
		for (int i = *index; i < m_poolCount; ++i)
		{
			if (m_pSlots[i].m_inUse == 1)
			{
				*index = i + 1;
				*object = m_pSlots[i].m_pObject;
				return 1;
			}
		}
		return 0;
	}

	Item* m_pSlots;     // +0x0
	int m_poolCount;    // +0x4
};
