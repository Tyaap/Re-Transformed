#pragma once
// Hand-written. The file system's decompression heap allocator, statically initialised.
// Guessed: the name.
#include "SlFile/Common/SlHeapAllocator.h"

extern SlAllocator::HeapAllocator g_SlDecompressAllocator;   // 0x00BC1688
