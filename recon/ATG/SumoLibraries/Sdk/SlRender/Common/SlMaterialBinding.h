#pragma once
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlShader.h"
#include "SlPrimitive.h"

class SlMaterialBinding
{
public:
    void Create(SlRenderContext &, const SlResPtr<SlShader> &, SlResPtr<SlVertexDeclaration>);
    ~SlMaterialBinding();  // 0x00425AA0
    // Create(SlRenderContext&, const SlResPtr<SlShader>&, SlResPtr<SlVertexDeclaration>);  // 0x004471B0

    char m_unknown0[0x8];
    volatile long m_refCount; // +0x8
    SlResPtr<SlShader> m_shader; // +0xC
    unsigned int m_declarationCount; // +0x10
    SlResPtr<SlVertexDeclaration> m_declarations[4]; // +0x14
    SlMaterialBinding * m_pSelf; // +0x24
};

struct SlResourceCounter;
extern SlResourceCounter g_SlMaterialBindingCounter;  // 0x00EBFFC4
