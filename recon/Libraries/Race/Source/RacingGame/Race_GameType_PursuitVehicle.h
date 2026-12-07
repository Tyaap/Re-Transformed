#pragma once
#include "Libraries/Race/Source/RacingGame/PursuitSetup.h"

class Race_GameTypePursuit;

class Attack_Base
{
public:
    virtual ~Attack_Base() {} // 0x008903C0
    virtual bool UpdateIdle(bool, float); // 0x008903A0
    virtual bool UpdateStart(bool, float) { return true; } // 0x008903A0
    virtual bool UpdateFire(bool, float) { return true; } // 0x008903A0
    virtual bool UpdateStop(bool, float) { return true; } // 0x008903A0

    Attack_Base() : m_clock(0.0f), m_interval(1.0f), m_wave(0), m_numWaves(4), m_row(0), m_random(0) {}

    Race_GameTypePursuit * m_pMode; // +0x4
    PursuitAttackDef * m_pDef; // +0x8
    float m_clock; // +0xC
    float m_interval; // +0x10
    float m_lead; // +0x14
    unsigned int m_wave; // +0x18
    unsigned int m_numWaves; // +0x1C
    unsigned int m_row; // +0x20
    int m_random; // +0x24
    signed char m_lanes[4]; // +0x28
    char m_unknown2C[0x4]; // up to the class size 0x30
};

class Attack_Barrier : public Attack_Base
{
public:
    virtual bool UpdateFire(bool, float) override; // 0x00891150
};

class Attack_Impulse : public Attack_Base
{
public:
    virtual bool UpdateFire(bool, float) override; // 0x008927E0
};

class Attack_Mine : public Attack_Base
{
public:
    virtual bool UpdateStart(bool, float) override; // 0x00891130
    virtual bool UpdateFire(bool, float) override; // 0x00892690
};

#include "SlCore/Common/SlColourf.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeTrackBase.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/RacingGame/eDriveMode.h"

class PursuitCamera;
class PursuitWeaponUI;
class SeAudio_Wwise_Event_InstanceNode;
class SlBody;
class ZoneInfo;
namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
// Guessed: the names (behaviour). The attack cycle of the pursuit vehicle in m_exposedOn (names kept from the old file-local consts).
enum PursuitAttackPhase
{
    PursuitAttackPhase_None = 0,
    PursuitAttackPhase_Waiting = 1,
    PursuitAttackPhase_Starting = 2,
    PursuitAttackPhase_Firing = 3,
    PursuitAttackPhase_Stopping = 4,
};

class PursuitVehicle : public NavRacingLineTracker
{
public:
    // Guessed: the names. m_deathState: alive, dying (KillTank; the death timer runs), exploded (UpdateDeadTank).
    enum
    {
        kDeath_Alive = 0,
        kDeath_Dying = 1,
        kDeath_Exploded = 2
    };

    // Guessed: the names (the old file-local consts). The cannons, in m_weaponState.
    enum
    {
        kWeaponState_Ready = 0,
        kWeaponState_Switching = 1,
        kWeaponState_Empty = 2,
        kWeaponState_Reloading = 3
    };

    void SelectWeapon(unsigned int weapon);  // 0x00890880 (Ghidra did not make it a function)
    static float maxAcceleration;  // 0x00B896F4
    void CalcBadnikColour(SlColourfRGBA & colour);
    void GetBadNikCamera();  // 0x00890400 [fp-callees]
    bool GetTrackBeyondVehicle(float, NavRacingLineLocation&, SlSimdMath::SlVector4&);  // 0x00890750
    void ResetAmmo();  // 0x008907D0
    void ReloadWeapon();  // 0x00890810
    void FirePressed(unsigned int);  // 0x00890900
    void SetUI(PursuitWeaponUI*);  // 0x008909D0 [callgraph2]
    void ResetRoundInfo(unsigned int);  // 0x008909F0 [file-fp]
    void KillTank();  // 0x00890AF0
    unsigned int CalcBadnikHealthLevel();  // 0x00890B80
    float ApplyAcceleration(float, float, float);  // 0x00890C30
    float GetZoneSpeed(float, ZoneInfo*, float);  // 0x00890CF0
    float GetPursuitSpeed(float);  // 0x00890E90
    SlSimdMath::SlVector4 GetPursuitVelocity(float);  // 0x00890EF0
    void StartRace();  // 0x00891060
    void SetRoundFormation(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, unsigned int, float);  // 0x00891070
    Attack_Base * ConstructAttack(unsigned int, unsigned int);  // 0x008910D0
    void UpdateDeadTank(float);  // 0x00891210
    void HitByWeapon(unsigned int);  // 0x00891300
    void PickRandomSafeRacingLineForDriveMode(::eDriveMode);  // 0x008913B0
    void SetPhysicsOrientation(SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&);  // 0x008914A0
    void SetObjectFromPhysics();  // 0x00891530
    Attack_Base * GetNextAttack();  // 0x00891700
    bool ShowAngry(float);  // 0x008917F0
    void UpdateAttackTimer(float);  // 0x008918A0 [callers2]
    void Init(Race_GameTypePursuit*);  // 0x00891C80 [file-fp]
    void Reset();  // 0x00891CD0 [fp-callees]
    void UpdateBadNik(float);  // 0x00891ED0 [callers2]
    bool CreatePhysicsBody();  // 0x00892140
    void SetPhysicsVel(SlSimdMath::SlVector4&);  // 0x008923D0
    PursuitVehicle();  // 0x00892960 [vtable-ref]
    ~PursuitVehicle();  // 0x00892AA0
    void UpdateTurret(float);  // 0x00892BD0
    void UpdateAttackColour(float);  // 0x00893180
    void UpdateSound();  // 0x00893530
    void Update(float);  // 0x00893640 [callers2]
    bool SetStartPos();  // 0x008937D0

