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

// The memory settings of the application. Guessed: the type and member names.
struct SeMemorySetup
{
	unsigned int m_cpuMemorySize; // +0x00
	unsigned int m_unknown4; // +0x04
	unsigned int m_unknown8; // +0x08
	int m_useSystemAllocator; // +0x0C leaves SlGlobalMalloc / SlGlobalFree alone
	const SlMemoryManager_SmallBlockSize* m_smallBlockSizes; // +0x10
	int m_smallBlockSizeCount; // +0x14
	unsigned int m_maxPrimIndices; // +0x18 the runtime primitives of SePrimManager
	unsigned int m_maxPrimVertices; // +0x1C
	unsigned int m_primBufferCounts[2]; // +0x20
	int m_noHighTracking; // +0x28
	unsigned int m_unknown2C; // +0x2C
};

extern SeMemorySetup g_SeMemorySetup;  // 0x00BC18C0
