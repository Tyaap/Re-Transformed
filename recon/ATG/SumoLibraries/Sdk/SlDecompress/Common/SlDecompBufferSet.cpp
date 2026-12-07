#include "SlDecompBufferSet.h"
#include "SlMemory/Common/SlMemory.h"
#include <windows.h>

#include "SlDecompressAllocator.h"
#include "SlParticle/Common/SlInterlockedS32.h"
#include "SlDecompress/Common/SlDemux.h"
SlMuxFileTypeGroup* g_SlDecompBufferSet_TypeGroups[3];                                    // 0x00E9A444
SlInterlockedS32 g_SlDecompressAllocator_Allocations;                   // 0x00EBEDF4

void SlFileBuffer_Free(SlDecompBufferSetEl* element);                     // 0x00419880 (SlDecomp_Default_FreeFunc)

// the library's default allocator (whole words from the global allocator, counted)
void* SlDecompressAllocator_DefaultAlloc(unsigned int size, unsigned int)
{
	g_SlDecompressAllocator_Allocations.Increment();
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	return g_pGlobalAllocator->Alloc(((size + 3) / 4) * 4, 4, 1, 0);
}

void SlDecompressAllocator_DefaultFree(void* memory);                       // 0x00417AB0

SlAllocator::HeapAllocator g_SlDecompressAllocator = { SlDecompressAllocator_DefaultAlloc, SlDecompressAllocator_DefaultAlloc,
														SlDecompressAllocator_DefaultFree };   // 0x00BC1688

// an element for a file of the given type: the element must be free (1001); the type is looked up
// in the set's group, or the start group (1002 for a bad group, 1003 when it has none, 1004 when
// the type is unknown) and its allocate function fills the element (cleared again on failure)
namespace
{
	// the group's entry for a file type (none: 0)
	// AllocateBuffer tests the found entry for null after a match.
	SlMuxFileTypeDef* FindType(const SlMuxFileTypeGroup* group, unsigned int type)
	{
		SlMuxFileTypeDef* entry = group->m_pTypes;
		if (entry == 0)
		{
			return 0;
		}
		for (; entry->m_type != 0xFF; ++entry)
		{
			if (entry->m_type == type)
			{
				return entry;
			}
		}
		return 0;
	}
}

int SlDecompBufferSet::AllocateBuffer(int group, unsigned int type, unsigned int slot, unsigned int size, bool temporary)
{
	SlDecompBufferSetEl* const element = &m_pElement[slot];
	if (element->m_type != 0xFF || element->m_pMemory != 0 || element->m_pType != 0)
	{
		return 1001;
	}
	SlMuxFileTypeGroup* types = m_pTypes;
	if (types == 0)
	{
		if (static_cast<unsigned int>(group) >= 3)
		{
			return 1002;
		}
		types = g_SlDecompBufferSet_TypeGroups[group];
		if (types == 0)
		{
			return 1003;
		}
	}
	for (;;)
	{
		SlMuxFileTypeDef* const entry = FindType(types, type);
		if (entry != 0)
		{
			SlMuxAllocateFn allocate = entry->m_pAllocate;
			if (allocate == 0)
			{
				allocate = &SlDecomp_Default_AllocateFunc;
			}
			element->m_pType = entry;
			element->m_size = size;
			element->m_type = static_cast<unsigned char>(type);
			const int error = allocate(*element, type, size, temporary, entry);
			if (error != 0)
			{
				element->m_pType = 0;
				element->m_pMemory = 0;
				element->m_size = 0;
				element->m_type = 0xFF;
			}
			m_pTypes = types;
			return error;
		}
		types = types->m_pNext;
		if (types == 0)
		{
			return 1004;
		}
	}
}

// every element freed (its type's free function, or the library's) and cleared, last first; then
// the element array goes and only the set's flag bit stays
void SlDecompBufferSet::FreeSet()
{
	for (int i = (m_elementsAndFlag >> 1) - 1; i >= 0; --i)
	{
		SlDecompBufferSetEl* const element = &m_pElement[i];
		const SlMuxFileTypeDef* const entry = element->m_pType;
		if (entry != 0)
		{
			SlMuxFreeFn release = entry->m_pFree;
			if (release == 0)
			{
				release = &SlFileBuffer_Free;
			}
			release(element);
		}
		element->m_pType = 0;
		element->m_pMemory = 0;
		element->m_size = 0;
		element->m_type = 0xFF;
		element->m_unknownE = 0;
	}
	if (m_pElement != 0)
	{
		g_SlDecompressAllocator.m_pFree(m_pElement);
		m_pElement = 0;
	}
	m_elementsAndFlag &= 1;
}

// a buffer set element's memory given back
void SlFileBuffer_Free(SlDecompBufferSetEl* element)
{
	if (element->m_pMemory != 0)
	{
		g_SlDecompressAllocator.m_pFree(element->m_pMemory);
		element->m_pMemory = 0;
	}
}

// the decompression library's default free (the pair of SlDecompressAllocator_DefaultAlloc)
void SlDecompressAllocator_DefaultFree(void* memory)
{
	if (memory != 0)
	{
		g_SlDecompressAllocator_Allocations.Decrement();
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(memory, 1);
	}
}
