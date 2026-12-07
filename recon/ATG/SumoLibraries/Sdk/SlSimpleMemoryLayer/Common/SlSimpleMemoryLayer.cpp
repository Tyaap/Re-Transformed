// The simple memory layer: the library's global malloc and free go to hooks when installed
// (the engine's memory manager, or at shutdown an empty free) and otherwise to the global
// allocator's aligned entries. Its own allocations carry a 16-byte header in front of the block
// (the alignment and a flag, the distance back to the real start, the size, and a tag: the FNV
// hash of "SL_SimpleMemoryLayer"), so a free can find the start again. A lock (a critical
// section made on first use) guards them.
#include "SlSimpleMemoryLayer/Common/SlSimpleMemoryLayer.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"

#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include <new>
#include <stdlib.h>

// the global allocation hooks (the layer's own allocator until something else is set)
Sl_SML::SlGlobalMallocFn Sl_SML::SlGlobalMalloc = &Sl_malloc;              // 0x00B51FC0
Sl_SML::SlGlobalFreeFn Sl_SML::SlGlobalFree = &Sl_free;                    // 0x00B51FC4
SlMutex* Sl_SML::ms_pMutex;                                               // 0x00BC6AD0
int malloc_count;                                                // 0x00BC6AD4 (SlGlobalMalloc calls)
SlInterlockedS32 Sl_SML::ms_bCreated;                                     // 0x00BC6AD8

// the header in front of the layer's own blocks
struct Sl_SML_Header
{
	unsigned int alignment;         // (alignment & 0xFFFF) * 2 | flag
	unsigned int offset;            // back to the real start
	unsigned int size;
	unsigned int tag;

	static unsigned int GetExpectedSignature()
	{
		static unsigned int ms_uiSignature = FnvHashString("SL_SimpleMemoryLayer");  // 0x00BC6ADC (guard 0x00BC6AE0)
		return ms_uiSignature;
	}
};

// the lock made once: the first caller to set the flag makes the mutex
void Sl_SML::DoInitialise()
{
	if (Sl_SML::ms_bCreated.Set(1) == 0)
	{
		SlMutex* const lock = static_cast<SlMutex*>(malloc(sizeof(SlMutex)));
		Sl_SML::ms_pMutex = lock;
		if (lock != 0)
		{
			::new (lock) SlMutex();
		}
	}
}

// the allocation count starts again (once a frame, by SeApp::ExecuteTick)
void Sl_SML::ResetAllocationCount()
{
	malloc_count = 0;
}

void Sl_SML::SetSlGlobalMalloc(void* function)
{
	if (Sl_SML::ms_bCreated.Get() == 0)
	{
		Sl_SML::DoInitialise();
	}
	SlGlobalMalloc = reinterpret_cast<Sl_SML::SlGlobalMallocFn>(function);
}

void Sl_SML::SetSlGlobalFree(void* function)
{
	if (Sl_SML::ms_bCreated.Get() == 0)
	{
		Sl_SML::DoInitialise();
	}
	SlGlobalFree = reinterpret_cast<Sl_SML::SlGlobalFreeFn>(function);
}

// the hook's block if it gives one, else the global allocator's
void* SlGlobalMalloc(unsigned int size, unsigned int alignment, int flags, int fromHigh)
{
	++malloc_count;
	if (Sl_SML::ms_bCreated.Get() == 0)
	{
		Sl_SML::DoInitialise();
	}
	if (Sl_SML::SlGlobalMalloc != 0)
	{
		void* const memory = Sl_SML::SlGlobalMalloc(size, alignment, flags, fromHigh);
		if (memory != 0)
		{
			return memory;
		}
	}
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	return g_pGlobalAllocator->m_pfnForeignAlloc(size, alignment, flags, fromHigh);
}

void SlGlobalFree(void* memory, int flags)
{
	if (Sl_SML::ms_bCreated.Get() == 0)
	{
		Sl_SML::DoInitialise();
	}
	if (Sl_SML::SlGlobalFree != 0)
	{
		Sl_SML::SlGlobalFree(memory, flags);
		return;
	}
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	g_pGlobalAllocator->m_pfnForeignFree(memory, flags);
}

// a block with the layer's header in front, aligned (to at least 1)
void* Sl_malloc(unsigned int size, unsigned int alignment, unsigned int flags, int fromHigh)
{
	if (Sl_SML::ms_bCreated.Get() == 0)
	{
		Sl_SML::DoInitialise();
	}
	SlMutex* const lock = Sl_SML::ms_pMutex;
	const SlMutexLock scoped(*lock);
	const unsigned int total = size + 0x10 + alignment;
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	char* const raw = static_cast<char*>(g_pGlobalAllocator->m_pfnForeignAlloc(total, alignment, flags, fromHigh));
	char* block = 0;
	if (raw != 0)
	{
		const unsigned int align = alignment != 0 ? alignment : 1;
		block = reinterpret_cast<char*>((reinterpret_cast<unsigned int>(raw) + align + 0xF) & ~(align - 1));
		Sl_SML_Header* const header = reinterpret_cast<Sl_SML_Header*>(block) - 1;
		header->size = total - alignment - 0x10;
		header->alignment = (alignment & 0xFFFF) * 2 | (flags & 1);
		header->tag = Sl_SML_Header::GetExpectedSignature();
		header->offset = static_cast<unsigned int>(block - raw);
	}
	return block;
}

// a block of the layer freed from its real start (one without the layer's tag fails the check)
void Sl_free(void* memory, int flags)
{
	if (Sl_SML::ms_bCreated.Get() == 0)
	{
		Sl_SML::DoInitialise();
	}
	SlMutex* const lock = Sl_SML::ms_pMutex;
	if (memory == 0)
	{
		return;
	}
	const SlMutexLock scoped(*lock);
	char* block = static_cast<char*>(memory);
	const Sl_SML_Header* const header = reinterpret_cast<const Sl_SML_Header*>(block) - 1;
	if (header->tag == Sl_SML_Header::GetExpectedSignature() && header != 0)
	{
		block = block - header->offset;
	}
	// (otherwise, a failed check) The empty function called here is left out; its name is unknown.
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	g_pGlobalAllocator->m_pfnForeignFree(block, flags);
}
