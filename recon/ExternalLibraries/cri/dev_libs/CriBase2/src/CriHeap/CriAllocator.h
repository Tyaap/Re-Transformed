#pragma once
#include "SlMemory/Common/SlMemory.h"
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriHeap/CriHeapType.h"

class _criheap_struct;

// No vtable of its own survives in the image (abstract or fully inlined);
// its virtual slot count is unknown.
class CriAllocator
{
public:
    static void *operator new(unsigned int, _criheap_struct*, CriHeapType, const char*, unsigned int);
    static void *operator new(unsigned int, _criheap_struct*, const char*, unsigned int);
    static void operator delete(void*, unsigned int);

    // operator new(unsigned int, _criheap_struct*, CriHeapType, const char*, unsigned int) static;  // 0x008FF04A
    // operator delete(void*, unsigned int) static;  // 0x008FF08A [callgraph2]
    // operator new(unsigned int, _criheap_struct*, const char*, unsigned int) static;  // 0x008FF09E
};
