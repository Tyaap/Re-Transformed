// Every allocation is made 4 bytes larger than asked for; the heap it came from is stored in
// those last 4 bytes so that operator delete (which is given the object size) can find it.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "CriAllocator.h"
#include <string.h>

namespace
{
	const CriHeapType kDefaultHeapType = CRIHEAP_TYPE_FIX;
}

void* CriAllocator::operator new(size_t size, _criheap_struct* heap, CriHeapType type, const char* name, unsigned int line)
{
	const unsigned int totalSize = static_cast<unsigned int>(size + sizeof(_criheap_struct*));
	void* const memory = criHeap_Alloc(heap, totalSize, name, line, type);
	if (memory != 0)
	{
		memset(memory, 0, totalSize);
		*reinterpret_cast<_criheap_struct**>(static_cast<char*>(memory) + size) = heap;
	}
	return memory;
}

void CriAllocator::operator delete(void* memory, size_t size)
{
	criHeap_Free(*reinterpret_cast<_criheap_struct**>(static_cast<char*>(memory) + size), memory);
}

void* CriAllocator::operator new(size_t size, _criheap_struct* heap, const char* name, unsigned int line)
{
	return operator new(size, heap, kDefaultHeapType, name, line);
}
