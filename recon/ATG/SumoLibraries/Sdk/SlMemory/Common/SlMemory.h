#pragma once
#include "SlCore/Common/SlCompat.h"

// How objects are allocated and freed: the global operator delete is an inline function that forwards to the global
// allocator's table of functions (MemAlloc / MemAllocAligned are the allocation wrappers).
// Guessed: every identifier below, and the meaning of the arguments that are always passed as 0.
class SlDebugListenerList;

struct GameAllocatorFunctions
{
	void* (*Alloc)(unsigned int size, unsigned int alignment, int unknown2, int fromHigh);
	void (*Free)(void* memory, int flags);
	// the rest of SlCore's globals table (GrabSlCoreGlobals): the debug output settings
	void* (*m_pfnForeignAlloc)(unsigned int size, unsigned int alignment, int unknown2, int fromHigh); // +0x8 (the fallback heap)
	void (*m_pfnForeignFree)(void* memory, int flags); // +0xC frees memory the engine heap does not own
	SlDebugListenerList* m_pDebugListeners; // +0x10 (0: SlDebug's own list at 0x00BC5950)
	unsigned int m_debugLevelMask; // +0x14 the levels printed (bit = level & 0xF)
	int m_debugOutputOff; // +0x18
	int m_debugPrintfNoLevelOff; // +0x1C
	int m_suppressInfo; // +0x20
	int m_suppressWarnings; // +0x24
	int m_suppressErrors; // +0x28
	void (*m_pDebugEcho)(const char* text); // +0x2C
	bool m_normaliseNewlines; // +0x30
};

extern GameAllocatorFunctions* g_pGlobalAllocator;  // 0x00BC58C0
GameAllocatorFunctions* GetGlobalAllocator();  // 0x00602D50

#pragma warning(push)
#pragma warning(disable : 4595)
inline void operator delete(void* memory) SL_NOEXCEPT
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	g_pGlobalAllocator->Free(memory, 0);
}

// the sized form, which newer compilers call from deleting destructors
#if SL_MODERN_MSVC
inline void operator delete(void* memory, unsigned int) noexcept
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	g_pGlobalAllocator->Free(memory, 0);
}
#endif

// the matching operator new: Alloc(size, 4, 0, 0)
inline void* operator new(unsigned int size)
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	return g_pGlobalAllocator->Alloc(size, 4, 0, 0);
}

// array new: Alloc(size, 4, 1, 0) (e.g. CSizedStringGen's text buffer)
inline void* operator new[](unsigned int size)
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	return g_pGlobalAllocator->Alloc(size, 4, 1, 0);
}

// aligned new: Alloc(size, alignment, 0, 0) (the scene graph's nodes, 0x10, e.g.
// SeCreateNode<TriggerPhantomInstanceNode>)
inline void* operator new(unsigned int size, unsigned int alignment)
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	return g_pGlobalAllocator->Alloc(size, alignment, 0, 0);
}

#if !SL_MODERN_MSVC
// its placement delete, run when a constructor throws: Free(memory, 0)
inline void operator delete(void* memory, unsigned int) SL_NOEXCEPT
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	g_pGlobalAllocator->Free(memory, 0);
}
#endif

// aligned array new: Alloc(size, alignment, 1, 0) (the scene graph's node pointer
// arrays, 0x20); the element count is checked for overflow as for any new[]
inline void* operator new[](unsigned int size, unsigned int alignment)
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	return g_pGlobalAllocator->Alloc(size, alignment, 1, 0);
}

inline void operator delete[](void* memory, unsigned int) SL_NOEXCEPT
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	g_pGlobalAllocator->Free(memory, 1);
}

// array delete: Free(memory, 1) (scalar delete passes 0)
inline void operator delete[](void* memory) SL_NOEXCEPT
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	g_pGlobalAllocator->Free(memory, 1);
}
#pragma warning(pop)

// the SumoTool library's allocator hooks (SumoTool classes allocate
// through them: SumoToolGlobalMalloc(size, 1, 0, 0)); assumed: alignment 1 = none (SumoTool_AllocUnaligned
// passes 1), array 1 for array new (as SumoToolGlobalFree's), the last argument always 0
extern void* (*SumoToolGlobalMalloc)(unsigned int size, unsigned int alignment, int array, int reserved);
extern void (*SumoToolGlobalFree)(void* memory, int array);   // array: 1 for blocks freed as arrays
