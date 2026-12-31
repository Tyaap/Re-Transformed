#pragma once
#include "TabletObject.h"
#include "GenHashTable_TextHashes.h"

namespace HUD
{
class HUDObject_TabletWeaponForward : public HUD::TabletObject
{
public:
	virtual unsigned int GetTexture() { return DESC_Bubble_Red; } // 0x00721980

	HUDObject_TabletWeaponForward(unsigned int index);  // 0x007218E0
};
}
