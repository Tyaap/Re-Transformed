#pragma once
#include "CSizedStringGen.h"
#include "HUDObject.h"

namespace HUD {
class HUDObject_GMTimer : public HUD::HUDObject
{
public:
    virtual ~HUDObject_GMTimer(); // 0x007178D0
    virtual void Reset() override; // 0x00717980
    virtual void Update(float) override; // 0x007179C0
    virtual void StartTransition(unsigned int) {} // 0x0068CB30

    // ~HUDObject_GMTimer();  // 0x00717800
    void InternalReset();  // 0x00717910
    void ShowText(unsigned int);  // 0x00717DC0
    void SetBarSize(float, float, unsigned int, unsigned int);  // 0x00717E20
    void SetRGB(unsigned int);  // 0x00717F00
    void FlashTimer();  // 0x00717F10
    HUDObject_GMTimer(unsigned int);  // 0x00717F60

    float m_maxTime; // +0x2C
    float m_time; // +0x30
    unsigned int m_unknown34; // +0x34
    unsigned int m_unknown38; // +0x38
    unsigned int m_unknown3C; // +0x3C
    float m_unknown40; // +0x40
    unsigned int m_mode; // +0x44
    CSizedStringGen m_text; // +0x48
    CSizedStringGen m_text2; // +0x5C
    unsigned int m_colour; // +0x70
    unsigned int m_lastColour; // +0x74
    int m_messageSent; // +0x78
    int m_warningShown; // +0x7C
    float m_flashTime; // +0x80
};
}
