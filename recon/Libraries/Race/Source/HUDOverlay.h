#pragma once
#include "SlMemory/Common/SlMemory.h"
#include "HUDVersusOverlayScene.h"

namespace HUD {
class HUDOverlay
{
public:
    ~HUDOverlay();
    static HUD::HUDOverlay *m_Instance;  // 0x00BC72C8
    static HUD::HUDOverlay *GetInstance() { if (m_Instance == 0) { m_Instance = new HUD::HUDOverlay(); } return m_Instance; }  // 0x0079C080, a header inline
    HUDOverlay();  // 0x00674080
    void Setup();  // 0x006742B0
    void Destroy();  // 0x00674730
    // ~HUDOverlay();  // 0x006749C0
    void Update(float);  // 0x006749D0
    // GetInstance() static;  // 0x0079C080

    int m_setUp; // +0x0
    int m_count; // +0x4
    HUD::HUDVersusOverlayScene * m_scenes[5]; // +0x8
};
}
