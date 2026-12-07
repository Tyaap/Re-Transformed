#pragma once

// SlMemoryFunctions.cpp: its free functions
void MemFree(void* memory);                                        // 0x00401000
void* MemAllocAligned(unsigned int size, unsigned int alignment);  // 0x0044C0D0
void* MemAlloc(unsigned int size);                                 // 0x006CA970
