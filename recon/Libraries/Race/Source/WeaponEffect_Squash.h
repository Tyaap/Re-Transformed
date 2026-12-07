#pragma once
#include "Libraries/Race/Source/RacingGame/WeaponEffect_Base.h"

class WeaponEffect_Squash : public ::WeaponEffect_Base
{
public:
    virtual ~WeaponEffect_Squash(); // 0x008B5260
    virtual void InitialiseService() override; // 0x008B51D0
    virtual void UpdateService(float) override; // 0x008B64B0
    virtual void Reset() override; // 0x008B6470
    virtual void EffectEnabled() { WeaponEffect_Base::EffectEnabled(); } // 0x008B7910
    virtual void UpdateEffect(float) override; // 0x008B6D90

    WeaponEffect_Squash();  // 0x008B51F0

    bool m_effectWasEnabled; // +0xA0
};
