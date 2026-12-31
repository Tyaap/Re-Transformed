// A render context holds a stack of sixteen viewports (SlRenderContext::m_viewports) and the
// index of the current one (m_viewportDepth).
#define UNICODE
#define _UNICODE
#include "SlRenderer.h"
#include <stdio.h>
#include "SlRender/PcDx9/SlRenderer_Platform.h"
#include "SlRender/PcDx9/SlFrameProfile.h"
#include "SlTextureRegistration.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlRenderEventCallback.h"
#include "SlCore/Common/SlSemaphoreSlow.h"
#include "SlCore/Common/SlPreciseWait.h"
#include "SlThreadScratch.h"
#include "SlRender/PcDx9/SlRenderDevice.h"
#include "SlRenderCommand.h"
#include "SlCore/Common/SlMutex.h"
#include "SlCore/Common/SlSceneLock.h"
#include "SlParticle/Common/SlInterlockedS32.h"
#include "SlRendererStatics.h"
#include "SlDisplay.h"
#include "SlRender/PcDx9/SlDisplay_Platform.h"
#include "SlCore/PcDx9/SlThread_Platform.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlMaterial2.h"
#include "SlVertexDeclaration.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SlMaterialRegistration.h"
#include "SlRender/PcDx9/SlRenderStateManager_Platform.h"
#include "SlDefaultTextureEntry.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlRenderStateManager.h"
#include "SlRender/PcDx9/SlMaterialRegistration_Platform.h"
#include "SlRenderAllocator.h"
#include <string.h>
#include <malloc.h>
#include <windows.h>
#include <d3d9.h>

void* (*g_SlRenderer_gpuAllocLow)(unsigned int size, unsigned int alignment);  // 0x00EBEF18 the GPU blocks' allocator
void* (*g_SlRenderer_gpuAllocHigh)(unsigned int size, unsigned int alignment);  // 0x00EBEF1C
void (*g_SlRenderer_gpuFree)(void* memory);  // 0x00EBEF20

long ms_uiMainThreadCount;  // 0x00E9A8D8
int SlRenderer::ms_bInternal_Initialised;  // 0x00E9A8C8
int SlRenderer::ms_bExternal_Running;  // 0x00E9A8CC (set by SlRenderer::Init)
int SlRenderer::ms_bShuttingDown;  // 0x00E9A8D0
int g_SlRenderer_initialised;  // 0x00E9A8D4  Guessed: the name.
DWORD g_SlRenderer_renderThreadId;  // 0x00E9A910 the render thread's id
unsigned int SlRenderStateManager_Platform::ms_tCurrentState[4];  // 0x00E990E8

int SlRenderer::ms_bExitThread;  // 0x00E98FFC (0 from SlRenderer::Init)
SlInterlockedS32 SlRenderer::ms_uiRenderTaskWrite;  // 0x00EBEF30
char* volatile SlRenderer::ms_pRenderTasksWrite;  // 0x00E99004
char* volatile SlRenderer::ms_pRenderTasksRead;  // 0x00E99008
char* SlRenderer::ms_pRenderTasksEnd;  // 0x00E9900C
char* SlRenderer::ms_pRenderTasksStart;  // 0x00E99010
SlInterlockedS32 SlRenderer::ms_uiWaitEvent;  // 0x00EBEF34
SlInterlockedS32 SlRenderer::ms_uiMakingDecision;  // 0x00EBEF38

// The frame handshake: the main thread queues a sync task and waits for the render thread to
// reach it; each then lets the other go on.
SlSemaphoreSlow SlRenderer::ms_tRenderThreadSemaphore;  // 0x00EBEF3C
SlSemaphoreSlow SlRenderer::ms_tMainThreadSemaphore;  // 0x00EBEF48
SlRenderContext SlRenderer::ms_tRenderContext;  // 0x00EBEF60
SlMutex SlRenderer::ms_tTaskMutex;  // 0x00EBFF60
ISlRenderEventCallback* SlRenderer::ms_pEventCallbacks[kSlRenderEvent_Count];  // 0x00E98FD8
SlEventSlow SlRenderer::ms_tRenderEvent;  // 0x00EBFF7C  set when the render thread has work
unsigned int SlRenderer::ms_uiRenderTaskRead;  // 0x00E99000
SlThread_Platform SlRenderer::ms_tThread;  // 0x00BC1B64 the render thread
SlResPtr<SlVertexDeclaration> SlRenderer::ms_pClearVertexDeclaration;  // 0x00EBEF5C the clear quad's vertices
SlResPtr<SlMaterial2> SlRenderer::ms_pClearMaterial;  // 0x00EBFF84 "clearfp.material"
int SlRenderer::ms_bRequestFlipH;  // 0x00E9A8DC (set while a window flagged 0x400000 renders)

// SlRenderStateManager::ms_tDefaultState: the first render state
SlRenderStateBlock SlRenderStateManager::ms_tDefaultState = { 0x1C008010, 0x8003DF00, 0x0FFE01FE, 0 };  // 0x00BC1320

SlViewport* SlRenderer::GetCurrentViewport(SlRenderContext& context)
{
	return &context.m_viewports[context.m_viewportDepth];
}

