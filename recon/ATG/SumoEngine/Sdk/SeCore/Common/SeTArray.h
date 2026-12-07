#pragma once
// Hand-written. The engine's pointer array (Wii U Se_TPointerArray<T>: the build has no other array template; every
// Se_TPointerArray<T> holds T*): count, capacity, flags (the grow step in the low half, 0x10000 the array owns its items
// (they are deleted with it), 0x20000 the storage is not the array's (never freed)), a word not set by the constructor,
// the storage, and a word the constructor clears.
// Clearing deletes the items of an owning array, frees the storage and empties the array; DeleteAll does the same
// whatever the flags. The destructor clears.
// Known from: EntityVisibilityInfo (owning SeBaseClass objects, released by its own function), EntityVisibilityManager
// (its Clear and the DeleteAll in its destructor), SeDefinitionNode's instance array, SeManagerBase's node type and
// RTTI block arrays and the FindXByTag results (Wii U FindInstancesByTag(const char*, Se_TPointerArray<SeManagedNode>&)).
// Guessed: the names of the word not set by the constructor and of the word it clears.

#include "SlMemory/Common/SlMemory.h"
#include <string.h>

template <class T>
class Se_TPointerArray
{
public:
	Se_TPointerArray() : m_allocTag(0), m_flags(0)
	{
		m_count = 0;
		m_capacity = 0;
		m_ppItems = 0;
		m_growStep = 1;
	}

	inline ~Se_TPointerArray()
	{
		Clear();
	}

	inline void Clear()
	{
		if ((m_flags & 0x10000) != 0)
		{
			for (unsigned int i = 0; i < m_count; ++i)
			{
				if (m_ppItems[i] != 0)
				{
					delete m_ppItems[i];
					m_ppItems[i] = 0;
				}
			}
			if (m_ppItems != 0 && (m_flags & 0x20000) == 0)
			{
				delete[] m_ppItems;
				m_ppItems = 0;
			}
		}
		else if (m_ppItems != 0 && (m_flags & 0x20000) == 0)
		{
			delete[] m_ppItems;
			m_ppItems = 0;
		}
		m_capacity = 0;
		m_count = 0;
	}

	inline void DeleteAll()
	{
		for (unsigned int i = 0; i < m_count; ++i)
		{
			if (m_ppItems[i] != 0)
			{
				delete m_ppItems[i];
				m_ppItems[i] = 0;
			}
		}
		if (m_ppItems != 0 && (m_flags & 0x20000) == 0)
		{
			delete[] m_ppItems;
			m_ppItems = 0;
		}
		m_count = 0;
		m_capacity = 0;
	}

	// grows the storage (aligned to 0x20) to hold capacity items; it clears (capacity - old capacity) items after
	// the count, not after the old capacity
	inline void Reserve(unsigned int capacity)
	{
		if (m_capacity < capacity)
		{
			T** const items = new (0x20) T*[capacity];
			for (unsigned int i = 0; i < m_count; ++i)
			{
				items[i] = m_ppItems[i];
			}
			memset(items + m_count, 0, (capacity - m_capacity) * sizeof(T*));
			if (m_ppItems != 0)
			{
				delete[] m_ppItems;
				m_ppItems = 0;
			}
			m_ppItems = items;
			m_capacity = capacity;
		}
	}

	// the index of value, or -1 (an array with items but no storage has none)
	inline int IndexOf(T* value) const
	{
		if (m_count == 0 || m_ppItems != 0)
		{
			for (unsigned int i = 0; i < m_count; ++i)
			{
				if (m_ppItems[i] == value)
				{
					return static_cast<int>(i);
				}
			}
		}
		return -1;
	}

	// the item equal to value, or null (an array with items but no storage has none; the item read back
	// is tested for null)
	inline T* Find(T* value) const
	{
		if (m_count == 0 || m_ppItems != 0)
		{
			for (unsigned int i = 0; i < m_count; ++i)
			{
				if (m_ppItems[i] == value)
				{
					return m_ppItems[i];
				}
			}
		}
		return 0;
	}

	// the index of the item equal to value, or -1 (descriptive name; an array with items but no
	// storage has none)
	inline int FindIndex(T* value) const
	{
		const unsigned int count = m_count;
		if (count != 0 && m_ppItems == 0)
		{
			return -1;
		}
		T* const* element = m_ppItems;
		for (unsigned int i = 0; i < count; ++i, ++element)
		{
			if (*element == value)
			{
				return static_cast<int>(i);
			}
		}
		return -1;
	}

	// removes the item at index, the last item taking its place
	inline void RemoveAtSwap(unsigned int index)
	{
		if (m_count == 0 || m_ppItems != 0)
		{
			m_ppItems[index] = m_ppItems[m_count - 1];
			m_ppItems[m_count - 1] = 0;
			--m_count;
		}
	}

	inline void Remove(T* value)
	{
		const int index = IndexOf(value);
		if (index != -1)
		{
			RemoveAtSwap(static_cast<unsigned int>(index));
		}
	}

	// appended at the end, the storage grown by the grow step when full
	inline void Add(T* value)
	{
		if (m_count == m_capacity)
		{
			Add_grow();
		}
		m_ppItems[m_count] = value;
		++m_count;
	}

	// frees the storage (unless it is not the array's) and empties the array; the items are
	// left alone whatever the flags
	inline void FreeStorage()
	{
		if (m_ppItems != 0 && (m_flags & 0x20000) == 0)
		{
			delete[] m_ppItems;
			m_ppItems = 0;
		}
		m_count = 0;
		m_capacity = 0;
	}

	void Add_grow();

	// Wii U GetSize__..Se_TPointerArray..CFv_Ui and __vc__..Se_TPointerArray..Fi_RPZ1Z
	unsigned int GetSize() const { return m_count; }
	T*& operator[](int i) const { return m_ppItems[i]; }

	// the item at the index, null past the count (the bounds-checked read the PC inlines: the count compared before
	// each read, as in WaterSplashAudioManager::Update, RemoveSplash and WaveAudio::GetClosestListenerPosition)
	T* Get(unsigned int i) const { return i < m_count ? m_ppItems[i] : 0; }

	unsigned int m_count;               // +0x0
	unsigned int m_capacity;            // +0x4
	union
	{
		unsigned int m_flags;           // +0x8
		unsigned short m_growStep;
	};
	unsigned int m_unknownC;            // +0xC
	T** m_ppItems;                      // +0x10
	unsigned int m_allocTag;           // +0x14
};

// the storage grown by the grow step (aligned to 0x20), the step then half the new capacity plus one, at most
// 0xFFFF (Wii U Se_TPointerArray<T>::Add_grow 0x02037E18 / 0x02037F30; the PC links every T's copy as one body,
// 0x0056FB30)
template <class T>
void Se_TPointerArray<T>::Add_grow()
{
	T** const items = new (0x20) T*[m_capacity + m_growStep];
	for (unsigned int i = 0; i < m_count; ++i)
	{
		items[i] = m_ppItems[i];
	}
	m_capacity += m_growStep;
	if (m_ppItems != 0)
	{
		delete[] m_ppItems;
		m_ppItems = 0;
	}
	m_ppItems = items;
	if (m_capacity > m_growStep)
	{
		const unsigned int step = (m_capacity >> 1) + 1;
		m_growStep = static_cast<unsigned short>(step);
		if (0xFFFF < step)
		{
			m_flags |= 0xFFFF;
		}
	}
}
