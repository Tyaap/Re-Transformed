#pragma once
#include "HomingReticulePosition.h"
#include "HUDObject.h"

namespace HUD {
class HUDObject_HomingReticule : public HUD::HUDObject
{
public:
    virtual void Reset() override; // 0x0071B680
    virtual void Update(float) override; // 0x0071B730
    virtual void OnTransitionOffEnd() override; // 0x0071B6B0

    HUDObject_HomingReticule(unsigned int);  // 0x0071B6C0 [vtable-ref]
    void ApplyScaling() const;  // 0x0071B800 [const]
    void SetPosition(const HUD::HomingReticulePosition&);  // 0x0071B970

    int m_reticuleObjectID; // +0x2C
    int m_lockState; // +0x30
    float m_fPivotX; // +0x34
    int m_unused38; // +0x38
    float m_fPivotY; // +0x3C
    HUD::HomingReticulePosition m_position; // +0x40
};
}
