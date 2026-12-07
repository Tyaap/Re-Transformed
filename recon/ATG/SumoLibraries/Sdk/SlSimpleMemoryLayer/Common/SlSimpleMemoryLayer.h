#pragma once
#include "SlParticle/Common/SlInterlockedS32.h"

// SlSimpleMemoryLayer.cpp: its free functions
void* SlGlobalMalloc(unsigned int size, unsigned int alignment, int flags, int fromHigh);      // 0x0064EDC0
void SlGlobalFree(void* memory, int flags);                                                 // 0x0064EE60
void* Sl_malloc(unsigned int size, unsigned int alignment, unsigned int flags, int fromHigh);  // 0x0064EEE0
void Sl_free(void* memory, int flags);                                                      // 0x0064F040

class SlMutex;

class Sl_SML
{
public:
    typedef void *(*SlGlobalMallocFn)(unsigned int size, unsigned int alignment, unsigned int flags, int fromHigh);
    typedef void (*SlGlobalFreeFn)(void *memory, int flags);
    static SlGlobalMallocFn SlGlobalMalloc;  // 0x00B51FC0
    static SlGlobalFreeFn SlGlobalFree;  // 0x00B51FC4
    static SlMutex *ms_pMutex;  // 0x00BC6AD0
    static SlInterlockedS32 ms_bCreated;  // 0x00BC6AD8
    static void DoInitialise();  // no PC copy (in line at each first use)
    static void ResetAllocationCount();  // 0x0064ECD0
    static void SetSlGlobalMalloc(void*);  // 0x0064ECE0
    static void SetSlGlobalFree(void*);  // 0x0064ED50
};
