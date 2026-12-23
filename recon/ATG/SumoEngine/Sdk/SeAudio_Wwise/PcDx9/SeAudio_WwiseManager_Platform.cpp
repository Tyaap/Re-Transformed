// The platform start-up of the game's audio: the sound engine's settings (the default pool and
// the I/O memory 4 MB each, 64 KB granularity, a 1000 ms stream buffer target, 128 concurrent
// transfers, 40 memory pools, a 10 MB lower engine pool), its memory hooks (the global heap,
// 16-byte aligned, and its frees), then the base path, the sound engine and the
// manager's objects.
#include "SeAudio_WwiseManager_Platform.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlSimpleMemoryLayer/Common/SlSimpleMemoryLayer.h"

namespace SeSceneGraphCache_v2 { void Free(void* memory); }  // 0x0050C7D0

// the sound engine's memory hooks: the global heap, 16-byte aligned
void* SeAudio_WwiseManager_AudioAlloc(size_t size)
{
	return SlGlobalMalloc(static_cast<unsigned int>(size), 16, 0, 0);
}

void* SeAudio_WwiseManager_AudioVirtualAlloc(void*, size_t size, unsigned long, unsigned long)
{
	return SlGlobalMalloc(static_cast<unsigned int>(size), 16, 0, 0);
}

// the virtual free: the heap's free, the size and type ignored (one function on PC with SeSceneGraphCache_v2::Free, 0x0050C7D0; name guessed)
void SeAudio_WwiseManager_AudioVirtualFree(void* memory, size_t, unsigned long)
{
	SlGlobalFree(memory, 0);
}

void SeAudio_WwiseManager_InitAudio(SlRenderContext&, void*)
{
	SlAudio_WwiseInitParams params;
	params.m_targetAutoStmBufferLength = 1000.0f;
	// Wwise's objects are mostly pointers: the 64-bit build needs twice the room for the same sounds, and with a full pool
	// Wwise refuses every event
	const unsigned int kPoolScale = sizeof(void*) / 4;
	params.m_defaultPoolSize = 0x400000 * kPoolScale;
	params.m_ioMemorySize = 0x400000;
	params.m_pAllocHook = &SeAudio_WwiseManager_AudioAlloc;
	params.m_pFreeHook = &SeSceneGraphCache_v2::Free;
	params.m_pVirtualAllocHook = &SeAudio_WwiseManager_AudioVirtualAlloc;
	params.m_pVirtualFreeHook = &SeAudio_WwiseManager_AudioVirtualFree;
	params.m_lEngineDefaultPoolSize = 0xA00000 * kPoolScale;
	params.m_granularity = 0x10000;
	params.m_maxConcurrentIO = 128;
	params.m_audioThreadPriority = 0;
	params.m_maxNumPools = 40;
	SlAudio_Wwise::SetBasePath(params.m_basePath);
	SlAudio_Wwise::Init(params);
	SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->CreateAudioObjects();
}

// queues the audio start-up on the render thread
int SeAudio_Wwise_QueueRenderTask()
{
	SlRenderer::QueueFunctionTask(&SeAudio_WwiseManager_InitAudio, 0, 0);
	return 1;
}
