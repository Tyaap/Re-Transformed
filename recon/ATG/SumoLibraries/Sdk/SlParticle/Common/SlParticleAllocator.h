#pragma once
// Hand-written. The particle library's heap allocator: SlParticle::Init copies the one in its init parameters into it.
// Guessed: the name.
#include "SlFile/Common/SlHeapAllocator.h"

extern SlAllocator::HeapAllocator g_SlParticleAllocator;   // 0x00BC6620
