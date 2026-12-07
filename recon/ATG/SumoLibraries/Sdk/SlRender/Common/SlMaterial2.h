#pragma once
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlConstantBuffer.h"
#include "SlShader.h"
#include "SlRender/PcDx9/SlMaterial2_Platform.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"

class SlRenderContext;

class SlMaterialBinding;
class SlRenderState;
class SlSampler;
class SlSamplerState;
class SlTexture;

// Base class given by hand (docs/Overrides.csv).
class SlMaterial2 : public SlResourceHeader
{
public:
    void SetTexture(SlRenderContext &, unsigned int, const void *);
    void Instance(SlRenderContext &, const SlResPtr<SlMaterial2> &);
    void RemoveTexture(SlRenderContext &, const SlResPtr<SlTexture> &);
    void SetBinding(SlRenderContext &, const SlResPtr<SlMaterialBinding> &);
    SlResPtr<SlShader> GetShader(SlRenderContext &) const;
    SlResPtr<SlSampler> GetSampler(SlRenderContext &, unsigned int) const;
    const SlShaderConstantDesc *FindBufferMember(SlRenderContext &, unsigned int, unsigned int *) const;
    SlMaterial2();  // 0x00425B90
    SlResPtr<SlConstantBuffer> GetConstantBuffer(unsigned int) const;  // 0x00425C50
    ~SlMaterial2();  // 0x00445E50
    void Set(SlRenderContext&, unsigned int, unsigned int);  // 0x00446030
    void Unset(SlRenderContext&);  // 0x00446050
    void Instance(SlRenderContext&, unsigned int);  // 0x004460E0
    // Instance(SlRenderContext&, const SlResPtr<SlMaterial2>&);  // 0x004461C0
    // SetTexture(SlRenderContext&, unsigned int, const SlResPtr<SlTexture>&);  // 0x004465A0 [scored]
    // RemoveTexture(SlRenderContext&, const SlResPtr<SlTexture>&);  // 0x004465D0
    void SetSamplerState(SlRenderContext&, unsigned int, const SlSamplerState&);  // 0x00446650 [callgraph3]
    // FindBufferMember(SlRenderContext&, unsigned int, unsigned int*) const;  // 0x00446690
    SlResPtr<SlTexture> GetTexture(SlRenderContext&, unsigned int) const;  // 0x004618A0
    // GetSampler(SlRenderContext&, unsigned int) const;  // 0x004618E0
    // SetBinding(SlRenderContext&, const SlResPtr<SlMaterialBinding>&);  // 0x0049DF40
    // GetShader(SlRenderContext&) const;  // 0x0049DF90

    SlResPtr<SlShader> m_shader; // +0xC
    SlResPtr<SlMaterialBinding > m_binding; // +0x10
    unsigned int m_stateCount; // +0x14
    SlRenderState * m_pStates; // +0x18
    SlRenderState ** m_ppPassStates; // +0x1C
    unsigned int m_samplerCount; // +0x20
    SlSampler * m_pSamplerArray; // +0x24
    unsigned int m_stageMask; // +0x28
    SlSampler * m_samplers[8]; // +0x2C
    unsigned int m_bufferCount; // +0x4C
    SlConstantBuffer * m_pBuffers; // +0x50
    SlConstantBuffer * m_pConstantBuffers[8]; // +0x54
    SlMaterial2_Platform m_platform; // +0x74
};

SlResPtr<SlMaterial2> SlMaterial2_Allocate();                            // 0x004258A0
void SlMaterial2_PlatformRegister(SlMaterial2* material, SlRenderContext* context);  // 0x00445F70
