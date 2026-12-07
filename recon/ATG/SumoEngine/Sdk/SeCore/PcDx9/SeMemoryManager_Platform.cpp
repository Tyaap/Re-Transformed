// The engine has one heap, "CpuMemory": a static local made on first use, bound to one VirtualAlloc'd
// block of the configured size (64 MB less per failed try) and split between the free-list manager and
// the small block manager by the configured block sizes. ValidateSystemHeap checks every Win32 process
// heap and stops in the debugger on a bad one.
// The configuration globals' names are descriptive.
#include "SeCore/Common/SeMemoryManager.h"
#include "SeMemoryManager_Platform.h"
#include "ATG/SumoLibraries/Sdk/SlMemory/Common/SlHeapListSmbCombined.h"
#include <windows.h>

SlHeap_SeperateList* SeMemoryManager_Platform::ms_ptGpuMemory;  // 0x00BC3EFC (never set on PC)

// nothing to release (SeMemoryManager's destructor calls it for its m_tPlatform)
SeMemoryManager_Platform::~SeMemoryManager_Platform()
{
}

unsigned int g_SeMemoryManager_CpuMemorySize = 0x40000000u;                             // 0x00BC18C0
// the small block pools: block size, blocks, the most bytes a block may waste
extern const SlMemoryManager_SmallBlockSize g_SeMemoryManager_SmallBlockSizeTable[8] = {
	{ 0x4, 0x1000, 0x4 },
	{ 0x8, 0x4000, 0x8 },
	{ 0x10, 0x2000, 0x10 },
	{ 0x20, 0x4000, 0x20 },
	{ 0x40, 0x7800, 0x40 },
	{ 0x80, 0x7800, 0x80 },
	{ 0x100, 0xC00, 0x100 },
	{ 0x200, 0xC00, 0x200 },
};    // 0x00AA3260
int g_SeMemoryManager_UseSystemAllocator = 0;    // 0x00BC18CC (leaves SlGlobalMalloc / SlGlobalFree alone)
const SlMemoryManager_SmallBlockSize* g_SeMemoryManager_SmallBlockSizes = g_SeMemoryManager_SmallBlockSizeTable;  // 0x00BC18D0
int g_SeMemoryManager_SmallBlockSizeCount = 8;                                // 0x00BC18D4
int g_SeMemoryManager_NoHighTracking = 0;                                     // 0x00BC18E8

bool SeMemoryManager_Platform::ValidateSystemHeap()
{
	HANDLE heaps[64];
	const DWORD count = GetProcessHeaps(64, heaps);
	bool valid = true;
	for (DWORD i = 0; i < count; ++i)
	{
		if (!HeapValidate(heaps[i], 0, 0))
		{
			if (IsDebuggerPresent())
			{
				__debugbreak();
			}
			valid = false;
		}
	}
	return valid;
}

SlCpuHeap::SlHeap_ListSmbCombined(const char* name, bool debugFill, bool trackHigh)
{
	m_tList.m_pszHeapName = name;
	m_tList.m_pszName = "Main";
	m_tList.m_uAlignment = 0x20;
	m_tList.m_bDebugFill = debugFill;
	m_tList.m_sentinel.m_uGuardBegin = 0x7B474154;  // "TAG{"
	m_tList.m_sentinel.m_uGuardEnd = 0x5441477D;    // "}GAT"
	m_tList.m_sentinel.m_pNext = &m_tList.m_sentinel;
	m_tList.m_sentinel.m_pPrevious = &m_tList.m_sentinel;
	m_tList.m_sentinel.m_pNextFree = &m_tList.m_sentinel;
	m_tList.m_sentinel.m_pPreviousFree = &m_tList.m_sentinel;
	m_tList.m_pMemory = 0;
	m_tList.m_pBlockData = 0;
	m_tList.m_uUsedBytes = 0;
	m_tList.m_uFreeBytes = 0;
	m_tList.m_uUsedBlocks = 0;
	m_tList.m_uFreeBlocks = 0;
	m_tList.m_uMemorySize = 0;
	m_tList.m_allocCount = 0;
	m_tList.m_pFirstChunk = 0;
	m_tList.m_iChunkSize = 0;
	m_tList.m_sentinel.m_uSize = 0;
	m_tList.m_sentinel.m_uState = 0;

	m_tSmallBlock.m_pszHeapName = name;
	m_tSmallBlock.m_pszName = "SmallObject";
	m_tSmallBlock.m_pMemory = 0;
	m_tSmallBlock.m_pBlockData = 0;
	m_tSmallBlock.m_uUsedBytes = 0;
	m_tSmallBlock.m_uFreeBytes = 0;
	m_tSmallBlock.m_uUsedBlocks = 0;
	m_tSmallBlock.m_uFreeBlocks = 0;
	m_tSmallBlock.m_uAlignment = 0;
	m_tSmallBlock.m_uMemorySize = 0;
	m_tSmallBlock.m_allocCount = 0;
	m_tSmallBlock.m_bDebugFill = debugFill;
	m_tSmallBlock.m_pPools = 0;
	m_tSmallBlock.m_pPoolsEnd = 0;

	m_pDebugHeap = 0;
	m_bTrackHigh = trackHigh;
}

// both managers' allocations go to the debug heap from now on
void SlCpuHeap::SetDebugHeap(SlDebugHeap<SlMutex>* debugHeap)
{
	m_pDebugHeap = debugHeap;
	if (debugHeap != 0)
	{
		debugHeap->RegisterMemoryManager(&m_tList);
		debugHeap->RegisterMemoryManager(&m_tSmallBlock);
	}
}

// the free-list manager gets the block, then gives the small block manager its pools
void SlCpuHeap::Bind(void* memory, unsigned int size, const SlMemoryManager_SmallBlockSize* sizes, int count)
{
	m_tList.Bind(memory, size);
	unsigned int poolSize;
	unsigned int alignment;
	m_tSmallBlock.GetBlockDataSizeAndAlignment(sizes, count, poolSize, alignment);
	m_tSmallBlock.Bind(m_tList.AlignLow(poolSize, alignment), poolSize, sizes, count);
	if (m_pDebugHeap != 0)
	{
		m_pDebugHeap->AddAllocation(m_tSmallBlock.m_pMemory, m_tSmallBlock.m_uMemorySize, m_bTrackHigh);
	}
}

void SeMemoryManager_Platform::CreateCpuMemory()
{
	static SlCpuHeap s_tCpuMemory("CpuMemory", false, g_SeMemoryManager_NoHighTracking == 0);  // 0x00BC3F00
	SeMemoryManager::SetCpuMemoryPtr(&s_tCpuMemory);
	s_tCpuMemory.SetDebugHeap(SeMemoryManager::ms_ptDebugMemory);
	unsigned int shortfall = 0;
	void* memory = VirtualAlloc(0, g_SeMemoryManager_CpuMemorySize, MEM_COMMIT, PAGE_READWRITE);
	while (memory == 0)
	{
		shortfall += 0x4000000;
		memory = VirtualAlloc(0, g_SeMemoryManager_CpuMemorySize - shortfall, MEM_COMMIT, PAGE_READWRITE);
	}
	s_tCpuMemory.Bind(memory, g_SeMemoryManager_CpuMemorySize - shortfall, g_SeMemoryManager_SmallBlockSizes,
		g_SeMemoryManager_SmallBlockSizeCount);
}

void SeMemoryManager_Platform::CreateDebugMemory()
{
}