// below the limit of 15 the viewport becomes the next one on the stack and the
// device's viewport is set from it.
void SlRenderer::PushViewport(SlRenderContext& context, const SlViewport& viewport)
{
	if (context.m_viewportDepth < 15)
	{
		++context.m_viewportDepth;
		SlViewport& entry = context.m_viewports[context.m_viewportDepth];
		entry = viewport;
		SlRenderer_Platform::SetViewport(context, entry);
	}
}

// SetViewport replaces the current viewport and sets the device's viewport from it.
void SlRenderer::SetViewport(SlRenderContext& context, const SlViewport& viewport)
{
	SlViewport& entry = context.m_viewports[context.m_viewportDepth];
	entry = viewport;
	SlRenderer_Platform::SetViewport(context, entry);
}

// the last pushed viewport taken off and the one below it set
void SlRenderer::PopViewport(SlRenderContext& context)
{
	if (context.m_viewportDepth == 0)
	{
		return;
	}
	--context.m_viewportDepth;
	SlRenderer_Platform::SetViewport(context, context.m_viewports[context.m_viewportDepth]);
}

// The render thread's last task: the assets the context still holds and the render targets it has
// set are let go, the render device (its listener map and node pool) is deleted, and the resources
// still alive are reported.
void SlRenderer::RenderTaskShutdown(SlRenderContext& context, void*)
{
	ClearAssetReferences(context);
	for (int i = 0; i < 4; ++i)
	{
		context.m_renderTarget.m_colour[i].m_texture = SlResPtr<SlTexture>();
	}
	context.m_renderTarget.m_depth = SlResPtr<SlTexture>();
	SlRenderDevice* const device = g_SlRenderDevice;
	SlRenderer::ms_bExitThread = 1;
	delete device;
	g_SlRenderDevice = 0;
	SlResource_ReportAllocated();
}

// every callback of the event's list told, with the context and itself
void SlRenderer::TriggerEvent(SlRenderContext& context, SlRenderEvent event)
{
	for (ISlRenderEventCallback* callback = ms_pEventCallbacks[event]; callback != 0; callback = callback->m_pNext)
	{
		callback->ExecuteRenderEvent(context, callback);
	}
}

// deferred shading in use
int SlRenderer_IsDeferredShading()
{
	return g_SlRenderer_deferredShading;
}

namespace
{
	// set by the render thread whenever it answers a handshake (wakes SlRenderer_WaitFrameSlot)
	HANDLE g_SlRenderer_frameSlotEvent;
	volatile __int64 g_SlRenderer_load;
	unsigned int g_SlRenderer_split;
	unsigned int g_SlRenderer_handOverPending;
	void (*g_SlRenderer_handOverCallback)();
	DWORD g_SlRenderer_handOverThread;  // the thread that hands frames over (the one that set the callback)
	volatile __int64 g_SlRenderer_renderBusy;
	volatile __int64 g_SlRenderer_renderIdle;
	__int64 g_SlRenderer_frameStart;

	void SlRenderer_FrameSlotSignal()
	{
		if (g_SlRenderer_frameSlotEvent != 0)
		{
			SetEvent(g_SlRenderer_frameSlotEvent);
		}
	}
}

void SlRenderer_SetLoad(__int64 counts)
{
	InterlockedExchange64(&g_SlRenderer_load, counts);
}

unsigned int SlRenderer_FrameSlotFree()
{
	// the render thread signals the main thread semaphore when it reaches a handshake and then waits there for the
	// next one: a unit free means it is parked, done with every frame it was given
	return SlRenderer::ms_tMainThreadSemaphore.m_count > 0 ? 1u : 0u;
}

unsigned int SlRenderer_WaitFrameSlot(__int64 deadline)
{
	static SlPreciseWait wait;
	if (g_SlRenderer_frameSlotEvent == 0)
	{
		g_SlRenderer_frameSlotEvent = CreateEventA(0, FALSE, FALSE, 0);
	}
	for (;;)
	{
		if (SlRenderer_FrameSlotFree() != 0)
		{
			return 1;
		}
		if (deadline == 0)
		{
			WaitForSingleObject(g_SlRenderer_frameSlotEvent, INFINITE);
		}
		else if (wait.Until(deadline, g_SlRenderer_frameSlotEvent) == 0)
		{
			return SlRenderer_FrameSlotFree();
		}
	}
}

void SlRenderer_SetSplitHandOver(unsigned int split)
{
	g_SlRenderer_split = split;
}

unsigned int SlRenderer_HandOverPending()
{
	return g_SlRenderer_handOverPending;
}

void SlRenderer_SetHandOverCallback(void (*callback)())
{
	g_SlRenderer_handOverCallback = callback;
	g_SlRenderer_handOverThread = GetCurrentThreadId();
}

void SlRenderer_RenderTimes(__int64* busy, __int64* idle)
{
	*busy = InterlockedCompareExchange64(&g_SlRenderer_renderBusy, 0, 0);
	*idle = InterlockedCompareExchange64(&g_SlRenderer_renderIdle, 0, 0);
}

// the handshake's wait put off by the last hand-over: until the render thread has finished the frame before it
void SlRenderer_CompleteHandOver()
{
	if (g_SlRenderer_handOverPending == 0)
	{
		return;
	}
	SlRenderer::ms_tMainThreadSemaphore.Wait();
	g_SlRenderer_handOverPending = 0;
	if (g_SlRenderer_handOverCallback != 0)
	{
		g_SlRenderer_handOverCallback();
	}
}

