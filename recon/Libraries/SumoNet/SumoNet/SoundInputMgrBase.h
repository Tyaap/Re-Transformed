#pragma once
#include "Libraries/SumoNet/SumoNet/SoundInputSlot.h"

class SoundInputMgrBase
{
public:
    virtual bool Initialize(); // 0x0048B1A0
    virtual void Term() {} // 0x0075B850
    virtual unsigned int GetMicCount() { return m_MicCount; }  // slot 2 (Wwise sound input sample; PC: folded getter 0x00819780) // 0x00819780
    virtual unsigned int GetMicDeviceID(unsigned int); // 0x00489060
    virtual void SetVolume(float) {} // 0x0068CB30
    virtual float GetVolume(); // 0x00489070
    virtual ~SoundInputMgrBase() {} // 0x00489080

    SoundInputMgrBase() { m_MicCount = 0; }

    SoundInputSlot m_slots[4]; // +0x4
    unsigned int m_MicCount; // +0x24
};
