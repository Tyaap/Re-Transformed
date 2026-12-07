#pragma once
#include "HUDObject.h"
#include "Libraries/Race/Source/HUDObjectID.h"

namespace HUD {
class HUDObject_PowerUp : public HUD::HUDObject
{
public:
    virtual void Reset() override; // 0x00720850
    virtual void Update(float) override; // 0x007203E0
    virtual void Hide(unsigned int) override; // 0x0071FE00
    virtual void Show(unsigned int) override; // 0x007209E0

    HUDObject_PowerUp(unsigned int);  // 0x0071FC30 [vtable-ref]
    void ShowPowerUP(unsigned int);  // 0x0071FC90
    bool ChangeWeaponTexture(HUD::ObjectID, unsigned int);  // 0x0071FE70 [const]
    void ChangeMultTexture(HUD::ObjectID, unsigned int);  // 0x007200F0 [scored]
    void OverrideWeapon(unsigned int, unsigned int);  // 0x007201C0
    void SetPrimaryWeapon(unsigned int, unsigned int, unsigned int);  // 0x007204A0 [const]
    void SetSecondaryWeapon(unsigned int, unsigned int);  // 0x00720810 [fp-callees]

    int m_overrideShowObject; // +0x2C
    int m_overrideHideObjectA; // +0x30
    int m_overrideHideObjectB; // +0x34
    unsigned int m_unknown38; // +0x38
    unsigned int m_weapon; // +0x3C
    unsigned int m_count; // +0x40
    unsigned int m_textureWeapon; // +0x44
    unsigned int m_lastCount; // +0x48
    unsigned int m_unknown4C; // +0x4C
    int m_badgeAnimating; // +0x50
    unsigned int m_unknown54; // +0x54
    int m_weaponOverridden; // +0x58
    int m_coopInventory; // +0x5C
};
}