void SlRenderer::Sync(SlRenderContext& context, void*)
{
	const __int64 load = g_SlRenderer_load;
	if (load > 0)
	{
		LARGE_INTEGER start;
		LARGE_INTEGER now;
		QueryPerformanceCounter(&start);
		do
		{
			YieldProcessor();
			QueryPerformanceCounter(&now);
		} while (now.QuadPart - start.QuadPart < load);
	}
	LARGE_INTEGER reached;
	QueryPerformanceCounter(&reached);
	if (g_SlRenderer_frameStart != 0)
	{
		InterlockedExchangeAdd64(&g_SlRenderer_renderBusy, reached.QuadPart - g_SlRenderer_frameStart);
	}
	ms_tMainThreadSemaphore.Signal();
	SlRenderer_FrameSlotSignal();
	ms_tRenderThreadSemaphore.Wait();
	LARGE_INTEGER passed;
	QueryPerformanceCounter(&passed);
	InterlockedExchangeAdd64(&g_SlRenderer_renderIdle, passed.QuadPart - reached.QuadPart);
	g_SlRenderer_frameStart = passed.QuadPart;
	if (SlFrameProfile_Active() != 0)
	{
		SlFrameProfile_AddRenderIdle(passed.QuadPart - reached.QuadPart);
	}
	SlGraphicsAllocator_Platform_TempAllocSwitchBuffers();
	++context.m_syncCount;
	for (ISlRenderEventCallback* callback = ms_pEventCallbacks[kSlRenderEvent_Sync]; callback != 0; callback = callback->m_pNext)
	{
		callback->ExecuteRenderEvent(context, callback);
	}
}

void SlRenderer::FlushQueue(SlRenderContext& context, void*)
{
	ms_tMainThreadSemaphore.Signal();
	SlRenderer_FrameSlotSignal();
	ms_tRenderThreadSemaphore.Wait();
	++context.m_syncCount;
}

void SlRenderer::Sync()
{
	// (split: the render thread is let past this handshake at once, and the main thread takes its answer later, at
	// SlRenderer_CompleteHandOver; a hand-over still pending is completed first, so the semaphore holds one answer at most)
	SlRenderer_CompleteHandOver();
	if (g_SlRenderer_split != 0)
	{
		QueueFunctionTask(&SlRenderer::Sync, 0, 0);
		ms_tRenderEvent.Signal();
		g_SlRenderer_handOverPending = 1;
		ms_tRenderThreadSemaphore.Signal();
		++ms_uiMainThreadCount;
		return;
	}
	QueueFunctionTask(&SlRenderer::Sync, 0, 0);
	ms_tRenderEvent.Signal();
	LARGE_INTEGER waitStart;
	QueryPerformanceCounter(&waitStart);
	ms_tMainThreadSemaphore.Wait();
	LARGE_INTEGER waitEnd;
	QueryPerformanceCounter(&waitEnd);
	if (SlFrameProfile_Active() != 0)
	{
		SlFrameProfile_AddSyncWait(waitEnd.QuadPart - waitStart.QuadPart);
	}
	ms_tRenderThreadSemaphore.Signal();
	++ms_uiMainThreadCount;
}

// three handshakes take everything queued through the render thread
void SlRenderer::FlushQueue(unsigned int flushPrims)
{
	SlRenderer_CompleteHandOver();
	if (flushPrims != 0)
	{
		QueueFunctionTask(&SlScene_FlushPrims, 0, 0);
	}
	for (int i = 3; i > 0; --i)
	{
		QueueFunctionTask(&SlRenderer::FlushQueue, 0, 0);
		ms_tRenderEvent.Signal();
		ms_tMainThreadSemaphore.Wait();
		ms_tRenderThreadSemaphore.Signal();
		++ms_uiMainThreadCount;
	}
}

// The render command ring: the game thread writes commands (16-byte headers {data, function,
// payload, size} followed by their payload) at the write position, the render thread consumes
// them up to its limit. A command that does not fit before the end is preceded by a wrap command
// that sends the render thread back to the start. Every queued command is counted and wakes the
// render thread when it sleeps. Commands are written under the command lock.
//
// the render thread restarts at the start of the ring
void SlRenderer::TaskBufferWrap(SlRenderContext&, void*)
{
	SlRenderer::ms_pRenderTasksRead = SlRenderer::ms_pRenderTasksStart;
}

// not in the original: the times the game thread found the ring full and waited for the render thread, and how
// long (QPC counts), for the self-test log (Plan C GPU isolation: a full ring passes a GPU stall on to the ticks)
unsigned int g_SlRenderer_ringWaits = 0;
__int64 g_SlRenderer_ringWaitTicks = 0;

namespace
{
	// Not in the original: a command queued with the ring full by the render thread, or by a thread that holds the
	// scene's lock. Neither can wait for room (only the render thread frees any, and the command it is on may want that
	// lock), so the command goes into a block of its own, run in its turn.
	struct RenderOverflow
	{
		RenderOverflow* m_pNext;
		unsigned int m_turn;  // the commands to run before it, counted as ms_uiRenderTaskRead counts them
	};
	const unsigned int kRenderOverflowHeader = 32;  // (the command stays 16-aligned)
	RenderOverflow* g_SlRenderer_overflow;  // the first to run first (changed under the command lock; only the render thread takes any out)
	volatile unsigned int g_SlRenderer_allocated;  // the commands given room so far (under the command lock)
}

