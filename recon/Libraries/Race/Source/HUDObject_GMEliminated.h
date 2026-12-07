#pragma once
#include "CSizedStringGen.h"
#include "HUDObject.h"

namespace HUD {
class HUDObject_GMEliminated : public HUD::HUDObject
{
public:
    virtual ~HUDObject_GMEliminated(); // 0x00716770
    virtual void Reset() override; // 0x00716670
    virtual void Update(float) override; // 0x007168C0
    virtual void StartTransition(unsigned int) {} // 0x0068CB30

    HUDObject_GMEliminated(unsigned int);  // 0x00716690
    void SetText(unsigned int);  // 0x00716830

    CSizedStringGen m_text; // +0x2C
};
}
