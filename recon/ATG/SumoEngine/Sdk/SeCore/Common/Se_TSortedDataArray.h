#pragma once
// Se_TSortedDataArray<T>: a Se_TDataArray with an index list that orders the elements (hand-written).
// Sort fills the index list and bubble-sorts it with the elements' CompareLessThan (the original's
// StackDlg::CompareLessThan and OcclusionSound::CompareLessThan: true when the earlier element must move
// behind the later one); while sorted (flag bit 0) At and RemoveAt go through the index list.
// Users: PopUpManager's dialog queue, AudioOcclusionManager's sounds (0x28 bytes each).
// Guessed: the template's name and its member names (it is all inline; no symbol of its own).
// Not verified against the running game.
#include "SeCore/Common/Se_TDataArray.h"

template <class T>
class Se_TSortedDataArray : public Se_TDataArray<T>
{
public:
	enum
	{
		kFlag_Sorted = 1
	};

	Se_TSortedDataArray() : m_indexCapacity(0), m_index(0)
	{
	}

	~Se_TSortedDataArray()
	{
		delete[] m_index;
	}

	// the index list sorted (a bubble sort)
	inline void Sort()
	{
		if (this->m_count == 0)
		{
			return;
		}
		if (m_indexCapacity < this->m_capacity)
		{
			delete[] m_index;
			m_indexCapacity = this->m_capacity;
			m_index = new unsigned int[m_indexCapacity];
		}
		for (unsigned int i = 0; i < this->m_count; ++i)
		{
			m_index[i] = i;
		}
		for (unsigned int n = this->m_count; n != 0; --n)
		{
			int swapped = 0;
			for (unsigned int j = 1; j < n; ++j)
			{
				unsigned int* const index = &m_index[j];
				const unsigned int later = *index;
				if (this->m_pData[index[-1]].CompareLessThan(this->m_pData[later]))
				{
					const unsigned int earlier = index[-1];
					index[-1] = later;
					m_index[j] = earlier;
					swapped = 1;
				}
			}
			if (swapped == 0)
			{
				break;
			}
		}
		this->m_flagsWord |= kFlag_Sorted;
	}

	// the i-th element, in sorted order while the index list is valid
	inline T& At(unsigned int i)
	{
		return (this->m_flagsWord & kFlag_Sorted) == 0 ? this->m_pData[i] : this->m_pData[m_index[i]];
	}

	// the i-th element (in At's order) swap-removed, the index list sorted again
	inline void RemoveAt(unsigned int i)
	{
		const unsigned int k = (this->m_flagsWord & kFlag_Sorted) == 0 ? i : m_index[i];
		T* const last = &this->m_pData[this->m_count - 1];
		if (k != this->m_count - 1)
		{
			new (&this->m_pData[k]) T(*last);
		}
		--this->m_count;
		Sort();
	}

	unsigned int m_unknown18;        // +0x18
	unsigned int m_unknown1C;        // +0x1C
	unsigned int m_indexCapacity;    // +0x20
	unsigned int* m_index;           // +0x24
};
