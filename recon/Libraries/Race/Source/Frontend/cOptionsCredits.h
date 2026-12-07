#pragma once
#include "cFrontEndScene.h"

class cOptionsCredits : public ::cFrontEndScene
{
public:
    virtual ~cOptionsCredits(); // 0x007565D0
    virtual void TouchMenu_AreaReleased(unsigned int) override; // 0x008BF8F0
    virtual void PreUpdate() override; // 0x008BF5D0
    virtual void Update() override; // 0x008BF960
    virtual void PostUpdate() override; // 0x008BF710
    virtual void ClearData() override; // 0x008BF750
    virtual void Finish() override; // 0x008BF7B0

    static bool m_bPlaying;  // 0x00C562D8

    cOptionsCredits();  // 0x008BF5A0 [vtable-ref]

    float m_time; // +0x1C
};