// (the read position moves once a command has run: the write position reaching it from behind, after a wrap, leaves
// no room even when they are equal, if commands are left to run; the render thread at the start of the ring, running
// the first command there or held in it, had its commands written over and ran stale ones, hanging the game)
static int SlRenderer_RingFull(unsigned int size)
{
	char* const read = SlRenderer::ms_pRenderTasksRead;
	char* const write = SlRenderer::ms_pRenderTasksWrite;
	if (write < read)
	{
		return read <= write + size;
	}
	return write == read && SlRenderer::ms_uiRenderTaskRead != g_SlRenderer_allocated;
}

unsigned int SlRenderer_RingHalfFull()
{
	char* const read = SlRenderer::ms_pRenderTasksRead;
	char* const write = SlRenderer::ms_pRenderTasksWrite;
	const unsigned int ring = static_cast<unsigned int>(SlRenderer::ms_pRenderTasksEnd - SlRenderer::ms_pRenderTasksStart);
	const unsigned int queued = write >= read ? static_cast<unsigned int>(write - read) :
		ring - static_cast<unsigned int>(read - write);
	return queued >= ring / 2 || SlRenderer_RingFull(0) != 0 ? 1u : 0u;
}

// The command lock is released while this waits: the render thread takes it whenever a command it runs queues another.
// Another thread may take the room meanwhile, so the caller looks again.
static void SlRenderer_WaitRing(unsigned int size)
{
	SlRenderer::ms_tTaskMutex.Unlock();
	LARGE_INTEGER start;
	QueryPerformanceCounter(&start);
	LARGE_INTEGER frequency;
	QueryPerformanceFrequency(&frequency);
	unsigned int told = 0;
	LARGE_INTEGER end;
	while (SlRenderer_RingFull(size))
	{
		// the render thread, on the frame handed over, may wait for that frame's end (the particles') before it frees
		// any room: run it now, on the thread that hands frames over, rather than wait for ever
		if (g_SlRenderer_handOverPending != 0 && GetCurrentThreadId() == g_SlRenderer_handOverThread)
		{
			SlRenderer_CompleteHandOver();
			continue;
		}
		SwitchToThread();
		// a render thread that never frees the room (parked until a frame this thread would have to build) hangs
		// the game: said once, so a hang shows up in the log
		QueryPerformanceCounter(&end);
		if (told == 0 && end.QuadPart - start.QuadPart > 2 * frequency.QuadPart)
		{
			told = 1;
			OutputDebugStringA("SlRenderer: the render ring has been full for 2 s\n");
			fputs("SlRenderer: the render ring has been full for 2 s\n", stderr);
		}
	}
	QueryPerformanceCounter(&end);
	SlRenderer::ms_tTaskMutex.Lock();
	++g_SlRenderer_ringWaits;
	g_SlRenderer_ringWaitTicks += end.QuadPart - start.QuadPart;
}

static bool SlRenderer_HoldsSceneLock()
{
	const CRITICAL_SECTION* const section = SlSceneLock_Get().Section();
	return section->OwningThread == reinterpret_cast<HANDLE>(static_cast<ULONG_PTR>(GetCurrentThreadId()));
}

static void* SlRenderer_AllocOverflow(unsigned int size)
{
	RenderOverflow* const block = static_cast<RenderOverflow*>(_aligned_malloc(kRenderOverflowHeader + size, 16));
	block->m_pNext = 0;
	block->m_turn = g_SlRenderer_allocated;
	++g_SlRenderer_allocated;
	RenderOverflow** last = &g_SlRenderer_overflow;
	while (*last != 0)
	{
		last = &(*last)->m_pNext;
	}
	*last = block;
	return reinterpret_cast<char*>(block) + kRenderOverflowHeader;
}

void* SlRenderer::TaskQueueAlloc(unsigned int size)
{
	for (;;)
	{
		if (SlRenderer_RingFull(size))
		{
			if (g_tlsThreadLocalStorage.m_threadType == 2 || SlRenderer_HoldsSceneLock())
			{
				return SlRenderer_AllocOverflow(size);
			}
			SlRenderer_WaitRing(size);
			continue;
		}
		if (reinterpret_cast<size_t>(SlRenderer::ms_pRenderTasksEnd) > reinterpret_cast<size_t>(SlRenderer::ms_pRenderTasksWrite + size))
		{
			break;
		}
		SlRenderCommand* const wrap = reinterpret_cast<SlRenderCommand*>(SlRenderer::ms_pRenderTasksWrite);
		wrap->m_pData = 0;
		wrap->m_function.m_pTask = &SlRenderer::TaskBufferWrap;
		wrap->m_pPayload = 0;
		wrap->m_size = 0;
		SlRenderer::ms_pRenderTasksWrite = SlRenderer::ms_pRenderTasksStart;
		++g_SlRenderer_allocated;
		SlRenderer::ms_uiRenderTaskWrite.Increment();
		while (SlRenderer::ms_uiMakingDecision.Get() != 0)
		{
		}
		if (SlRenderer::ms_uiWaitEvent.Get() != 0)
		{
			SlRenderer::ms_tRenderEvent.Signal();
		}
	}
	char* const block = SlRenderer::ms_pRenderTasksWrite;
	SlRenderer::ms_pRenderTasksWrite = block + size;
	++g_SlRenderer_allocated;
	return block;
}

