#pragma once
#include "CSizedStringGen.h"
#include "HUDObject.h"

namespace HUD {
class HUDObject_GMChickenLegHealth : public HUD::HUDObject
{
public:
    virtual ~HUDObject_GMChickenLegHealth(); // 0x0071A960
    virtual void Reset() override; // 0x0071AB90
    virtual void Update(float) override; // 0x0071AA20
    virtual void StartTransition(unsigned int) {} // 0x0068CB30

    HUDObject_GMChickenLegHealth(unsigned int);  // 0x0071A860
    void SetValue(float);  // 0x0071AB40

    int m_count; // +0x2C
    unsigned int m_unknown30; // +0x30
    float m_level; // +0x34
    float m_displayValue; // +0x38
    float m_targetValue; // +0x3C
    unsigned int m_unknown40; // +0x40
    int m_showBar; // +0x44
    float m_lastValue; // +0x48
    CSizedStringGen m_text; // +0x4C
};
}
