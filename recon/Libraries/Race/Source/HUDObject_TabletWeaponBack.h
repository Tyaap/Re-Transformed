#pragma once
#include "TabletObject.h"

namespace HUD {
class HUDObject_TabletWeaponBack : public HUD::TabletObject
{
public:
    virtual unsigned int GetTexture() { return 0x467EFED5; } // 0x00721980

    HUDObject_TabletWeaponBack(unsigned int);  // 0x00721930
};
}
