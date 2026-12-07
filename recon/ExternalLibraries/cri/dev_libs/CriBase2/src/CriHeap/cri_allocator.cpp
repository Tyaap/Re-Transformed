// Identifiers that are not from the matched symbols are
// descriptive guesses: the parameter names, the criHeap_Alloc / criHeap_Free parameter types
// (only their names are known), kDefaultHeapType and all locals.
//
// Every allocation is made 4 bytes larger than asked for; the heap it came from is stored in
// those last 4 bytes so that operator delete (which is given the object size) can find it.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "CriAllocator.h"
#include <string.h>

extern "C"
{
	// 0x008F625D (cri_heap.c): cdecl, five stack arguments
	// 0x008F62A7 (cri_heap.c): cdecl, two stack arguments
}

namespace
{
	const CriHeapType kDefaultHeapType = CRIHEAP_TYPE_FIX;
}

void* CriAllocator::operator new(unsigned int size, _criheap_struct* heap, CriHeapType type, const char* name, unsigned int line)
{
	const unsigned int totalSize = size + sizeof(_criheap_struct*);
	void* const memory = criHeap_Alloc(heap, totalSize, name, line, type);
	if (memory != 0)
	{
		memset(memory, 0, totalSize);
		*reinterpret_cast<_criheap_struct**>(static_cast<char*>(memory) + size) = heap;
	}
	return memory;
}

void CriAllocator::operator delete(void* memory, unsigned int size)
{
	criHeap_Free(*reinterpret_cast<_criheap_struct**>(static_cast<char*>(memory) + size), memory);
}

void* CriAllocator::operator new(unsigned int size, _criheap_struct* heap, const char* name, unsigned int line)
{
	return operator new(size, heap, kDefaultHeapType, name, line);
}
