#pragma once

namespace SlAllocator { class HeapAllocator; }

class SlAnimAllocator
{
public:
    static void *TempAlloc(unsigned int size, unsigned int alignment);
    static SlAllocator::HeapAllocator ms_tCpuAllocator;  // 0x00B0AF20
    static void TempAllocReset();  // 0x0057BA50
    static void TempAllocInit(unsigned int);  // 0x0057BA60
    static void TempAllocShutdown();  // 0x0057BA90
    // TempAlloc;  // 0x0057BAD0 [log-string]
};
