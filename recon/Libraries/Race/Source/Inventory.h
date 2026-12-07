#pragma once
#include "InventorySlot.h"
#include "inventory_context.h"
#include "ServiceBase.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"

class Message;
class Racer;

class Inventory : public ServiceBase
{
public:
    virtual ~Inventory(); // 0x006CBDC0
    virtual void OnMsg(Message*) override; // 0x006CC090
    virtual void InitialiseService(); // 0x006CBEF0
    virtual void SetServiceObject(void*); // 0x006CB810

    static InventorySlot m_sSharedSlot;

    void Reset();  // 0x006CB6C0
    void SetNumShots(int, WeaponType, int);  // 0x006CB770
    bool IsHoldingWeapon(int);  // 0x006CB7F0
    void OnTransform(::inventory_context, ::inventory_context);  // 0x006CB820
    void SetTotalSlots(::inventory_context, int);  // 0x006CB990
    void NextFilledSlot();  // 0x006CB9D0
    int GetNumUsedSlots();  // 0x006CBA20 [callgraph2]
    int GetNumShotsInSlot(int);  // 0x006CBA50
    int GetWeaponInSlot(int) const;  // 0x006CBA90 [callgraph3]
    int GetWeaponAutoStockedInSlot(int);  // 0x006CBAC0
    WeaponLauncherBase * GetCurrentWeaponLauncher();  // 0x006CBAF0 [callgraph3]
    int IsWeaponReplaceableBySuperPickup() const;  // 0x006CBB20
    Inventory();  // 0x006CBB80 [scored]
    void ExposeVariables() const;  // 0x006CBBC0
    int GetFreeSlot(unsigned int&, WeaponType);  // 0x006CBC40 [callgraph2]
    int AllowPickup();  // 0x006CBCF0
    void SendWeaponToHUD(int, int, unsigned int);  // 0x006CBD50
    bool HasEmptySlot(WeaponType);  // 0x006CBE70
    void UpdateHUD(unsigned int) const;  // 0x006CBE90 [callgraph2]
    int AddWeapon(int, unsigned int, Racer*, unsigned int, unsigned int);  // 0x006CBF10 [callgraph3]
    void SetActiveContext(::inventory_context);  // 0x006CC110
    void RemoveWeapon(int);  // 0x006CC180 [callgraph2]
    void SendToShared();  // 0x006CC240
    void GetFromShared(InventorySlot*, int);  // 0x006CC290
    void WeaponUsed(int);  // 0x006CC310
    void ClearEmptySlot();  // 0x006CC3A0
    void ShareWeapon();  // 0x006CC3D0 [scored]

    InventorySlot m_slots[4][5]; // +0x14
    int m_totalSlots[4]; // +0x154
    int m_selectedSlot[4]; // +0x164
    bool m_initialised; // +0x174
    int m_infiniteAmmo[4]; // +0x178
    unsigned char m_unknown188; // +0x188
    Racer * m_pOwner; // +0x18C
    int m_context; // +0x190
    float m_reloadTimer; // +0x194
    int m_hudEnabled; // +0x198
    int m_lastRemoved; // +0x19C
};
