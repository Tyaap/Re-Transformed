#pragma once
// Hand-written: the particle library's start-up parameters as SlParticle::Init and
// SlParticle_Platform::Init read them: the size of the frame's particle (task data)
// memory, the allocator functions, the number of task threads and each thread's task capacity.
//
// Not verified against the running game. The names are assumed.
#include "SlFile/Common/SlHeapAllocator.h"

class SlParticleInitParams
{
public:
	unsigned int m_memorySize;                      // +0x00
	const SlAllocator::HeapAllocator* m_pAllocators;    // +0x04
	unsigned int m_numThreads;                      // +0x08
	unsigned int m_taskCapacity;                    // +0x0C
};
