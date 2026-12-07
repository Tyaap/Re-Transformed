#pragma once
#include "TabletObject.h"

namespace HUD {
class HUDObject_TabletWeaponForward : public HUD::TabletObject
{
public:
    virtual unsigned int GetTexture() { return 0x467EFED5; } // 0x00721980

    HUDObject_TabletWeaponForward(unsigned int);  // 0x007218E0
};
}
