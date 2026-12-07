#pragma once
#include "vector"

class SlRenderContext;
struct SlRtPrimitive;

class SlPrimitivePool
{
public:
    ~SlPrimitivePool();
    void Initialise(unsigned int count);
    void Next();
    void Reset(bool);
    void Render(SlRenderContext &, unsigned int, int);
    // Render(SlRenderContext&, unsigned int, int);  // 0x0055EB50
    // Next();  // 0x006288B0
    SlPrimitivePool();  // 0x00629010
    // Reset(bool);  // 0x00629590
    // Initialise(unsigned int);  // 0x006298F0
    // ~SlPrimitivePool();  // 0x00629D20

    int m_current; // +0x0
    ::std::vector<struct SlRtPrimitive *> * m_pPrimitives; // +0x4
};

#include "ATG/SumoLibraries/Sdk/SlRuntimePrim/Common/SlRuntimePrimStreams.h"
#include "SlRender/Common/SlRenderBuffer.h"

// Base class given by hand (docs/Overrides.csv).
class SlRuntimePrimRenderBuffer : public ISlRenderBufferCB
{
public:
    virtual void cb_EndWrite(unsigned int);
    virtual void cb_Present_DeviceReset(SlRenderContext &);
    SlRuntimePrimRenderBuffer();
    virtual ~SlRuntimePrimRenderBuffer();
    virtual void cb_Init(SlRenderContext &, void *);
    virtual void cb_BeginWrite();
    virtual void cb_ReadComplete(SlRenderContext &);
    virtual void cb_RT_Lock(SlRenderContext &);
    virtual void cb_RT_Unlock(SlRenderContext &);
    // cb_Present_DeviceReset(SlRenderContext&);  // 0x00629020
    // cb_EndWrite(unsigned int);  // 0x00629050
    // cb_RT_Lock(SlRenderContext&);  // 0x006290E0
    // cb_RT_Unlock(SlRenderContext&);  // 0x00629110
    // cb_BeginWrite();  // 0x00629750
    // cb_ReadComplete(SlRenderContext&);  // 0x00629810
    // cb_Init(SlRenderContext&, void*);  // 0x006299E0
    // SlRuntimePrimRenderBuffer();  // 0x00629E10
    // ~SlRuntimePrimRenderBuffer();  // 0x00629EA0

    SlPrimitivePool m_pools[2]; // +0x30
    SlRuntimePrimStreamPair m_posCol; // +0x40
    SlRuntimePrimStreamPair m_posColTex; // +0x5C
    int m_bLost; // +0x78
};
