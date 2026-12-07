#pragma once
// Hand-written. A heap allocator handed to a library (SlFile::Init keeps a copy):
// three plain functions, as the scene graph cache's (SeSceneGraphCache_v2::AllocLow,
// AllocHigh, then its free).
// Guessed: the member names.

namespace SlAllocator
{
	class HeapAllocator
	{
	public:
		void* (*m_pAllocLow)(unsigned int size, unsigned int alignment);    // +0x0
		void* (*m_pAllocHigh)(unsigned int size, unsigned int alignment);   // +0x4
		void (*m_pFree)(void* memory);                                      // +0x8

		// objects made in one block of this heap: each destroyed, then the block freed (for SlFile's job lists)
		template <typename T>
		void DestructArray(T* objects, unsigned int count) const
		{
			if (objects == 0)
			{
				return;
			}
			T* object = objects;
			for (; count != 0; --count, ++object)
			{
				object->~T();
			}
			m_pFree(objects);
		}
	};
}

// the hooks the libraries' allocators start out with: the C runtime heap (each allocator file's own
// InternalAlloc twice, then InternalFree; SlDefaultAllocate is SumoTool's) or the game heap (MemAllocAligned twice, then MemFree)
#include <stdlib.h>
#include "SlCore/Common/SlMemoryFunctions.h"
void* SlDefaultAllocate(unsigned int size, unsigned int alignment);   // 0x004959F0
