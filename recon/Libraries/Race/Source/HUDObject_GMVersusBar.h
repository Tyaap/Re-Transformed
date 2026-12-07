#pragma once
#include "HUDObject.h"

namespace HUD {
class HUDObject_GMVersusBar : public HUD::HUDObject
{
public:
    virtual void Reset() override; // 0x00716FF0
    virtual void Update(float) override; // 0x00717060
    virtual void OnTransitionOnStart() override; // 0x007168E0

    HUDObject_GMVersusBar(unsigned int);  // 0x00716F80
    void SetRacerInfo(unsigned int, unsigned int, float);  // 0x00717280

    int m_active[5]; // +0x2C
    int m_blink[5]; // +0x40
    float m_timer; // +0x54
    float m_baseX; // +0x58
    float m_baseY; // +0x5C
};
}
