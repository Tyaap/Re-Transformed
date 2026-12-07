#pragma once
#include "SeCore/Common/SePtr.h"
#include "HUDOverlayDisplayListNode.h"

namespace HUD {
class HUDVersusOverlayScene
{
public:
    // the steps of the scene (m_state); Guessed: the names, from each step's work
    enum State
    {
        kState_WaitSetup,
        kState_CreateScene,
        kState_Idle,
        kState_ShowResult,
        kState_HoldResult,
        kState_HideResult
    };

    HUDVersusOverlayScene() : m_pName(0), m_state(kState_WaitSetup), m_timer(0.0f) {}  // inline (HUD::HUDOverlay::Setup)
    ~HUDVersusOverlayScene();  // 0x006744C0
    void Update(float);  // 0x00674790

    const char * m_pName; // +0x0
    unsigned int m_index; // +0x4
    int m_state; // +0x8
    float m_timer; // +0xC
    SePtr<HUD::HUDOverlayDisplayListNode > m_node; // +0x10
};
}
