#pragma once
#include "SlMemory/Common/SlHeapListSmbCombined.h"

class SeMemoryManager;

class SeMemoryManager_Platform
{
public:
	~SeMemoryManager_Platform();  // 0x0075B850
	static void CreateDebugMemory();  // 0x0075B850
	static SlHeap_SeperateList* ms_ptGpuMemory;  // 0x00BC3EFC
	static bool ValidateSystemHeap();  // 0x00510470
	static void CreateCpuMemory();  // 0x005106A0

	SeMemoryManager* m_pOwner; // +0x0
};

extern int g_SeMemoryManager_UseSystemAllocator;  // 0x00BC18CC
