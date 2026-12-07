#pragma once
#include "HUDTutorialString.h"
#include "HUDObject.h"

namespace HUD {
class HUDObject_Tutorial : public HUD::HUDObject
{
public:
    virtual ~HUDObject_Tutorial(); // 0x0071A5C0
    virtual void Reset() override; // 0x0071A650
    virtual void Update(float) override; // 0x007168C0

    HUDObject_Tutorial(unsigned int);  // 0x0071A520
    void SetString(unsigned int, const char*);  // 0x0071A6E0 [file-fp]
    void ShowString(unsigned int);  // 0x0071A750 [file-fp]
    void HideString(unsigned int);  // 0x0071A7F0 [fp-callees]

    HUD::HUDTutorialString m_strings[2]; // +0x2C
};
}