// a command whose call (its data and function, as the caller keeps them) is already made, with
// the caller's payload and no copy; the render thread is woken
void SlRenderer::AddRenderTask(ISlRenderCallback* ready, void* payload)
{
	SlRenderer::ms_tTaskMutex.Lock();
	SlRenderCommand* const command = static_cast<SlRenderCommand*>(SlRenderer::TaskQueueAlloc(sizeof(SlRenderCommand)));
	command->m_pData = ready->m_pData;
	command->m_function = ready->m_function;
	command->m_pPayload = payload;
	command->m_size = sizeof(SlRenderCommand);
	SlRenderer::ms_tTaskMutex.Unlock();
	SlRenderer::ms_uiRenderTaskWrite.Increment();
	while (SlRenderer::ms_uiMakingDecision.Get() != 0)
	{
	}
	if (SlRenderer::ms_uiWaitEvent.Get() != 0)
	{
		SlRenderer::ms_tRenderEvent.Signal();
	}
}

void RenderCommand_Submit(void*)
{
	SlRenderer::ms_tTaskMutex.Unlock();
	SlRenderer::ms_uiRenderTaskWrite.Increment();
	while (SlRenderer::ms_uiMakingDecision.Get() != 0)
	{
	}
	if (SlRenderer::ms_uiWaitEvent.Get() != 0)
	{
		SlRenderer::ms_tRenderEvent.Signal();
	}
}

// QueueFunctionTask copies a payload for a plain function (member tasks: AddRenderTask<T>, SlRenderer.h).
void SlRenderer::QueueFunctionTask(SlRenderTaskFn function, const void* payload, unsigned int size)
{
	SlRenderer::ms_tTaskMutex.Lock();
	const unsigned int payloadSize = (size + 0xF) & ~0xFu;
	SlRenderCommand* const command = static_cast<SlRenderCommand*>(SlRenderer::TaskQueueAlloc(payloadSize + sizeof(SlRenderCommand)));
	void* copy = const_cast<void*>(payload);
	if (payloadSize != 0)
	{
		copy = SlRenderCommandPayload(command);
		memcpy(copy, payload, size);
	}
	command->m_pData = 0;
	command->m_function.m_pTask = function;
	command->m_pPayload = copy;
	command->m_size = payloadSize + sizeof(SlRenderCommand);
	RenderCommand_Submit(copy);
}

// The render thread: it marks itself in its thread local kind, then runs the commands of the ring
// until the renderer shuts down. A command's function gets the render context and the payload, and
// the command's data too when it has any; the read position then moves by the command's size (the
// write side uses it as its limit). With nothing queued the thread sleeps on the wake event: the
// wake state goes to 2 for a sleeper, and 1 when a signal arrived that was not for this wait.
unsigned int SlRenderer::RenderThread(void*)
{
	g_tlsThreadLocalStorage.m_threadType = 2;
	while (SlRenderer::ms_bExitThread == 0)
	{
		SlRenderer::ms_uiMakingDecision.Set(1);
		if (SlRenderer::ms_uiRenderTaskRead != static_cast<unsigned int>(SlRenderer::ms_uiRenderTaskWrite.Get()))
		{
			SlRenderer::ms_uiMakingDecision.Set(0);
			RenderOverflow* const overflow = g_SlRenderer_overflow != 0 && g_SlRenderer_overflow->m_turn == SlRenderer::ms_uiRenderTaskRead ? g_SlRenderer_overflow : 0;
			if (overflow != 0)
			{
				const SlMutexLock lock(SlRenderer::ms_tTaskMutex);  // (another thread may be adding one)
				g_SlRenderer_overflow = overflow->m_pNext;
			}
			const SlRenderCommand* const command = reinterpret_cast<const SlRenderCommand*>(overflow != 0 ?
				reinterpret_cast<char*>(overflow) + kRenderOverflowHeader : SlRenderer::ms_pRenderTasksRead);
			if (command->m_pData == 0)
			{
				command->m_function.m_pTask(SlRenderer::ms_tRenderContext, command->m_pPayload);
			}
			else
			{
				command->m_function.m_pDataTask(SlRenderer::ms_tRenderContext, command->m_pPayload, command->m_pData);
			}
			if (overflow != 0)
			{
				_aligned_free(overflow);
			}
			else
			{
				SlRenderer::ms_pRenderTasksRead = SlRenderer::ms_pRenderTasksRead + command->m_size;
			}
			++SlRenderer::ms_uiRenderTaskRead;
		}
		else
		{
			SlRenderer::ms_uiWaitEvent.Set(1);
			SlRenderer::ms_uiMakingDecision.Set(0);
			if (SlFrameProfile_Active() != 0)
			{
				const __int64 waitStart = SlFrameProfile_Now();
				SlRenderer::ms_tRenderEvent.Wait();
				SlFrameProfile_AddRenderIdle(SlFrameProfile_Now() - waitStart);
			}
			else
			{
				SlRenderer::ms_tRenderEvent.Wait();
			}
			SlRenderer::ms_uiWaitEvent.Set(0);
		}
	}
	return 0;
}

