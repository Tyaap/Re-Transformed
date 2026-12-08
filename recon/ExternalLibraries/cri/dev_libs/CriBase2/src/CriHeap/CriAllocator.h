#pragma once
#include "SlMemory/Common/SlMemory.h"
#include "CriHeapType.h"

class _criheap_struct;

class CriAllocator
{
public:
	static void* operator new(unsigned int, _criheap_struct*, CriHeapType, const char*, unsigned int);
	static void* operator new(unsigned int, _criheap_struct*, const char*, unsigned int);
	static void operator delete(void*, unsigned int);

	// operator new(unsigned int, _criheap_struct*, CriHeapType, const char*, unsigned int) static;  // 0x008FF04A
	// operator delete(void*, unsigned int) static;  // 0x008FF08A
	// operator new(unsigned int, _criheap_struct*, const char*, unsigned int) static;  // 0x008FF09E
};
