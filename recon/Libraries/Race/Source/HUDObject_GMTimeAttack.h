#pragma once
#include "CSizedStringGen.h"
#include "HUDObject.h"

namespace HUD {
class HUDObject_GMTimeAttack : public HUD::HUDObject
{
public:
    virtual ~HUDObject_GMTimeAttack(); // 0x00715360
    virtual void Reset() override; // 0x00714750
    virtual void Update(float) override; // 0x007153A0
    virtual void StartTransition(unsigned int) {} // 0x0068CB30

    void ClearText();  // 0x007146E0
    // ~HUDObject_GMTimeAttack();  // 0x00714FC0
    HUDObject_GMTimeAttack(unsigned int);  // 0x00715100
    void SetTimes(float, float, float, float);  // 0x00715420 [file-fp]
    void SetText(float, float, int);  // 0x007155B0

    CSizedStringGen * m_time; // +0x2C
    CSizedStringGen * m_text1; // +0x30
    CSizedStringGen * m_target; // +0x34
    CSizedStringGen * m_delta; // +0x38
    CSizedStringGen * m_text4; // +0x3C
    float m_splitTimer; // +0x40
};
}

void TimeToMinSecMillis(float time, unsigned int* minutes, unsigned int* seconds, unsigned int* milliseconds);  // 0x00715060
