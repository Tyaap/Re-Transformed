#pragma once
namespace HUD { class WarningIndicatorParams; }

namespace HUD {
class HUDObject_IncomingMarker
{
public:
    virtual ~HUDObject_IncomingMarker() {} // 0x0071C910

    int IsFlashOn() const;  // 0x0071C0D0
    // ~HUDObject_IncomingMarker();  // 0x0071C100
    void Reset();  // 0x0071C950 [file-fp]
    void SetParams(const HUD::WarningIndicatorParams&);  // 0x0071C9E0 [const]
    HUDObject_IncomingMarker();  // 0x0071CF00

    int m_view; // +0x4
    int m_object; // +0x8
    int m_icon; // +0xC
    int m_arrow; // +0x10
    int m_unknown14; // +0x14
    float m_scale; // +0x18
    unsigned int m_weaponIcon; // +0x1C
    int m_refreshArrow; // +0x20
    float m_opacity; // +0x24
    float m_flashTimer; // +0x28
    float m_flashPeriod; // +0x2C
};
}

#include "HUDObject.h"

class Racer;

namespace HUD {
// Guessed: the names (behaviour). The lock-on reticle of the warning indicator in m_lockState (names kept from the old file-local consts).
enum WarningIndicatorLockState
{
    WarningIndicatorLockState_Hidden = 0,
    WarningIndicatorLockState_On = 1,
    WarningIndicatorLockState_Breaking = 2,
};

class HUDObject_WarningIndicator : public HUD::HUDObject
{
public:
    virtual ~HUDObject_WarningIndicator(); // 0x0071CD80
    virtual void Reset() override; // 0x0071CE70
    virtual void Update(float) override; // 0x0071C110
    virtual void StartTransition(unsigned int) {} // 0x0068CB30
    virtual void Show(unsigned int) override; // 0x0071CE80

    void SetLockOn(int, float, float, float, Racer*);  // 0x0071C320
    void InternalReset();  // 0x0071CE10 [scored]
    void SetMarker(const HUD::WarningIndicatorParams*, int);  // 0x0071CEE0
    HUDObject_WarningIndicator(unsigned int);  // 0x0071CF30

    HUD::WarningIndicatorLockState m_lockState; // +0x2C
    float m_flashTimer; // +0x30
    float m_blinkTimer; // +0x34
    int m_lockRefresh; // +0x38
    HUD::HUDObject_IncomingMarker m_markers[8]; // +0x3C
};
}
