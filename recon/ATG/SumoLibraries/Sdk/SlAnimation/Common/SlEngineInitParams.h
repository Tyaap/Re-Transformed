#pragma once
// Hand-written: the init parameters SeWindowManager::OnOpen fills in and hands to the
// libraries. Read by SlAnimManager::Init, SlAnimEvaluateSumo::Init and
// the resource database's start-up. Guessed: the members only named by where they go.
#include "SlFile/Common/SlHeapAllocator.h"

class SlAnimManagerInitParams
{
public:
	unsigned int m_threadAffinity;                  // +0x00
	int m_threadPriority;                           // +0x04
	SlAllocator::HeapAllocator* m_pAllocator;     // +0x08, null keeps the defaults
	SlAllocator::HeapAllocator* m_pAllocator0C;   // +0x0C
	unsigned int m_jobCount;                        // +0x10
	unsigned int m_tempAllocSize;                   // +0x14
	unsigned int m_evaluateBufferSize;              // +0x18
	int m_threadCount;                              // +0x1C
	int m_threaded;                                 // +0x20
	int m_noAutoSync;                               // +0x24
	unsigned int m_unknown28;                       // +0x28

	// the defaults (SeWindowManager::OnOpen; +0x28 is left alone)
	SlAnimManagerInitParams()
	{
		m_threadAffinity = 0;
		m_threadPriority = 0;
		m_pAllocator = 0;
		m_pAllocator0C = 0;
		m_jobCount = 0x100;
		m_tempAllocSize = 0x80000;
		m_evaluateBufferSize = 0x20000;
		m_threadCount = 1;
		m_threaded = 1;
		m_noAutoSync = 1;
	}
};

struct SlResourceDatabaseInitParams
{
	SlAllocator::HeapAllocator* m_pCpuAllocator;  // +0x00, copied to 0x00B192B8
	SlAllocator::HeapAllocator* m_pGpuAllocator;  // +0x04, copied to 0x00BC6918
	int m_entryTableSize;                           // +0x08
	int m_handlerTableSize;                         // +0x0C

	SlResourceDatabaseInitParams();                 // 0x00625D30
};

// the scene library's allocators (SlRenderer_SetAllocators)
struct SlEngineAllocatorParams
{
	SlEngineAllocatorParams();

	const SlAllocator::HeapAllocator* m_pSceneAllocator;  // +0x00 the scene's alloc/free hooks (0x00B192DC)
	const SlAllocator::HeapAllocator* m_pTempAllocator;   // +0x04 copied to 0x00BC6988
};
