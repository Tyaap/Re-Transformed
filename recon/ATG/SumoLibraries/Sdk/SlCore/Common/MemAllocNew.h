#pragma once
// Hand-written. MemAlloc is the global operator new: Alloc(size, 4, 0, 0) on the
// global allocator. Where the front-end scene changes and the factories call it, objects
// are made with new (kMemAlloc) T(): a new-expression on that call, so it null-checks
// the memory, runs the constructor and frees the memory if the constructor throws.
#include <new>
#include "SlCore/Common/SlMemoryFunctions.h"

enum MemAllocTag
{
	kMemAlloc
};

inline void* operator new(size_t size, MemAllocTag)
{
	return MemAlloc(static_cast<unsigned int>(size));
}

inline void operator delete(void* memory, MemAllocTag)
{
	::operator delete(memory);
}

// new (kMemAlloc, alignment) T(): the same on the aligned game-heap allocation (the state and
// service factories)
inline void* operator new(size_t size, MemAllocTag, unsigned int alignment)
{
	return MemAllocAligned(static_cast<unsigned int>(size), alignment);
}

inline void operator delete(void* memory, MemAllocTag, unsigned int)
{
	::operator delete(memory);
}
