#pragma once
// Hand-written. The skeleton library's heap allocator: SlSkeletonLib::Init copies the one it is given into it; until then MemAllocAligned twice and the default free.
// Guessed: the name.
#include "SlFile/Common/SlHeapAllocator.h"

extern SlAllocator::HeapAllocator g_SlSkeletonAllocator;   // 0x00B51FC8