    SlSimdMath::SlVector4 m_position; // +0x1D0
    SlSimdMath::SlVector4 m_velocity; // +0x1E0
    float m_unknown1F0; // +0x1F0
    float m_speed; // +0x1F4
    char m_unknown1F8[0x4];
    float m_unknown1FC; // +0x1FC
    float m_unknown200; // +0x200
    unsigned int m_damage; // +0x204
    float m_hitFlashTime; // +0x208
    float m_hitShake; // +0x20C
    float m_hitSkillModifier; // +0x210
    float m_hitSkillTime; // +0x214
    float m_fade; // +0x218
    SlBody * m_pPhantom; // +0x21C
    char m_unknown220[0x4];
    unsigned int m_round; // +0x224
    float m_speedA; // +0x228
    float m_speedB; // +0x22C
    char m_unknown230[0x4];
    unsigned int m_health; // +0x234
    int m_maxHealth; // +0x238  Guessed: the name.
    unsigned int m_numLevels; // +0x23C
    unsigned int m_level; // +0x240
    unsigned int m_cyclePos; // +0x244
    unsigned int m_damagePerHit; // +0x248
    unsigned int m_damagePerHitExposed; // +0x24C
    int m_exposed; // +0x250
    float m_exposedTime; // +0x254
    int m_shielded; // +0x258
    float m_shieldTime; // +0x25C
    int m_deathState; // +0x260
    float m_deathTime; // +0x264
    PursuitRoundInfo m_rounds[3]; // +0x268
    PursuitAttackDef m_attackDefs[10][4]; // +0x2BC
    PursuitAttackCycle m_cycles[8][32]; // +0xCBC
    unsigned int m_cycleCounts[8]; // +0x1CBC
    PursuitAttackPhase m_exposedOn; // +0x1CDC
    float m_exposedTimeRound; // +0x1CE0
    char m_unknown1CE4[0x4];
    int m_exposedClear; // +0x1CE8
    Attack_Mine m_mineAttack; // +0x1CEC
    Attack_Barrier m_barrierAttack; // +0x1D1C
    Attack_Impulse m_impulseAttack; // +0x1D4C
    Attack_Base * m_pCurrentAttack; // +0x1D7C
    GameTypeRace_Trigger m_trigger; // +0x1D80
    char m_unknown22E0[0x30];
    Race_GameTypePursuit * m_pMode; // +0x2310
    int m_unknown2314; // +0x2314
    int m_unknown2318; // +0x2318
    unsigned int m_flags; // +0x231C
    int m_unknown2320; // +0x2320
    float m_skill; // +0x2324
    float m_yaw; // +0x2328
    float m_hitScrubSpeedTime; // +0x232C
    char m_unknown2330[0x4];
    float m_hitScrubSpeedVal; // +0x2334
    int m_starting; // +0x2338
    char m_unknown233C[0xC];
    int m_unknown2348; // +0x2348
    int m_dRCMode; // +0x234C
    PursuitCamera * m_pCamera; // +0x2350
    SePtr<SeInstanceTransformNode > m_ownedNode; // +0x2354
    int m_cannonRequests[4]; // +0x235C
    float m_cannonCooldowns[4]; // +0x236C
    unsigned int m_currentWeapon; // +0x237C
    char m_unknown2380[0x8];
    unsigned int m_ammo[3]; // +0x2388
    unsigned int m_currentAmmo; // +0x2394
    float m_reloadClock; // +0x2398
    float m_weaponTimer; // +0x239C
    PursuitWeaponUI * m_pUI; // +0x23A0
    SePtr<SeAudio_Wwise_Event_InstanceNode > m_sound; // +0x23A4
    int m_weaponState; // +0x23AC
};
