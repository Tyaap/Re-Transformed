#pragma once
// Se_TDataArray<T>: the engine's growable array of objects (hand-written).
// Known from the original's symbols: the name and Add (returning the new index), GetSize,
// GetItemPtr, operator[], the constructor and destructor.
// Layout (0x18 bytes; StatManager's stats and the Doppler calculator's sounds): the count, the
// capacity, a 16-bit flag field (0x4000: the storage is borrowed and never freed), the 16-bit grow
// step (half the capacity plus one after each growth, saturating at 0xFFFF), an unknown word, the
// storage and another unknown word. Storage is array new 16-byte aligned from the global allocator;
// growing copy-constructs the elements into the new block and destroys the old ones.
// Member and method names other than the original's ones are descriptive. Not verified against the
// running game.
#include "SlMemory/Common/SlMemory.h"
#include <new>

template <class T>
class Se_TDataArray
{
public:
	enum
	{
		kFlag_BorrowedStorage = 0x4000
	};

	Se_TDataArray() : m_count(0), m_capacity(0), m_pData(0), m_allocTag(0)
	{
		m_flagsWord = 0;
		m_growStep = 1;
	}

	// a copy with storage of its own (the same capacity, the borrowed flag dropped), the elements
	// copy-constructed into it (as in SeAppCmdLineArg's copy).
	inline Se_TDataArray(const Se_TDataArray& other) : m_count(other.m_count), m_capacity(other.m_capacity)
	{
		m_flagsWord = other.m_flagsWord;
		m_pData = 0;
		m_allocTag = 0;
		m_flagsWord &= ~kFlag_BorrowedStorage;
		if (m_capacity != 0)
		{
			T* const storage = reinterpret_cast<T*>(new (0x10) char[m_capacity * sizeof(T)]);
			if (m_pData != storage)
			{
				m_pData = storage;
			}
			T* to = m_pData;
			const T* from = other.m_pData;
			for (unsigned int i = other.m_count; i != 0; --i)
			{
				new (to) T(*from);
				++to;
				++from;
			}
		}
	}

	// inlined into its owners' destructors (an out-of-line copy remains for unwinding)
	inline ~Se_TDataArray()
	{
		Clear();
	}

	// every element destroyed and the storage given back
	inline void Clear()
	{
		T* item = m_pData;
		for (unsigned int i = m_count; i != 0; --i)
		{
			item->~T();
			++item;
		}
		if (m_pData != 0 && (m_flagsWord & kFlag_BorrowedStorage) == 0)
		{
			delete[] reinterpret_cast<char*>(m_pData);
		}
		if (m_pData != 0)
		{
			m_pData = 0;
		}
		m_capacity = 0;
		m_count = 0;
	}

	inline const T& operator[](unsigned int index) const
	{
		return m_pData[index];
	}

	inline unsigned int GetSize() const
	{
		return m_count;
	}

	inline T* GetItemPtr(unsigned int index)
	{
		return &m_pData[index];
	}

	inline T& operator[](unsigned int index)
	{
		return m_pData[index];
	}

	// every element destroyed and the array emptied (the storage kept)
	inline void DestroyAll()
	{
		T* item = m_pData;
		for (unsigned int i = m_count; i != 0; --i)
		{
			item->~T();
			++item;
		}
		m_count = 0;
	}

	// the element at index removed: the last one moves into its place
	inline void RemoveAtSwap(unsigned int index)
	{
		T* const last = &m_pData[m_count - 1];
		T* const item = &m_pData[index];
		item->~T();
		if (index != m_count - 1)
		{
			new (&m_pData[index]) T(*last);
			last->~T();
		}
		--m_count;
	}

	// room for `capacity` elements: the contents copied into a new block, the old one freed
	inline void Reserve(unsigned int capacity)
	{
		if (m_capacity >= capacity)
		{
			return;
		}
		T* const storage = reinterpret_cast<T*>(new (0x10) char[capacity * sizeof(T)]);
		const int count = static_cast<int>(m_count);
		const T* from = m_pData;
		T* to = storage;
		for (int i = 0; i < count; ++i)
		{
			new (to) T(*from);
			++to;
			++from;
		}
		T* item = m_pData;
		for (unsigned int i = m_count; i != 0; --i)
		{
			item->~T();
			++item;
		}
		if (m_pData != 0)
		{
			delete[] reinterpret_cast<char*>(m_pData);
		}
		if (m_pData != storage)
		{
			m_pData = storage;
		}
		m_capacity = capacity;
	}

	// the item appended (growing by the grow step when full); its index returned
	inline unsigned int Add(const T& item)
	{
		if (m_count == m_capacity)
		{
			Reserve(m_capacity + m_growStep);
			if (m_growStep < m_capacity)
			{
				const unsigned int step = (m_capacity >> 1) + 1;
				m_growStep = step;
				if (step > 0xFFFF)
				{
					m_growStep = 0xFFFF;
				}
			}
		}
		new (&m_pData[m_count]) T(item);
		return m_count++;
	}

	// an item appended default-initialised (a POD item is left as the storage holds it), growing as
	// Add(const T&) does; its index returned (Wii U AddWindowCallback 0x02134AF4 in line: no element
	// stores, only the count; name guessed)
	inline unsigned int Add()
	{
		if (m_count == m_capacity)
		{
			Reserve(m_capacity + m_growStep);
			if (m_growStep < m_capacity)
			{
				const unsigned int step = (m_capacity >> 1) + 1;
				m_growStep = step;
				if (step > 0xFFFF)
				{
					m_growStep = 0xFFFF;
				}
			}
		}
		new (&m_pData[m_count]) T;
		return m_count++;
	}

	unsigned int m_count;         // +0x00
	unsigned int m_capacity;      // +0x04
	union
	{
		unsigned int m_flagsWord;     // +0x08 (cleared as one word)
		struct
		{
			unsigned int m_flags : 16;    // +0x08
			unsigned int m_growStep : 16; // +0x0A
		};
	};
	unsigned int m_unknownC;     // +0x0C
	T* m_pData;                   // +0x10
	unsigned int m_allocTag;     // +0x14
};
