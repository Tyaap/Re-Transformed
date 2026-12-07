#pragma once
#include "CSizedStringGen.h"
#include "HUDObject.h"

namespace HUD {
class HUDObject_GMTimeAttackWT : public HUD::HUDObject
{
public:
    virtual ~HUDObject_GMTimeAttackWT(); // 0x007149D0
    virtual void Reset() override; // 0x00714750
    virtual void Update(float) override; // 0x00714A10
    virtual void StartTransition(unsigned int) {} // 0x0068CB30

    void ClearText();  // 0x007146E0 folded into HUD::HUDObject_GMTimeAttack::ClearText on PC (identical code)

    // ~HUDObject_GMTimeAttackWT();  // 0x00714640
    HUDObject_GMTimeAttackWT(unsigned int);  // 0x00714770
    void SetTimes(float, float, float, float);  // 0x00714AB0 [file-fp]
    void SetText(float, float, int);  // 0x00714C20
    void SetIcons(unsigned int, unsigned int);  // 0x00714E80 [const]

    CSizedStringGen * m_text0; // +0x2C
    CSizedStringGen * m_time; // +0x30
    CSizedStringGen * m_target; // +0x34
    CSizedStringGen * m_delta; // +0x38
    CSizedStringGen * m_text4; // +0x3C
    float m_messageTimer; // +0x40
    unsigned int m_targetIcon; // +0x44
};
}
