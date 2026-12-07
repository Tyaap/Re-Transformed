// The platform start-up of the game's audio: the sound engine's settings (the default pool and
// the I/O memory 4 MB each, 64 KB granularity, a 1000 ms stream buffer target, 128 concurrent
// transfers, 40 memory pools, a 10 MB lower engine pool), its memory hooks (the global heap,
// 16-byte aligned; the heap's free for both frees), then the base path, the sound engine and the
// manager's objects.
//
// The hook names are descriptive.
#include "SeAudio_Wwise/PcDx9/SeAudio_WwiseManager_Platform.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"

#include "SlRender/Common/SlRenderer.h"
#include "SlSimpleMemoryLayer/Common/SlSimpleMemoryLayer.h"

namespace SeSceneGraphCache_v2 { void Free(void* memory); }  // 0x0050C7D0

// the sound engine's memory hooks: the global heap, 16-byte aligned
void* SeAudio_WwiseManager_AudioAlloc(unsigned int size)
{
	return SlGlobalMalloc(size, 0x10, 0, 0);
}

void* SeAudio_WwiseManager_AudioVirtualAlloc(void*, unsigned int size, unsigned long, unsigned long)
{
	return SlGlobalMalloc(size, 0x10, 0, 0);
}

void SeAudio_WwiseManager_InitAudio(SlRenderContext&, void*)
{
	SlAudio_WwiseInitParams params;
	params.m_targetAutoStmBufferLength = 1000.0f;
	params.m_defaultPoolSize = 0x400000;
	params.m_ioMemorySize = 0x400000;
	params.m_pAllocHook = &SeAudio_WwiseManager_AudioAlloc;
	params.m_pFreeHook = &SeSceneGraphCache_v2::Free;
	params.m_pVirtualAllocHook = &SeAudio_WwiseManager_AudioVirtualAlloc;
	// the virtual free shares the heap's free (it ignores the size and type)
	params.m_pVirtualFreeHook = reinterpret_cast<SlAudio_WwiseVirtualFreeHookFn>(&SeSceneGraphCache_v2::Free);
	params.m_lEngineDefaultPoolSize = 0xA00000;
	params.m_granularity = 0x10000;
	params.m_maxConcurrentIO = 0x80;
	params.m_audioThreadPriority = 0;
	params.m_maxNumPools = 0x28;
	SlAudio_Wwise::SetBasePath(params.m_basePath);
	SlAudio_Wwise::Init(params);
	SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->CreateAudioObjects();
}

// the sound engine's render step queued for the render thread
int SeAudio_Wwise_QueueRenderTask()
{
	SlRenderer::QueueFunctionTask(&SeAudio_WwiseManager_InitAudio, 0, 0);
	return 1;
}
