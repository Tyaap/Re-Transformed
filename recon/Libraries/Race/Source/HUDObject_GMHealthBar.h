#pragma once
#include "CSizedStringGen.h"
#include "HUDObject.h"

namespace HUD {
class HUDObject_GMHealthBar : public HUD::HUDObject
{
public:
    virtual ~HUDObject_GMHealthBar(); // 0x00718610
    virtual void Reset() override; // 0x007186D0
    virtual void Update(float) override; // 0x00718750
    virtual void StartTransition(unsigned int) {} // 0x0068CB30

    void InternalReset();  // no PC copy

    void SetBarSize(float);  // 0x00718900
    void SetBarCount(unsigned int);  // 0x00718950
    void ShowPursuitIcon(unsigned int);  // 0x007189A0
    void SetText(unsigned int);  // 0x00718A00 [fp-callees]
    void ShowText(unsigned int);  // 0x00718A60
    void SetRGB(unsigned int);  // 0x00718AC0
    void SetCentered();  // 0x00718D00 [file-fp]
    HUDObject_GMHealthBar(unsigned int);  // 0x00718F00

    int m_barCount; // +0x2C
    int m_lastBarCount; // +0x30
    float m_barSize; // +0x34
    float m_lastBarSize; // +0x38
    unsigned int m_unknown3C; // +0x3C
    unsigned int m_unknown40; // +0x40
    int m_sizeMode; // +0x44
    float m_lastValue; // +0x48
    CSizedStringGen m_text; // +0x4C
    unsigned int m_colour; // +0x60
};
}
