#pragma once
#include "SlSceneManager/Common/SlSamplerState.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlRender/Common/SlResourceCounter.h"

class SlRenderContext;
class SlTexture;

extern SlResourceCounter g_SlSamplerCounter;  // 0x00EBFFD0

class SlSampler : public SlResourceHeader
{
public:
    // empty, with the default state: clamped, linear filtered, mip linear, anisotropy 1
    SlSampler()
    {
        m_stage = 0;
        m_pOwner = this;
        InterlockedIncrement(&g_SlSamplerCounter.m_count);
        m_state.m_bits.m_addressU = SlTextureAddress_Clamp;
        m_state.m_bits.m_addressV = SlTextureAddress_Clamp;
        m_state.m_bits.m_addressW = SlTextureAddress_Clamp;
        m_state.m_bits.m_minFilter = SlTextureFilter_Linear;
        m_state.m_bits.m_magFilter = SlTextureFilter_Linear;
        m_state.m_bits.m_mipFilter = SlTextureFilter_Linear;
        m_state.m_bits.m_maxAnisotropy = 1;
        m_state.m_bits.m_srgb = 0;
        m_state.m_bits.m_depthCompare = 0;
    }
    void SetTexture(SlRenderContext &, const SlResPtr<SlTexture> &);
    ~SlSampler();
    // ~SlSampler();  // 0x00447BE0
    // SetTexture(SlRenderContext&, const SlResPtr<SlTexture>&);  // 0x00447CB0
    void SetSamplerState(SlRenderContext&, const SlSamplerState&);  // 0x00447D20 [scored]

    // +0x0 m_nameHash, +0x4 m_pName, +0x8 m_refCount: SlResourceHeader
    SlResPtr<SlTexture> m_texture; // +0xC
    unsigned int m_stage; // +0x10
    SlSamplerWords m_state; // +0x14
    SlSampler * m_pOwner; // +0x1C
    char m_unknown20[0x8]; // up to the class size 0x28
};

SlSampler& __stdcall SlSampler_CopyFrom(SlSampler& sampler, const SlResPtr<SlSampler>& source);  // 0x00447C20
