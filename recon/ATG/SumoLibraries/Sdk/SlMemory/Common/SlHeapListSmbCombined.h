#pragma once
// Hand-written. The engine's CPU heap: a free-list manager for ordinary blocks and a small block
// manager for small ones, one block of memory between them, behind one mutex (the original's symbols:
// SlHeap_ListSmbCombined<SlMemoryManager_FasterList, SlMemoryManager_SmallBlock, SlMutex>, with
// Bind, SetDebugHeap, IsOurs, AlignLow / AlignHigh, Free, Validate), and the debug heap that
// tracks the allocations when one is set (SlDebugHeap<SlMutex>, SlDebugHeap.h).
//
// Not verified against the running game. Member names are descriptive.
#include "SlMemory/Common/SlMemoryManager_FasterList.h"
#include "SlMemory/Common/SlMemoryManager_SeparateListWithTagPool.h"
#include "SlMemory/Common/SlMemoryManager_SmallBlock.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"

#include "SlMemory/Common/SlDebugHeap.h"

template <class TList, class TSmallBlock, class TMutex>
class SlHeap_ListSmbCombined;

template <>
class SlHeap_ListSmbCombined<SlMemoryManager_FasterList, SlMemoryManager_SmallBlock, SlMutex>
{
public:
	SlHeap_ListSmbCombined(const char* name, bool debugFill, bool trackHigh);                            // 0x005104D0
	void SetDebugHeap(SlDebugHeap<SlMutex>* debugHeap);                                                 // 0x005105A0
	void Bind(void* memory, unsigned int size, const SlMemoryManager_SmallBlockSize* sizes, int count); // 0x00510620
	bool IsOurs(void* memory);                                                                          // 0x00510770
	void Free(void* memory);                                                                            // 0x005107D0

	SlMemoryManager_FasterList m_tList;        // +0x00
	SlMemoryManager_SmallBlock m_tSmallBlock;  // +0x58
	SlMutex m_tMutex;                          // +0x90
	SlDebugHeap<SlMutex>* m_pDebugHeap;        // +0xAC
	bool m_bTrackHigh;                         // +0xB0
};

typedef SlHeap_ListSmbCombined<SlMemoryManager_FasterList, SlMemoryManager_SmallBlock, SlMutex> SlCpuHeap;

// the other heap kind (GPU memory: SlHeap_SeperateList<SlMemoryManager_SeperateList, SlMutex>);
// only ValidateHeaps looks for it
class SlHeap_SeperateList
{
public:
	const char* m_pszName;                               // +0x00
	SlMemoryManager_SeparateListWithTagPool m_tList;     // +0x04
	SlMutex m_tMutex;                                    // +0x84
};
