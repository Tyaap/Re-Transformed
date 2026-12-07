#pragma once
#include "SlSceneManager/Common/SlResPtr.h"

struct IDirect3DVertexBuffer9;

class SlRenderContext;
class SlVertexDeclaration;
class SlVertexStream;

class SlVertexStream_Platform
{
public:
    // m_lockFlags: the D3D9 lock flags and one bit of its own (Guessed: the name)
    enum
    {
        kLockFlag_DeviceLost = 0x40000000     // set by OnDeviceLost, cleared before the next Lock
    };

    explicit SlVertexStream_Platform(SlVertexStream &owner);
    void Set(SlRenderContext &, unsigned int, const SlResPtr<SlVertexDeclaration> &, unsigned int);  // 0x00447430
    void Create(SlRenderContext&, void*);  // 0x004472D0
    void Lock(SlRenderContext&, unsigned int, unsigned int, void*);  // 0x00447360
    void Unlock(SlRenderContext&);  // 0x00447400
    void Set(SlRenderContext&, unsigned int, void*, unsigned int);  // 0x00447430
    void CreateFromInitialData(SlRenderContext&);  // 0x00447460

    SlVertexStream * m_pOwner; // +0x0
    IDirect3DVertexBuffer9 * m_pVertexBuffer; // +0x4
    unsigned int m_lockFlags; // +0x8
    void * m_pInitialData; // +0xC
    unsigned int m_usage; // +0x10
    unsigned int m_pool; // +0x14
};