// The renderer's end: the platform's and the display's shutdown run as tasks and are waited for, the
// render thread gets its last task and is woken and waited for; then its ring and its handles go.
void SlRenderer::Shutdown()
{
	ms_bExternal_Running = 0;
	ms_bShuttingDown = 1;
	QueueFunctionTask(&SlRenderer_Platform::PreShutdown, 0, 0);
	FlushQueue(1);
	ms_bInternal_Initialised = 0;
	QueueFunctionTask(&SlDisplay::Shutdown, 0, 0);
	FlushQueue(0);
	QueueFunctionTask(&SlRenderer::RenderTaskShutdown, 0, 0);
	ms_tRenderThreadSemaphore.Signal();
	SlRenderer::ms_tRenderEvent.Signal();
	ms_tThread.Wait(-1);
	if (SlRenderer::ms_pRenderTasksStart != 0)
	{
		g_SlRenderAllocator.Free(SlRenderer::ms_pRenderTasksStart);
	}
	SlRenderer::ms_pRenderTasksStart = 0;
	SlRenderer::ms_pRenderTasksEnd = 0;
	SlRenderer::ms_pRenderTasksRead = 0;
	SlRenderer::ms_pRenderTasksWrite = 0;
	SlRenderer::ms_tRenderEvent.Destroy();
	ms_tRenderThreadSemaphore.Destroy();
	ms_tMainThreadSemaphore.Destroy();
	ms_bShuttingDown = 0;
	g_SlRenderer_initialised = 0;
}

// The render context: the targets, buffers and viewports construct themselves; nothing is set yet.
SlRenderContext::SlRenderContext()
	: m_pMaterial(0),
	m_stateDepth(0)
{
	for (int i = 0; i < 8; ++i)
	{
		m_stageTextures[i] = 0;
	}
}

SlRenderContext::~SlRenderContext()
{
}

// Gives a stage a texture by hand (materials then leave the stage alone) and changes the sampler
// bits under the masks.
void SlRenderer_SetSampler(SlRenderContext& context, int stage, const SlSamplerState* state, const SlResPtr<SlTexture>* texture)
{
	if (texture->Get() != 0)
	{
		context.m_lockedStages |= 1u << stage;
	}
	else
	{
		context.m_lockedStages &= ~(1u << stage);
	}
	SlSamplerStateBlock words;
	words.m_values[0] = (context.m_samplerBits[stage].m_values[0] & ~state->m_masks[0]) | (state->m_values[0] & state->m_masks[0]);
	words.m_values[1] = (context.m_samplerBits[stage].m_values[1] & ~state->m_masks[1]) | (state->m_values[1] & state->m_masks[1]);
	SlSampler_Platform_Set(context, stage, &words, *texture);
}

// Binding the empty target makes the next real one rebind whatever it holds.
void SlRenderer::InvalidateCurrentRenderTarget(SlRenderContext& context)
{
	static const SlRenderTarget s_none;  // 0x00EECAB0
	SetRenderTarget(context, s_none, 0, 0);
}

void SlRenderer::ClearAssetReferences(SlRenderContext& context)
{
	ms_pClearVertexDeclaration.Reset();
	ms_pClearMaterial.Reset();
	context.m_pMaterial = 0;
	context.m_stateDepth = 0;
	for (int stage = 0; stage < 8; ++stage)
	{
		context.m_stageTextures[stage] = 0;
	}
}

// A render task: the quad the screen is cleared with, a declaration of a position and a colour with
// the "clearfp" material.
void SlRenderer::SetupClearPoly(SlRenderContext& context, void*)
{
	ms_pClearVertexDeclaration = SlVertexDeclaration_Create();
	SlVertexAttribute* const elements = ms_pClearVertexDeclaration->Open(context, 2);
	elements[0].Set(0, 0, SlVertexElementType_Float, 3, SlVertexElementUsage_Position);
	elements[1].Set(0, 12, SlVertexElementType_Float, 4, SlVertexElementUsage_TexCoord);
	ms_pClearVertexDeclaration->m_platform.Commit(context);
	ms_pClearMaterial = SlMaterial2_Allocate();
	ms_pClearMaterial->Instance(context, SlStringIdHash<17>::Calc("clearfp.material", kFnvOffsetBasis));
}

// The same targets again (unless forced) only change the viewport: the given one, or the whole of the
// target. No targets at all change nothing. The context remembers what was set.
void SlRenderer::SetRenderTarget(SlRenderContext& context, const SlRenderTarget& target, const SlViewport* viewport, unsigned int force)
{
	if (SlRenderTarget_Equal(target, context.m_renderTarget) != 0 && force == 0)
	{
		bool hasTarget = target.m_depth.Get() != 0;
		for (int i = 0; i < 4 && !hasTarget; ++i)
		{
			hasTarget = target.m_colour[i].m_texture.Get() != 0;
		}
		if (hasTarget)
		{
			if (viewport != 0)
			{
				SetViewport(context, *viewport);
			}
			else
			{
				const unsigned short width = static_cast<unsigned short>(SlRenderer_Platform::ms_iRenderTargetSize[0]);
				const unsigned short height = static_cast<unsigned short>(SlRenderer_Platform::ms_iRenderTargetSize[1]);
				const SlViewport whole(0, 0, width, height, 0.0f, 1.0f, 0, 0, width, height);
				SetViewport(context, whole);
			}
		}
	}
	else
	{
		SlRenderer_Platform::SetRenderTarget(context, target, viewport);
	}
	SlRenderTarget_Assign(context.m_renderTarget, target);
}

// the member-by-member assignment of one render target to another
void __stdcall SlRenderTarget_Assign(SlRenderTarget& destination, const SlRenderTarget& source)
{
	destination = source;
}

