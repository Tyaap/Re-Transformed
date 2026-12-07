#pragma once
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlRendererInitCommand.h"
#include "SlRenderEventCallback.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlRenderCommand.h"
#include "SlParticle/Common/SlInterlockedS32.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlEventSlow.h"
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
    static void Init(SlRendererInitParams &params, SlDisplayInitParams &display, SlRendererInitCallback callback);  // 0x00440EE0
    static void TriggerEvent(SlRenderContext &context, SlRenderEvent event);  // 0x004427F0
    static SlResPtr<SlVertexDeclaration> ms_pClearVertexDeclaration;  // 0x00EBEF5C
    static SlResPtr<SlMaterial2> ms_pClearMaterial;  // 0x00EBFF84
    static SlThread_Platform ms_tThread;  // 0x00BC1B64 the render thread
    template <class T> static void AddRenderTask(T* pObject, typename ::classCallbackCallback<T>::M member, const void* pData, unsigned int uiSize) { ms_tTaskMutex.Lock(); const unsigned int uiDataSize = (uiSize + 3) & ~3u; const unsigned int uiTaskSize = ((uiDataSize + sizeof(::classCallbackCallback<T>) + 0xF) & ~0xFu) + 0x10; SlRenderCommand* const pTask = static_cast<SlRenderCommand*>(TaskQueueAlloc(uiTaskSize)); ::classCallbackCallback<T>* const pCallback = reinterpret_cast< ::classCallbackCallback<T>*>(reinterpret_cast<char*>(pTask + 1) + uiDataSize); void* pPayload = const_cast<void*>(pData); if (uiDataSize != 0) { pPayload = pTask + 1; memcpy(pPayload, pData, uiDataSize); } pCallback->m_member = member; pCallback->m_pObject = pObject; pTask->m_function.m_pDataTask = &::classCallbackCallback<T>::CallCall; pTask->m_pData = pCallback; pTask->m_pPayload = pPayload; pTask->m_size = uiTaskSize; ms_tTaskMutex.Unlock(); ms_uiRenderTaskWrite.Increment(); while (ms_uiMakingDecision.Get() != 0) { } if (ms_uiWaitEvent.Get() != 0) { ms_tRenderEvent.Signal(); } }
    template <class T> static void* AllocRenderTask(T* pObject, typename ::classCallbackCallback<T>::M member, unsigned int uiSize) { ms_tTaskMutex.Lock(); const unsigned int uiDataSize = (uiSize + 3) & ~3u; const unsigned int uiTaskSize = ((uiDataSize + sizeof(::classCallbackCallback<T>) + 0xF) & ~0xFu) + 0x10; SlRenderCommand* const pTask = static_cast<SlRenderCommand*>(TaskQueueAlloc(uiTaskSize)); void* const pPayload = pTask + 1; ::classCallbackCallback<T>* const pCallback = reinterpret_cast< ::classCallbackCallback<T>*>(static_cast<char*>(pPayload) + uiDataSize); pCallback->m_member = member; pCallback->m_pObject = pObject; pTask->m_size = uiTaskSize; pTask->m_function.m_pDataTask = &::classCallbackCallback<T>::CallCall; pTask->m_pData = pCallback; pTask->m_pPayload = pPayload; return pPayload; }  // the payload of a member task built in place, the lock held until RenderCommand_Submit (name guessed; the folded single-inheritance copy 0x00542740)
    static void QueueFunctionTask(SlRenderTaskFn function, const void *payload, unsigned int size);  // 0x004266A0
    static ISlRenderEventCallback *ms_pEventCallbacks[kSlRenderEvent_Count];  // 0x00E98FD8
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
    static void SetConstantBuffer(SlRenderContext& context, unsigned int slot, SlConstantBuffer* buffer) { const unsigned int bit = 1u << slot; if (buffer == 0) { context.m_boundBuffers[slot] = 0; context.m_boundMask &= ~bit; } else { context.m_boundBuffers[slot] = buffer; context.m_boundMask |= bit; } context.m_vertexConstantsSet &= ~bit; context.m_pixelConstantsSet &= ~bit; SlRenderer_Platform::SetConstantBuffer(context, slot, buffer); }  // in line at every PC site (SlModelLibrary.cpp, SlModel.cpp; no PC copy)
    // QueueFunctionTask(void (*)(SlRenderContext&, void*), const void*, unsigned int) static;  // 0x004266A0
    // Init(SlRendererInitParams&, SlDisplayInitParams&, void (SlRenderContext&, void*)*) static;  // 0x00440EE0
    // Shutdown();  // 0x004410E0
    // TaskQueueAlloc(unsigned int) static;  // 0x00441230
    static void AddRenderTask(ISlRenderCallback*, void*);  // 0x00441340
    static void Sync();  // 0x004413D0
    static void FlushQueue(unsigned int);  // 0x00441490
    // RenderThread(void*) static;  // 0x00441580
    static void TaskBufferWrap(SlRenderContext&, void*);  // 0x004416B0
    static void ClearAssetReferences(SlRenderContext&);  // 0x004416C0 [file-fp]
    static void RenderTaskShutdown(SlRenderContext&, void*);  // 0x004417B0
    static void SetupClearPoly(SlRenderContext&, void*);  // 0x00441E40
    static void Sync(SlRenderContext&, void*);  // 0x00442000
    static void FlushQueue(SlRenderContext&, void*);  // 0x004420B0
    static void SetRenderTarget(SlRenderContext&, const SlRenderTarget&, const SlViewport*, unsigned int);  // 0x00442140 [callgraph3]
    static void InvalidateCurrentRenderTarget(SlRenderContext&);  // 0x00442390 [file-fp]
    static void PushViewport(SlRenderContext&, const SlViewport&);  // 0x00442450
    static void PopViewport(SlRenderContext&);  // 0x004424A0
    static void SetViewport(SlRenderContext&, const SlViewport&);  // 0x004424D0
    static SlViewport * GetCurrentViewport(SlRenderContext&);  // 0x00442520
    // TriggerEvent(SlRenderContext&, SlRenderEvent) static;  // 0x004427F0
    // AddRenderTask<SumoAvatarInstance>(SumoAvatarInstance*, void (SumoAvatarInstance::*)(SlRenderContext&, void*), const void*, unsigned int) static;  // 0x0044CCB0
    // AddRenderTask<AfterburnerWaterShaderDefinitionNode>(AfterburnerWaterShaderDefinitionNode*, void (AfterburnerWaterShaderDefinitionNode::*)(SlRenderContext&, void*), const void*, unsigned int) static;  // 0x00454690
    // AddRenderTask<SeInstanceLightNode>(SeInstanceLightNode*, void (SeInstanceLightNode::*)(SlRenderContext&, void*), const void*, unsigned int) static;  // 0x00539B30
    // AllocRenderTask<SeInstanceEntityNode>(SeInstanceEntityNode*, void (SeInstanceEntityNode::*)(SlRenderContext&, void*), unsigned int) static;  // 0x00542740
    // AddRenderTask<BoatShadow>(BoatShadow*, void (BoatShadow::*)(SlRenderContext&, void*), const void*, unsigned int) static;  // 0x008A39A0
};

void RenderCommand_Submit(void*);    // 0x00440D50
void __stdcall SlRenderTarget_Assign(SlRenderTarget& destination, const SlRenderTarget& source);  // 0x00442290
void SlRenderer_SetSamplerTexture(SlRenderContext& context, int stage, const SlSamplerState* state, const SlResPtr<SlTexture>* texture);  // 0x00442820
int SlRenderer_IsDeferredShading();  // 0x004428C0

extern unsigned int g_AppliedState[4];          // 0x00E990E8
extern int g_SlRenderer_Initialised;                                        // 0x00E9A8CC
