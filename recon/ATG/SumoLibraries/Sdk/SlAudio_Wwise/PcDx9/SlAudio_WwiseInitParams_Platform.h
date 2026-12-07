#pragma once
#include "SlAudio_WwiseMemoryHooks.h"

class SlAudio_WwiseInitParams_Platform
{
public:
    SlAudio_WwiseInitParams_Platform();  // 0x0059E3D0

    unsigned int m_lEngineDefaultPoolSize; // +0x0
    float m_lEngineDefaultPoolRatioThreshold; // +0x4
    unsigned short m_numRefillsInVoice; // +0x8
    int m_audioQuality; // +0xC
    bool m_globalFocus; // +0x10
    SlAudio_WwiseAllocHookFn m_pAllocHook; // +0x14
    SlAudio_WwiseFreeHookFn m_pFreeHook; // +0x18
    SlAudio_WwiseVirtualAllocHookFn m_pVirtualAllocHook; // +0x1C
    SlAudio_WwiseVirtualFreeHookFn m_pVirtualFreeHook; // +0x20
    int m_ioThreadPriority; // +0x24
    unsigned int m_ioThreadAffinityMask; // +0x28
    unsigned int m_ioThreadStackSize; // +0x2C
};
