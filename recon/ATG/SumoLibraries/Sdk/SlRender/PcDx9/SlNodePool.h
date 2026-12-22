#pragma once
// A fixed pool of equal-sized nodes carved out of one block, and the STL allocator that takes a container's nodes from
// it (the render device's listener map; the scene task list, SlSceneTaskList.h, keeps its own copy). An empty pool hands
// out null. Guessed: every name.
#include <new>
#include <stddef.h>

// a std::map or std::multimap node's layout, for the size of a pool's nodes: three links, the colour and nil flags, the value
template <class Value>
struct SlTreeNodeLayout
{
	void* m_links[3];
	char m_flags[2];
	Value m_value;
};

// a std::list node's: two links, the value
template <class Value>
struct SlListNodeLayout
{
	void* m_links[2];
	Value m_value;
};

// a free node: the next free one is kept in its first word
struct SlNodePoolLink
{
	SlNodePoolLink* m_pNext;
};

struct SlNodePool
{
	unsigned int m_nodeSize; // +0x0
	unsigned int m_capacity; // +0x4
	unsigned int m_used; // +0x8
	unsigned int m_peak; // +0xC
	SlNodePoolLink* m_pFree; // +0x10
	SlNodePoolLink* m_pBegin; // +0x14
	SlNodePoolLink* m_pEnd; // +0x18

	// the pool over a block of capacity nodes of nodeSize bytes, every node free
	void Init(void* block, unsigned int nodeSize, unsigned int capacity)
	{
		SlNodePoolLink* const first = static_cast<SlNodePoolLink*>(block);
		m_nodeSize = nodeSize;
		m_capacity = capacity;
		m_used = 0;
		m_peak = 0;
		SlNodePoolLink* const end = NodeAt(first, nodeSize, capacity);
		m_pBegin = first;
		m_pEnd = end;
		SlNodePoolLink* node = first;
		for (unsigned int i = capacity - 1; i != 0; --i)
		{
			SlNodePoolLink* const next = NodeAt(node, nodeSize, 1);
			node->m_pNext = next;
			node = next;
		}
		NodeAt(end, nodeSize, -1)->m_pNext = 0;
		m_pFree = first;
	}

	void* Alloc()
	{
		SlNodePoolLink* const node = m_pFree;
		if (node != 0)
		{
			m_pFree = node->m_pNext;
			++m_used;
			if (m_used > m_peak)
			{
				m_peak = m_used;
			}
		}
		return node;
	}

	void Free(void* memory)
	{
		if (memory != 0)
		{
			SlNodePoolLink* const node = static_cast<SlNodePoolLink*>(memory);
			node->m_pNext = m_pFree;
			--m_used;
			m_pFree = node;
		}
	}

	static SlNodePoolLink* NodeAt(SlNodePoolLink* node, unsigned int nodeSize, int count)
	{
		return reinterpret_cast<SlNodePoolLink*>(reinterpret_cast<char*>(node) + static_cast<int>(nodeSize) * count);
	}
};

// an STL allocator over an SlNodePool (one node per allocation)
template <class T>
class SlNodePoolAllocator
{
public:
	typedef T value_type;
	typedef T* pointer;
	typedef const T* const_pointer;
	typedef T& reference;
	typedef const T& const_reference;
	typedef size_t size_type;
	typedef ptrdiff_t difference_type;

	template <class U>
	struct rebind
	{
		typedef SlNodePoolAllocator<U> other;
	};

	explicit SlNodePoolAllocator(SlNodePool* pool) : m_pPool(pool) {}
	template <class U>
	SlNodePoolAllocator(const SlNodePoolAllocator<U>& other) : m_pPool(other.m_pPool) {}

	pointer address(reference value) const { return &value; }
	const_pointer address(const_reference value) const { return &value; }
	pointer allocate(size_type) { return static_cast<pointer>(m_pPool->Alloc()); }
	void deallocate(pointer memory, size_type) { m_pPool->Free(memory); }
	void construct(pointer memory, const T& value) { ::new (static_cast<void*>(memory)) T(value); }
	void construct(pointer memory, T&& value) { ::new (static_cast<void*>(memory)) T(static_cast<T&&>(value)); }
	template <class U>
	void construct(pointer memory, U&& value) { ::new (static_cast<void*>(memory)) T(static_cast<U&&>(value)); }
	void destroy(pointer memory) { memory->~T(); }
	size_type max_size() const { return static_cast<size_type>(-1) / sizeof(T); }

	SlNodePool* m_pPool;
};

template <class T, class U>
inline bool operator==(const SlNodePoolAllocator<T>& a, const SlNodePoolAllocator<U>& b)
{
	return a.m_pPool == b.m_pPool;
}

template <class T, class U>
inline bool operator!=(const SlNodePoolAllocator<T>& a, const SlNodePoolAllocator<U>& b)
{
	return a.m_pPool != b.m_pPool;
}
