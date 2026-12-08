// A fixed-size free list: Init threads the elements of the given memory into a list, Allocate takes
// the head, Free puts an element back at the head, InRange says whether an element is in the memory.
#include "SlMemory/Common/SlMemory.h"
#include "MessageAllocator.h"

void MessageAllocator::Init(unsigned int elementSize, unsigned int count, void* memory)
{
	if (elementSize < 4)
	{
		elementSize = 4;
	}
	m_elementSize = elementSize;
	m_count = count;
	m_numFree = count;
	m_begin = static_cast<char*>(memory);
	m_end = static_cast<char*>(memory) + elementSize * count;
	char* element = static_cast<char*>(memory);
	for (int i = 0; i < static_cast<int>(m_count) - 1; ++i)
	{
		char* const next = element + m_elementSize;
		*reinterpret_cast<char**>(element) = next;
		element = next;
	}
	*reinterpret_cast<char**>(element) = 0;
	m_freeList = m_begin;
}

void* MessageAllocator::Allocate()
{
	void* const element = m_freeList;
	if (element == 0)
	{
		return 0;
	}
	--m_numFree;
	m_freeList = *static_cast<void**>(element);
	return element;
}

void MessageAllocator::Free(void* element)
{
	*static_cast<void**>(element) = m_freeList;
	++m_numFree;
	m_freeList = element;
}

bool MessageAllocator::InRange(const void* element) const
{
	return element >= m_begin && element < m_end;
}
