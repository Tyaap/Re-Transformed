#pragma once
#include "TabletObject.h"
#include "GenHashTable_TextHashes.h"

namespace HUD
{
class HUDObject_TabletWeaponBack : public HUD::TabletObject
{
public:
	virtual unsigned int GetTexture() { return DESC_Bubble_Red; } // 0x00721980

	HUDObject_TabletWeaponBack(unsigned int index);  // 0x00721930
};
}
