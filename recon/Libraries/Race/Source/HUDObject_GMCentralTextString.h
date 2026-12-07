#pragma once
#include "HUDObject.h"

namespace HUD {
// Guessed: the names (behaviour). The central text string in m_eState; no code stores or tests 0 or 1; the old kState_Shown = 2 was the showing state.
enum CentralTextState
{
    CentralTextState_Showing = 2,  // ShowString; the on animation plays
    CentralTextState_Shown = 3,  // held for m_fDisplayTime
    CentralTextState_Hiding = 4,  // HideString; the off animation plays
    CentralTextState_Hide = 5,  // Update hides the object
};

class HUDObject_GMCentralTextString : public HUD::HUDObject
{
public:
    virtual void Reset() override; // 0x00714540
    virtual void Update(float) override; // 0x00718440
    virtual void StartTransition(unsigned int) {} // 0x0068CB30

    HUDObject_GMCentralTextString(unsigned int);  // 0x00718290
    void ShowString();  // 0x00718310 [scored]
    void HideString();  // 0x00718380 [scored]
    void SetText(unsigned int, float);  // 0x007183C0 [file-fp]
    int IsFinished();  // 0x00718410 [fp-callees]

    HUD::CentralTextState m_eState; // +0x2C
    float m_fDisplayTime; // +0x30
};
}