// The init command, on the render thread: nothing bound and every stage back to clamped linear
// filtering, the render device with room for its listeners, the thread's scratch, the device itself,
// the texture handlers with the default texture and materials, and the first render state.
void SlRenderer_RenderTaskInit(SlRenderContext& context, void* payload)
{
	SlRendererInitCommand* const command = static_cast<SlRendererInitCommand*>(payload);
	if (command->m_callback != 0)
	{
		command->m_callback(context, command);
	}
	SlSamplerState sampler;
	sampler.SetAddressU(SlTextureAddress_Clamp);
	sampler.SetAddressV(SlTextureAddress_Clamp);
	sampler.SetAddressW(SlTextureAddress_Clamp);
	sampler.SetMinFilter(SlTextureFilter_Linear);
	sampler.SetMagFilter(SlTextureFilter_Linear);
	sampler.SetMipFilter(SlTextureFilter_Linear);
	sampler.SetMaxAnisotropy(0);
	sampler.SetSrgb(0);
	sampler.SetMipLodBias(0);
	SlRenderer::ms_pEventCallbacks[kSlRenderEvent_BeginScene] = 0;
	SlRenderer::ms_pEventCallbacks[kSlRenderEvent_EndScene] = 0;
	SlRenderer::ms_pEventCallbacks[kSlRenderEvent_PrePresent] = 0;
	SlRenderer::ms_pEventCallbacks[kSlRenderEvent_PostPresent] = 0;
	SlRenderer::ms_pEventCallbacks[kSlRenderEvent_SetViewport] = 0;
	SlRenderer::ms_pEventCallbacks[kSlRenderEvent_Sync] = 0;
	SlRenderer::ms_pEventCallbacks[kSlRenderEvent_PreRender] = 0;
	SlRenderer::ms_pEventCallbacks[kSlRenderEvent_PostRender] = 0;
	SlRenderer::ms_pEventCallbacks[kSlRenderEvent_Unknown8] = 0;
	context.m_pMaterial = 0;
	for (unsigned int i = 0; i < 8; ++i)
	{
		context.m_boundBuffers[i] = 0;
	}
	for (unsigned int stage = 0; stage < 8; ++stage)
	{
		context.m_samplerBits[stage] = sampler;
		const SlResPtr<SlTexture> noTexture;
		SlRenderer_SetSampler(context, stage, &sampler, &noTexture);
	}
	context.m_boundMask = 0;
	context.m_vertexConstantSlots = 0;
	context.m_pixelConstantSlots = 0;
	context.m_lockedStages = 0;
	context.m_materialStages = 0;
	context.m_syncCount = 0;
	context.m_2dFlags = 0;
	context.m_viewportDepth = 0;
	g_SlRenderer_renderThreadId = GetCurrentThreadId();
	context.m_frame = 0;
	context.m_pQueuedFirst[0] = 0;
	context.m_pQueuedLast[0] = 0;
	context.m_pQueuedFirst[1] = 0;
	context.m_pQueuedLast[1] = 0;
	g_SlRenderDevice = new SlRenderDevice(command->m_renderer.m_listenerCount);
	SlGraphicsAllocator_Platform_TempAllocInit(command->m_renderer.m_scratchCount, command->m_renderer.m_scratchSize);
	context.CreateDevice(command->m_display);
	const unsigned int kTextureType = SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4;
	SlResourceDatabase::AddRegisterHandler(kTextureType, &SlTextureRegistration::RegisterTexture);
	SlResourceDatabase::AddUnRegisterHandler(kTextureType, &SlTextureRegistration::UnRegisterTexture);
	g_SlRenderer_DefaultTexture.m_pRegistered = SlMaterialRegistration::RegisterUserDefaultMaterial(
		context, g_SlRenderer_DefaultTexture.m_pData, g_SlRenderer_DefaultTexture.m_uSize, g_SlRenderer_DefaultTexture.m_pData2, g_SlRenderer_DefaultTexture.m_uSize2);
	SlMaterialRegistration::RegisterDefaultMaterials(context);
	context.m_stateDepth = 0;
	SlRenderContext::StateStackEntry& state = context.m_stateStack[0];
	state.m_block.m_values[0] = SlRenderStateManager::ms_tDefaultState.m_values[0];
	state.m_block.m_values[1] = SlRenderStateManager::ms_tDefaultState.m_values[1];
	state.m_block.m_values[2] = SlRenderStateManager::ms_tDefaultState.m_values[2];
	state.m_block.m_values[3] = SlRenderStateManager::ms_tDefaultState.m_values[3];
	state.m_masks[0] = 0;
	state.m_masks[1] = 0;
	state.m_masks[2] = 0;
	state.m_masks[3] = 0;
	// every bit differs, so that the first block sets all of it
	SlRenderStateManager_Platform::ms_tCurrentState[1] = ~SlRenderStateManager::ms_tDefaultState.m_values[1];
	SlRenderStateManager_Platform::ms_tCurrentState[2] = ~SlRenderStateManager::ms_tDefaultState.m_values[2];
	SlRenderStateManager_Platform::ms_tCurrentState[0] = ~SlRenderStateManager::ms_tDefaultState.m_values[0];
	SlRenderStateManager_Platform::ms_tCurrentState[3] = ~SlRenderStateManager::ms_tDefaultState.m_values[3];
	if (context.m_renderStates[D3DRS_SEPARATEALPHABLENDENABLE] != 1)
	{
		context.m_renderStates[D3DRS_SEPARATEALPHABLENDENABLE] = 1;
		context.m_pDevice->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, 1);
	}
	SlRenderStateManager_Platform::SetState(context, context.m_stateStack[context.m_stateDepth].m_block, 0);
	SlRenderer::SetupClearPoly(context, 0);
}

