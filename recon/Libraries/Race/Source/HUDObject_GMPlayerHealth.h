#pragma once
#include "HUDObject.h"

namespace HUD {
class HUDObject_GMPlayerHealth : public HUD::HUDObject
{
public:
    virtual void Reset() override; // 0x007185F0
    virtual void Update(float) override; // 0x00719000
    virtual void StartTransition(unsigned int) {} // 0x0068CB30

    void SetBarSize(float);  // 0x007185E0
    HUDObject_GMPlayerHealth(unsigned int);  // 0x00718D40
    void SetIcon(unsigned int);  // 0x00718D90

    float m_barSize; // +0x2C
    float m_lastBarSize; // +0x30
    float m_flashTime; // +0x34
    float m_time; // +0x38
};
}
