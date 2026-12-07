#pragma once
#include "HUDObject.h"

namespace HUD {
class HUDObject_GMDRCReticule : public HUD::HUDObject
{
public:
    virtual void Reset() override; // 0x00718070
    virtual void Update(float) {} // 0x0068CB30
    virtual void StartTransition(unsigned int) {} // 0x0068CB30

    HUDObject_GMDRCReticule(unsigned int);  // 0x00718090
    void ShowReticule();  // 0x007180D0 [scored]
    void HideReticule();  // 0x007181D0
    void SetPosition(float, float);  // 0x00718200

    float m_x; // +0x2C
    float m_y; // +0x30
};
}
