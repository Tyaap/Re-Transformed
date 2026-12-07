#pragma once
#include "cFrontEndScene.h"

class cStartup : public ::cFrontEndScene
{
public:
    virtual ~cStartup(); // 0x007565D0
    virtual void PreUpdate() override; // 0x00756610
    virtual void Update() override; // 0x00756860
    virtual void PostUpdate() override; // 0x007564F0
    virtual void Finish() override; // 0x00756530

    cStartup();  // 0x007564C0 [vtable-ref]

    float m_timer; // +0x1C
};
