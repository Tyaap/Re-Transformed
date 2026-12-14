#pragma once
#include "SlRendererInitCommand.h"
#include "SlRenderEventCallback.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRenderCommand.h"
#include "SlParticle/Common/SlInterlockedS32.h"
#include "SlCore/Common/SlEventSlow.h"
#include "string.h"
#include "classCallbackCallback.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlRender/PcDx9/SlRenderer_Platform.h"

class SlSemaphoreSlow;
class SlThread_Platform;
class SlVertexDeclaration;

class SlRenderer
{
public:
	static void Shutdown();  // 0x004410E0
	static void Init(SlRendererInitParams& params, SlDisplayInitParams& display, SlRendererInitCallback callback);  // 0x00440EE0
	static void TriggerEvent(SlRenderContext& context, SlRenderEvent event);  // 0x004427F0
	static SlResPtr<SlVertexDeclaration> ms_pClearVertexDeclaration;  // 0x00EBEF5C
	static SlResPtr<SlMaterial2> ms_pClearMaterial;  // 0x00EBFF84
	static SlThread_Platform ms_tThread;  // 0x00BC1B64 the render thread
	template <class T> static void AddRenderTask(T* pObject, typename classCallbackCallback<T>::M member, const void* pData, unsigned int uiSize) { ms_tTaskMutex.Lock(); const unsigned int uiDataSize = (uiSize + 3) & ~3u; const unsigned int uiTaskSize = ((uiDataSize + sizeof(classCallbackCallback<T>) + 0xF) & ~0xFu) + 0x10; SlRenderCommand* const pTask = static_cast<SlRenderCommand*>(TaskQueueAlloc(uiTaskSize)); classCallbackCallback<T>* const pCallback = reinterpret_cast< classCallbackCallback<T>*>(reinterpret_cast<char*>(pTask + 1) + uiDataSize); void* pPayload = const_cast<void*>(pData); if (uiDataSize != 0) { pPayload = pTask + 1; memcpy(pPayload, pData, uiDataSize); } pCallback->m_member = member; pCallback->m_pObject = pObject; pTask->m_function.m_pDataTask = &classCallbackCallback<T>::CallCall; pTask->m_pData = pCallback; pTask->m_pPayload = pPayload; pTask->m_size = uiTaskSize; ms_tTaskMutex.Unlock(); ms_uiRenderTaskWrite.Increment(); while (ms_uiMakingDecision.Get() != 0) { } if (ms_uiWaitEvent.Get() != 0) { ms_tRenderEvent.Signal(); } }
	template <class T> static void* AllocRenderTask(T* pObject, typename classCallbackCallback<T>::M member, unsigned int uiSize) { ms_tTaskMutex.Lock(); const unsigned int uiDataSize = (uiSize + 3) & ~3u; const unsigned int uiTaskSize = ((uiDataSize + sizeof(classCallbackCallback<T>) + 0xF) & ~0xFu) + 0x10; SlRenderCommand* const pTask = static_cast<SlRenderCommand*>(TaskQueueAlloc(uiTaskSize)); void* const pPayload = pTask + 1; classCallbackCallback<T>* const pCallback = reinterpret_cast< classCallbackCallback<T>*>(static_cast<char*>(pPayload) + uiDataSize); pCallback->m_member = member; pCallback->m_pObject = pObject; pTask->m_size = uiTaskSize; pTask->m_function.m_pDataTask = &classCallbackCallback<T>::CallCall; pTask->m_pData = pCallback; pTask->m_pPayload = pPayload; return pPayload; }  // the payload of a member task built in place, the lock held until RenderCommand_Submit (name guessed; the folded single-inheritance copy 0x00542740)
	static void QueueFunctionTask(SlRenderTaskFn function, const void* payload, unsigned int size);  // 0x004266A0
	static ISlRenderEventCallback* ms_pEventCallbacks[kSlRenderEvent_Count];  // 0x00E98FD8
	static int ms_bExitThread;  // 0x00E98FFC
	static unsigned int ms_uiRenderTaskRead;  // 0x00E99000
	static char* volatile ms_pRenderTasksWrite;  // 0x00E99004
	static char* volatile ms_pRenderTasksRead;  // 0x00E99008
	static char* ms_pRenderTasksEnd;  // 0x00E9900C
	static char* ms_pRenderTasksStart;  // 0x00E99010
	static SlInterlockedS32 ms_uiRenderTaskWrite;  // 0x00EBEF30
	static SlInterlockedS32 ms_uiWaitEvent;  // 0x00EBEF34
	static SlInterlockedS32 ms_uiMakingDecision;  // 0x00EBEF38
	static SlRenderContext ms_tRenderContext;  // 0x00EBEF60
	static SlMutex ms_tTaskMutex;  // 0x00EBFF60
	static SlEventSlow ms_tRenderEvent;  // 0x00EBFF7C
	static void* TaskQueueAlloc(unsigned int size);  // 0x00441230
	static unsigned int RenderThread(void*);  // 0x00441580
	static SlSemaphoreSlow ms_tMainThreadSemaphore;  // 0x00EBEF48
	static SlSemaphoreSlow ms_tRenderThreadSemaphore;  // 0x00EBEF3C
	static int ms_bRequestFlipH;  // 0x00E9A8DC
	static void SetConstantBuffer(SlRenderContext& context, unsigned int slot, SlConstantBuffer* buffer)
	{
		const unsigned int bit = 1u << slot;
		if (buffer == 0)
		{
			context.m_boundBuffers[slot] = 0;
			context.m_boundMask &= ~bit;
		}
		else
		{
			context.m_boundBuffers[slot] = buffer;
			context.m_boundMask |= bit;
		}
		context.m_vertexConstantsSet &= ~bit;
		context.m_pixelConstantsSet &= ~bit;
		SlRenderer_Platform::SetConstantBuffer(context, slot, buffer);
	}
	static void AddRenderTask(ISlRenderCallback*, void*);  // 0x00441340
	static void Sync();  // 0x004413D0
	static void FlushQueue(unsigned int);  // 0x00441490
	static void TaskBufferWrap(SlRenderContext&, void*);  // 0x004416B0
	static void ClearAssetReferences(SlRenderContext&);  // 0x004416C0
	static void RenderTaskShutdown(SlRenderContext&, void*);  // 0x004417B0
	static void SetupClearPoly(SlRenderContext&, void*);  // 0x00441E40
	static void Sync(SlRenderContext&, void*);  // 0x00442000
	static void FlushQueue(SlRenderContext&, void*);  // 0x004420B0
	static void SetRenderTarget(SlRenderContext&, const SlRenderTarget&, const SlViewport*, unsigned int);  // 0x00442140
	static void InvalidateCurrentRenderTarget(SlRenderContext&);  // 0x00442390
	static void PushViewport(SlRenderContext&, const SlViewport&);  // 0x00442450
	static void PopViewport(SlRenderContext&);  // 0x004424A0
	static void SetViewport(SlRenderContext&, const SlViewport&);  // 0x004424D0
	static SlViewport* GetCurrentViewport(SlRenderContext&);  // 0x00442520
};

