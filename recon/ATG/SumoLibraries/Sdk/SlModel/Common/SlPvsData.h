#pragma once
#include "ATG/SumoLibraries/Sdk/SlModel/Common/SlPvsTypes.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"

namespace SlSimdMath { class SlVector4; }

class SlPvsData
{
public:
    int GetPvsVolume(const SlSimdMath::SlVector4&) const;  // 0x00426170

    char m_unknown0[0xC];
    const SlPvsTreeNode * m_pTree; // +0xC
    char m_unknown10[0x4];
    const SlSimdMath::SlMatrix4 * m_pVolumeTransforms; // +0x14
    int m_visibilityOff; // +0x18
    char m_unknown1C[0x8];
    unsigned int m_wordsPerViewport; // +0x24
    unsigned int * m_pVisibilityBits; // +0x28
};
