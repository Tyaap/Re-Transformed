#pragma once
#include "SlRender/Common/SlRenderBufferChainBase.h"

class ISlRenderBufferCB
{
public:
    virtual void cb_Init(SlRenderContext &, void *) {}
    virtual void cb_Shutdown(SlRenderContext &) {}
    virtual void cb_BeginWrite() {}
    virtual void cb_EndWrite(unsigned int) {}
    virtual void cb_BeginRead(SlRenderContext &) {}
    virtual void cb_ReadComplete(SlRenderContext &) {}
    virtual void cb_RT_Lock(SlRenderContext &) {}
    virtual void cb_RT_Unlock(SlRenderContext &) {}
    virtual void cb_Present_DeviceReset(SlRenderContext &) {}
    virtual ~ISlRenderBufferCB();
    void BeginRead(SlRenderContext &);
    ISlRenderBufferCB();  // 0x004DC0B0
    // ~ISlRenderBufferCB();  // 0x004DC120
    // BeginRead(SlRenderContext&);  // 0x0055E3E0

    int m_index; // +0x4
    ISlRenderBufferCB * m_pNext; // +0x8
    unsigned int m_writing; // +0xC
    SlRenderBufferChainBase * m_pChain; // +0x10
    unsigned int m_unknown14; // +0x14
    ISlRenderBufferCB * m_pNextQueued; // +0x18
    unsigned int m_queuedFrame; // +0x1C
    unsigned int m_unknown20; // +0x20
    unsigned int m_readPending; // +0x24
    unsigned int m_locked; // +0x28
    unsigned int m_unknown2C; // +0x2C
};
