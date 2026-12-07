#pragma once
#include "Libraries/Race/Source/RacingGame/WeaponEffect_Base.h"

class WeaponEffect_UFO : public ::WeaponEffect_Base
{
public:
    virtual ~WeaponEffect_UFO(); // 0x008B7990
    virtual void InitialiseService() override; // 0x008B78F0
    virtual void UpdateService(float) override; // 0x008B64B0
    virtual void Reset() override; // 0x008B6470
    virtual void EffectEnabled() override; // 0x008B7910
    virtual void UpdateEffect(float) override; // 0x008B6D90

    WeaponEffect_UFO();  // 0x008B7920 [scored]

    bool m_effectWasEnabled; // +0xA0
};