void RenderCommand_Submit(void*);  // 0x00440D50
void __stdcall SlRenderTarget_Assign(SlRenderTarget& destination, const SlRenderTarget& source);  // 0x00442290
void SlRenderer_SetSamplerTexture(SlRenderContext& context, int stage, const SlSamplerState* state, const SlResPtr<SlTexture>* texture);  // 0x00442820
int SlRenderer_IsDeferredShading();  // 0x004428C0
// Not from the original game: paced ticks (docs/UncappedFrameRatePlanC_240Hz.docx 5.4). The render thread has
// answered a handshake the main thread has not yet waited for: with no hand-over pending, it has finished every frame
// it was given (SlRenderer::Sync would not wait); with one, it has finished the frame before the one handed over
// (SlRenderer_CompleteHandOver would not wait).
unsigned int SlRenderer_FrameSlotFree();
// the performance counter when the render thread last answered a handshake (finished a frame)
__int64 SlRenderer_FrameSlotFreedAt();
// Waits until SlRenderer_FrameSlotFree, or until the counter reaches deadline (0: no deadline). Nonzero when free.
unsigned int SlRenderer_WaitFrameSlot(__int64 deadline);
// Not in the original: nonzero when the commands the render thread has still to run fill half the command ring or more
unsigned int SlRenderer_RingHalfFull();
// how long (performance counter) the main thread's last handshake waited for the render thread to finish the frame
// before
__int64 SlRenderer_LastSyncWait();
// Not in the original: the hand-over split in two (SeApp::RunTickGroupFrame). While set, SlRenderer::Sync hands the
// frame over without waiting: the render thread may go on to it as soon as it has finished the one before, and the
// main thread waits for that (the original Sync's wait) only at SlRenderer_CompleteHandOver, before it builds the
// next frame. Any other handshake (Sync unset, FlushQueue) completes a pending hand-over first; so does
// SlRenderer_CompleteHandOver, which then runs the callback given (the main thread's work that needs the frame
// before finished: the particles' frame end).
void SlRenderer_SetSplitHandOver(unsigned int split);
unsigned int SlRenderer_HandOverPending();
void SlRenderer_CompleteHandOver();
void SlRenderer_SetHandOverCallback(void (*callback)());
// the render thread's time (performance counter) on the frames it was given, and waiting for the next, so far
void SlRenderer_RenderTimes(__int64* busy, __int64* idle);
// Not in the original: a test's artificial render-thread cost (the scheduler sweep, SART_LOAD in SeApp.cpp): the
// render thread spins this long (performance counter) at each frame's end, before it answers the handshake
void SlRenderer_SetLoad(__int64 counts);

extern unsigned int g_AppliedState[4];  // 0x00E990E8
extern int g_SlRenderer_Initialised;  // 0x00E9A8CC
