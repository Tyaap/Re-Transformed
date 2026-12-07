#pragma once
#include "SlSceneManager/Common/SlResPtr.h"
#include "ATG/SumoLibraries/Sdk/SlRuntimePrim/Common/SlRuntimePrimPrefs.h"
#include "SlRenderBufferChain.h"
#include "SlRuntimePrimCallback.h"
#include "SlRender/Common/SlPrimitiveType.h"

class SlMaterial2;
class SlPrimPacket_PosCol;
class SlPrimPacket_PosColTex;
class SlPrimitiveCreationParams;
class SlRuntimePrimRenderBuffer;
class SlVertexDeclaration;

class SlRuntimePrim
{
public:
    static int GetPosColBuffer(SlMaterial2 *, SlPrimitiveType, unsigned int, unsigned int, SlPrimPacket_PosCol &, unsigned int, unsigned int, void (*)(const SlPrimitiveCreationParams *, SlRenderContext &, bool), void *);  // 0x00628970
    static int GetPosColTexBuffer(SlMaterial2 *, SlPrimitiveType, unsigned int, unsigned int, SlPrimPacket_PosColTex &, unsigned int, unsigned int, void (*)(const SlPrimitiveCreationParams *, SlRenderContext &, bool), void *);  // 0x00628CC0
    static SlRuntimePrimPrefs ms_Prefs;  // 0x00B192C4
    static SlResPtr<SlVertexDeclaration> ms_pvtxDeclaration_PosCol;  // 0x00BC6974
    static SlResPtr<SlVertexDeclaration> ms_pvtxDeclaration_PosColTex;  // 0x00BC693C
    static SlRuntimePrimRenderBuffer *ms_pReadBuffer;  // 0x00BC6930
    static SlRenderBufferChain<SlRuntimePrimRenderBuffer> ms_BufferChain;  // 0x00BC6940
    static int ms_bCanSubmit;  // 0x00BC6924
    static SlRuntimePrimRenderBuffer *ms_pWriteBuffer;  // 0x00BC6928
    static SlRuntimePrimRenderBuffer *ms_pSubmitBuffer;  // 0x00BC692C
    static ISlRuntimePrimCallback *ms_pCallbacks;  // 0x00BC6934
    static int ms_bInitialised;  // 0x00BC6938
    static SlRuntimePrimRenderBuffer *EndWrite();
    static void Shutdown_Task(SlRenderContext &, void *);
    static const unsigned int ms_uiMaxFramesToBuffer;  // 0x009F39D8
    static void Init();
    static void Init_RT_Task(SlRenderContext &, void *);
    static SlRuntimePrimRenderBuffer *BeginWrite();
    static void SetReadBuffer(SlRenderContext &, SlRuntimePrimRenderBuffer *);
    // SetReadBuffer(SlRenderContext&, SlRuntimePrimRenderBuffer*);  // 0x0055EC80
    // EndWrite() static;  // 0x006285C0
    // Init() static;  // 0x006286E0
    static void Shutdown();  // 0x00628700
    // GetPosColBuffer(SlMaterial2*, SlPrimitiveType, unsigned int, unsigned int, SlPrimPacket_PosCol&, unsigned int, unsigned int, void (const SlPrimitiveCreationParams*, SlRenderContext&, bool)*, void*) static;  // 0x00628970
    // GetPosColTexBuffer(SlMaterial2*, SlPrimitiveType, unsigned int, unsigned int, SlPrimPacket_PosColTex&, unsigned int, unsigned int, void (const SlPrimitiveCreationParams*, SlRenderContext&, bool)*, void*) static;  // 0x00628CC0
    // Shutdown_Task(SlRenderContext&, void*) static;  // 0x006292C0
    // Init_RT_Task(SlRenderContext&, void*) static;  // 0x0062A090
};
