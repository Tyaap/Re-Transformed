#pragma once
#include "HUDObject.h"

namespace HUD { class HUDObject_NavTag; }
namespace HUD { class NavTagParams; }

namespace HUD {
class HUDObject_NavTagGroup : public HUD::HUDObject
{
public:
    virtual ~HUDObject_NavTagGroup(); // 0x0071C090
    virtual void Reset() override; // 0x0071BEC0
    virtual void Update(float) override; // 0x0071BF00
    virtual void Hide(unsigned int) override; // 0x0071BF50
    virtual void Show(unsigned int) override; // 0x0071BF80
    virtual void Enable() override; // 0x0071BFB0
    virtual void Disable() override; // 0x0071BFE0

    HUDObject_NavTagGroup(unsigned int);  // 0x0071BC50
    void SetParams(const HUD::NavTagParams*, unsigned int) const;  // 0x0071C020

    HUD::HUDObject_NavTag * m_tags[4]; // +0x2C
};
}
