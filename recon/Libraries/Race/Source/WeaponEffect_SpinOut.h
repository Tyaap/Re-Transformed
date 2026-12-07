#pragma once
#include "Libraries/Race/Source/RacingGame/WeaponEffect_Base.h"

class WeaponEffect_SpinOut : public ::WeaponEffect_Base
{
public:
    virtual ~WeaponEffect_SpinOut(); // 0x008B63D0
    virtual void InitialiseService() override; // 0x008B6320
    virtual void UpdateService(float) override; // 0x008B64B0
    virtual void Reset() override; // 0x008B6470
    virtual void EffectEnabled() override; // 0x008B6340
    virtual void UpdateEffect(float) override; // 0x008B6D90
    virtual float FilterAccn(float); // 0x008B6520

    WeaponEffect_SpinOut();  // 0x008B6360

    bool m_effectWasEnabled; // +0xA0
};
