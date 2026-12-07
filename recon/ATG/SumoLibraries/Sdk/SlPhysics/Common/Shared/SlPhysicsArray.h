#pragma once
// Hand-written. The physics library's growable arrays: { data, count, capacity }, storage from
// SlPhysicsAllocator (16-byte aligned).
// The 4-byte element add, shared by the collision world's free unique
// ids (+0x68), the result pair manager's (+0x30) and the sweep and prune's (+0x38): adding grows
// an empty array to 32 elements and a full one to twice its size, keeping the contents.
// SlCoreArray<T> is the original's name (Wii U symbols: SlCoreArray<SAPBox>::operator[] 02EA6DC8,
// SlConstraintBallSocket::SetupSolve takes SlCoreArray<SlPhysicsSolverConstraint>&); the members' names are descriptive.
#include <new>
#include <string.h>

// The physics allocator (docs/Overrides.csv: hand): its hooks ms_pAllocateFunc / ms_pFreeFunc.
// Construct<T> (named by the original's symbols) makes a T in 16-byte aligned memory from it.
class SlPhysicsAllocator
{
public:
	static void* (*ms_pAllocateFunc)(unsigned int size, unsigned int alignment);  // 0x00BC1344
	static void (*ms_pFreeFunc)(void* memory);                                   // 0x00BC1348

	template <typename T>
	static T* Construct()
	{
		void* const memory = ms_pAllocateFunc(sizeof(T), 0x10);
		return new (memory) T();
	}

	template <typename T, typename A>
	static T* Construct(A& arg)
	{
		void* const memory = ms_pAllocateFunc(sizeof(T), 0x10);
		return new (memory) T(arg);
	}

	// a T made by Construct destroyed (through its destructor, virtual where T's is) and its
	// memory given back; nothing for none
	// objects made in one block: each destroyed, then the block freed (0x0043A910 for SlCollisionResult)
	template <typename T>
	static void DestructArray(T* objects, unsigned int count)
	{
		if (objects != 0)
		{
			for (unsigned int i = 0; i < count; ++i)
			{
				objects[i].~T();
			}
			ms_pFreeFunc(objects);
		}
	}

	template <typename T>
	static void Destruct(T* object)
	{
		if (object != 0)
		{
			object->~T();
			ms_pFreeFunc(object);
		}
	}
};

// The physics library's array of T: { data, count, capacity }.
// growing moves the contents to a new block from SlPhysicsAllocator.
template <typename T>
struct SlCoreArray
{
	T* m_pData;
	unsigned int m_count;
	unsigned int m_capacity;

	SlCoreArray() : m_pData(0), m_count(0), m_capacity(0) {}

	// the owners' destructors destroy each array as a member: every element (up to the capacity)
	// destroyed, then the block freed and the array emptied
	~SlCoreArray()
	{
		SlPhysicsAllocator::DestructArray(m_pData, m_capacity);
		m_count = 0;
		m_capacity = 0;
		m_pData = 0;
	}

	// the block freed and the array emptied
	void Free()
	{
		if (m_pData != 0)
		{
			SlPhysicsAllocator::ms_pFreeFunc(m_pData);
		}
		m_count = 0;
		m_capacity = 0;
		m_pData = 0;
	}

	// room for at least the capacity: the new elements constructed, the contents kept
	void Reserve(unsigned int capacity)
	{
		if (capacity <= m_capacity)
		{
			return;
		}
		T* const storage = static_cast<T*>(SlPhysicsAllocator::ms_pAllocateFunc(capacity * sizeof(T), 0x10));
		for (unsigned int i = m_capacity; i < capacity; ++i)
		{
			new (&storage[i]) T;
		}
		if (m_pData != 0)
		{
			memcpy(storage, m_pData, m_capacity * sizeof(T));
			if (m_pData != 0)
			{
				SlPhysicsAllocator::ms_pFreeFunc(m_pData);
			}
		}
		m_pData = storage;
		m_capacity = capacity;
	}

