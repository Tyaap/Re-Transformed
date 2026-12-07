#pragma once
#include "Libraries/Race/Source/AIProfileTypes.h"
#include "Libraries/Race/Source/StateBase.h"
#include "Libraries/Race/Source/MessageReceiver.h"

class Inventory;
class Message;
class Racer;

// base MessageReceiver at +0x10
class WeaponBehaviourBase : public StateBase, public MessageReceiver
{
public:
    // Guessed: the names (the old file-local consts). The aim of a behaviour, in m_aimState (WeaponBehaviourBlast has its own).
    enum
    {
        kAim_None = 0,
        kAim_Tracking = 2,
        kAim_FollowBehind = 3,
        kAim_DropNow = 4,
        kAim_Fire = 5
    };
    // Guessed: the names (the old file-local consts). Whether the weapon goes off, in m_fired (not decided yet, no, yes).
    enum
    {
        kFire_Undecided = 0,
        kFire_No = 1,
        kFire_Yes = 2
    };

    virtual ~WeaponBehaviourBase(); // 0x00704E60
    virtual void OnEnter() override; // 0x0081A210
    virtual void OnUpdate() override; // 0x00819DB0
    virtual void OnReset(); // 0x0081A170
    virtual void UseWeapon(unsigned int, unsigned int, unsigned int); // 0x0081A4E0

    virtual void OnMsg(Message *message) override;

    WeaponBehaviourBase();  // 0x00819D30
    int IsUnderCancellableAttack();  // 0x00819E00
    void UpdateIgnoredRacers(int);  // 0x00819E90
    int GetNumRacersNearMe(float, float);  // 0x00819F90 [scored]
    int GetNumRacersNearMeTrackSpace(float, float);  // 0x0081A0C0 [scored]
    int ForceFireWeapon();  // 0x0081A270 [callgraph2]
    int ConfirmFire();  // 0x0081A2A0
    int CheckAngleToTarget(float, Racer*);  // 0x0081A2C0 [scored]
    void CanFireWeapon(float);  // 0x0081A760
    Racer * GetBestTarget(ProjectileAimingSetup*, ProjectileAimingSetup*, float&, unsigned int&, unsigned int);  // 0x0081A800 [scored]

    float m_heldTime; // +0x24
    float m_fireDelay; // +0x28
    float m_maxHoldTime; // +0x2C
    unsigned int m_unknown30; // +0x30
    unsigned int m_unknown34; // +0x34
    unsigned int m_unknown38; // +0x38
    Racer * m_pRacer; // +0x3C
    Inventory * m_pInventory; // +0x40
    AIProfile_Weapons * m_pSetup; // +0x44
    int m_slot; // +0x48
    Racer * m_pTarget; // +0x4C
    unsigned int m_aimState; // +0x50
    float m_aimTimer; // +0x54
    int m_followUp; // +0x58
    unsigned int m_fired; // +0x5C
    float m_aimOffset; // +0x60
    unsigned int m_aimStraight; // +0x64
    int m_slotSpent; // +0x68
    unsigned int m_launchSetting; // +0x6C
};

class WeaponBehaviourAllStar : public WeaponBehaviourBase
{
public:
    virtual void OnUpdate() override; // 0x0081A1B0

    WeaponBehaviourAllStar() {}  // 0x00704320
};

class WeaponBehaviourBees : public WeaponBehaviourBase
{
public:
    virtual void OnUpdate() override; // 0x0081C2E0
    virtual void OnReset() override; // 0x0081C230

    WeaponBehaviourBees() {}  // 0x00704420
};

class WeaponObject;

class WeaponBehaviourBlast : public WeaponBehaviourBase
{
public:
    // Guessed: the names (the old file-local consts). The step of the blast, in m_aimState.
    enum
    {
        kBlast_Launch = 1,
        kBlast_Fuse = 2
    };

    virtual void OnUpdate() override; // 0x0081C4D0
    virtual void OnReset() override; // 0x0081C410

    WeaponBehaviourBlast() {}  // 0x007043E0

    WeaponObject * m_pActiveBlast; // +0x70
};

class WeaponBehaviourBoost : public WeaponBehaviourBase
{
public:
    virtual void OnUpdate() override; // 0x0081B8C0
    virtual void OnReset() override; // 0x0081B810

    WeaponBehaviourBoost() {}  // 0x007043A0
};

class WeaponBehaviourFirework : public WeaponBehaviourBase
{
public:
    virtual void OnUpdate() override; // 0x0081C840
    virtual void OnReset() override; // 0x0081C790

    WeaponBehaviourFirework() {}  // 0x00704440
};

class WeaponBehaviourFlippyMissile : public WeaponBehaviourBase
{
public:
    virtual void OnUpdate() override; // 0x0081BCA0
    virtual void OnReset() override; // 0x0081BBF0

    WeaponBehaviourFlippyMissile() {}  // 0x00704400
};

class WeaponBehaviourHomingRocket : public WeaponBehaviourBase
{
public:
    virtual void OnUpdate() override; // 0x0081AEA0
    virtual void OnReset() override; // 0x0081ADF0

    WeaponBehaviourHomingRocket() {}  // 0x00704340
};

class WeaponBehaviourMine : public WeaponBehaviourBase
{
public:
    virtual void OnMsg(Message*) override; // 0x0081B1C0
    virtual void OnUpdate() override; // 0x0081B260
    virtual void OnReset() override; // 0x0081B110

    WeaponBehaviourMine() {}  // 0x00704380
};

class WeaponBehaviourNonHomingRocket : public WeaponBehaviourBase
{
public:
    virtual void OnUpdate() override; // 0x0081B580
    virtual void OnReset() override; // 0x0081B4D0

    WeaponBehaviourNonHomingRocket() {}  // 0x00704300
};

class WeaponBehaviourShield : public WeaponBehaviourBase
{
public:
    virtual void OnUpdate() override; // 0x0081BA50
    virtual void OnReset() override; // 0x0081B9A0

    WeaponBehaviourShield() {}  // 0x00704360
};

class WeaponBehaviourUFO : public WeaponBehaviourBase
{
public:
    virtual void OnUpdate() override; // 0x0081BFC0
    virtual void OnReset() override; // 0x0081BF10

    WeaponBehaviourUFO() {}  // 0x007043C0
};