// The renderer started from the main thread: the allocators given, the command ring, the handshakes, the
// render thread and the init command it runs first. It is ready when the queue has gone through.
void SlRenderer::Init(SlRendererInitParams& params, SlDisplayInitParams& display, SlRendererInitCallback callback)
{
	g_SlRenderer_initialised = 1;
	if (g_tlsThreadLocalStorage.m_threadType == 0)
	{
		g_tlsThreadLocalStorage.m_threadType = 1;
	}
	const SlAllocator::HeapAllocator* const renderAllocator = params.m_pRenderAllocator;
	if (renderAllocator != 0)
	{
		g_SlRenderAllocator.Alloc = renderAllocator->m_pAllocLow;
		g_SlRenderAllocator.Alloc2 = renderAllocator->m_pAllocHigh;
		g_SlRenderAllocator.Free = renderAllocator->m_pFree;
	}
	const SlAllocator::HeapAllocator* const gpuAllocator = params.m_pGpuAllocator;
	if (gpuAllocator != 0)
	{
		g_SlRenderer_gpuAllocLow = gpuAllocator->m_pAllocLow;
		g_SlRenderer_gpuAllocHigh = gpuAllocator->m_pAllocHigh;
		g_SlRenderer_gpuFree = gpuAllocator->m_pFree;
	}
	SlRenderer::ms_bExitThread = 0;
	SlRenderer::ms_pRenderTasksStart = static_cast<char*>(g_SlRenderAllocator.Alloc(params.m_commandRingSize, 16));
	SlRenderer::ms_pRenderTasksEnd = SlRenderer::ms_pRenderTasksStart + params.m_commandRingSize - (sizeof(SlRenderCommand) + 8);  // room for TaskQueueAlloc's wrap command
	SlRenderer::ms_pRenderTasksRead = SlRenderer::ms_pRenderTasksStart;
	SlRenderer::ms_pRenderTasksWrite = SlRenderer::ms_pRenderTasksStart;
	SlRenderer::ms_uiRenderTaskRead = 0;
	g_SlRenderer_allocated = 0;
	SlRenderer::ms_uiRenderTaskWrite.Set(0);
	SlRenderer::ms_uiWaitEvent.Set(0);
	SlRenderer::ms_uiMakingDecision.Set(0);
	SlRenderer::ms_tRenderEvent.Create();
	ms_tRenderThreadSemaphore.Create(2, 0);
	ms_tMainThreadSemaphore.Create(2, 0);
	SlThreadCreationParams creation = { &SlRenderer::RenderThread, 0, params.m_stackSize, "SlRenderer", params.m_priority, params.m_affinity };
	ms_tThread.m_pEntry = creation.m_pEntry;
	ms_tThread.m_pData = creation.m_pData;
	ms_tThread.Run(creation);
	SlRenderer::ms_tTaskMutex.Lock();
	const unsigned int size = sizeof(SlRenderCommand) + (sizeof(SlRendererInitCommand) + 0xF & ~0xFu);
	SlRenderCommand* const block = static_cast<SlRenderCommand*>(SlRenderer::TaskQueueAlloc(size));
	SlRendererInitCommand* const command = static_cast<SlRendererInitCommand*>(SlRenderCommandPayload(block));
	block->m_pData = 0;
	block->m_function.m_pTask = &SlRenderer_RenderTaskInit;
	block->m_pPayload = command;
	block->m_size = size;
	command->m_renderer = params;
	command->m_display = display;
	command->m_callback = callback;
	RenderCommand_Submit(command);
	QueueFunctionTask(&SlRenderer::Sync, 0, 0);
	ms_bInternal_Initialised = 1;
	FlushQueue(1);
	ms_bExternal_Running = 1;
}

// The renderer's default init parameters: a 0x8000 listener map, the default allocators, a 1 MB
// command ring, two 512 KB scratch slots, and the render thread on the default stack and
// priority with affinity 2.
SlRendererInitParams::SlRendererInitParams()
{
	m_listenerCount = 0x8000;
	m_pRenderAllocator = 0;
	m_pGpuAllocator = 0;
	m_commandRingSize = 0x100000;
	m_scratchSize = 0x80000;
	m_scratchCount = 2;
	m_unknown18[0] = 0x100;
	m_unknown18[1] = 0;
	m_stackSize = 0;
	m_priority = 0;
	m_affinity = 2;
}

// The display's defaults: no window, Direct3D or device yet (they are made), 1280 x 720 in a
// window titled "Default Window", with a depth target.
SlDisplayInitParams::SlDisplayInitParams()
{
	m_window = 0;
	m_pD3D = 0;
	m_pDevice = 0;
	m_unknownC[0] = 0;
	m_unknownC[1] = 0;
	m_width = 1280;
	m_height = 720;
	m_title = "Default Window";
	m_fullScreen = 0;
	m_depthTarget = 1;
	m_noIntZ = 0;
}
