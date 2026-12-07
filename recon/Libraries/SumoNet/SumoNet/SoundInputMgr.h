#pragma once
#include "Libraries/SumoNet/SumoNet/SoundInputMgrBase.h"

class SoundInputMgr : public SoundInputMgrBase
{
public:
    virtual void SetVolume(float) override; // 0x00489110
    virtual float GetVolume() override; // 0x00489140

    SoundInputMgr();

    static SoundInputMgr * Instance();  // 0x004890C0

    float m_volume; // +0x28
};