	// a value added at the end: an empty array grows to 32 elements, a full one to twice its size
	// (pointer arrays also have Append, the by-value form the PC keeps out of line: SlCoreArray<T *>);
	// defined in SlCollisionWorld.cpp, for the free-id arrays
	void PushBack(const T& value);

	// an element added at the end (as the storage has it), its index; growing as PushBack does
	unsigned int Add()
	{
		if (m_capacity == 0)
		{
			Reserve(0x20);
		}
		else if (m_count >= m_capacity)
		{
			Reserve(m_capacity * 2);
		}
		++m_count;
		return m_count - 1;
	}

	T& operator[](unsigned int index) { return m_pData[index]; }
	const T& operator[](unsigned int index) const { return m_pData[index]; }
};

// The array of pointers: the same storage (a
// by-value T cannot be a member of the general array, whose elements are 16-aligned). Names descriptive.
template <typename T>
struct SlCoreArray<T*>
{
	T** m_pData;
	unsigned int m_count;
	unsigned int m_capacity;

	SlCoreArray() : m_pData(0), m_count(0), m_capacity(0) {}

	// the owners' destructors destroy each array as a member: every element (up to the capacity)
	// destroyed, then the block freed and the array emptied
	~SlCoreArray()
	{
		SlPhysicsAllocator::DestructArray(m_pData, m_capacity);
		m_count = 0;
		m_capacity = 0;
		m_pData = 0;
	}

	// the block freed and the array emptied
	void Free()
	{
		if (m_pData != 0)
		{
			SlPhysicsAllocator::ms_pFreeFunc(m_pData);
		}
		m_count = 0;
		m_capacity = 0;
		m_pData = 0;
	}

	// room for at least the capacity: the new elements constructed, the contents kept
	void Reserve(unsigned int capacity)
	{
		if (capacity <= m_capacity)
		{
			return;
		}
		T** const storage = static_cast<T**>(SlPhysicsAllocator::ms_pAllocateFunc(capacity * sizeof(T*), 0x10));
		for (unsigned int i = m_capacity; i < capacity; ++i)
		{
			new (&storage[i]) T*;
		}
		if (m_pData != 0)
		{
			memcpy(storage, m_pData, m_capacity * sizeof(T*));
			if (m_pData != 0)
			{
				SlPhysicsAllocator::ms_pFreeFunc(m_pData);
			}
		}
		m_pData = storage;
		m_capacity = capacity;
	}

	// a value added at the end: an empty array grows to 32 elements, a full one to twice its size
	// (pointer arrays use Append below, the by-value form the PC keeps out of line)
	void PushBack(T* const& value)
	{
		if (m_capacity == 0)
		{
			Reserve(0x20);
		}
		else if (m_count >= m_capacity)
		{
			Reserve(m_capacity * 2);
		}
		m_pData[m_count++] = value;
	}

	// unordered removal of the first element equal to the value: the last element takes its slot;
	// the removed element, none when the value is not there.
	T* Remove(T* value)
	{
		for (unsigned int i = 0; i < m_count; ++i)
		{
			if (m_pData[i] == value)
			{
				T* const removed = m_pData[i];
				m_pData[i] = m_pData[m_count - 1];
				m_pData[m_count - 1] = removed;
				--m_count;
				return removed;
			}
		}
		return 0;
	}

	// a pointer added at the end, growing as PushBack does (the SlXMLAttribute array's copy takes the
	// array).
	void Append(T* value)
	{
		if (m_capacity == 0)
		{
			Reserve(0x20);
		}
		else if (m_count >= m_capacity)
		{
			Reserve(m_capacity * 2);
		}
		m_pData[m_count++] = value;
	}

	// an element added at the end (as the storage has it), its index; growing as PushBack does
	unsigned int Add()
	{
		if (m_capacity == 0)
		{
			Reserve(0x20);
		}
		else if (m_count >= m_capacity)
		{
			Reserve(m_capacity * 2);
		}
		++m_count;
		return m_count - 1;
	}

	T*& operator[](unsigned int index) { return m_pData[index]; }
	T* const& operator[](unsigned int index) const { return m_pData[index]; }
};
