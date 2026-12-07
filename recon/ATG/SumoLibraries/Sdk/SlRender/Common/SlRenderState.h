#pragma once
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlRenderStateTypes.h"

class SlRenderState
{
public:
    SlRenderState() { m_masks[0] = 0; m_masks[1] = 0; m_masks[2] = 0; m_masks[3] = 0; }  // no state change marked (0x00636320)
    // Guessed: the setter names (inline on the Wii U), after the field each sets in both value sets
    void SetDepthWriteEnable(int, int);
    void SetCullCounterClockwise(int, int);
    void SetCullEnable(int, int);
    void SetColourWriteMask(int, int);
    void SetSrcBlend(int, int);
    void SetDestBlend(int, int);
    void Set(const SlRenderState&);  // 0x00447A50 [scored]
    // SetCullEnable(int, int);  // 0x00448EC0
    // SetDepthWriteEnable(int, int);  // 0x00448EF0
    // SetColourWriteMask(int, int);  // 0x00454760
    // SetDestBlend(int, int);  // 0x00457FE0
    // SetSrcBlend(int, int);  // 0x00458010
    // SetCullCounterClockwise(int, int);  // 0x00524CF0

    union { unsigned int m_values[4]; SlRenderStateBlendBits m_blend; SlRenderStateBits m_bits; }; // +0x0
    unsigned int m_masks[4]; // +0x10
    union { unsigned int m_values2[4]; SlRenderStateBits m_bits2; }; // +0x20
};
