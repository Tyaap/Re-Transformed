#pragma once
#include "WeaponSetup_UFO.h"
#include "Libraries/Race/Source/RacingGame/WeaponAnim_UFO.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "WeaponSetup_UFOSurface.h"
#include "Libraries/Race/Source/RacingGame/WeaponSurfaceTypes.h"

class GameEffectAnimation;
class Racer;
class WeaponLaunchProperties;
class WeaponObject;
namespace SlSimdMath { class SlVector4; }

// Guessed: the names (behaviour). The UFO weapon in m_state (names kept from the old file-local consts).
enum UFOState
{
    UFOState_GoToEntrance = 0,
    UFOState_Triggered = 1,
    UFOState_Leaving = 2,
};

class WeaponObject_UFO
{
public:
    static WeaponSetup_UFO m_Setup[2];  // 0x00C4CEB8
    void PlayUfoBeamOff();  // forwards to m_anim (inlined on the PC)
    void AddEffects();  // 0x0075B850 (folded empty body; called by WeaponObject::AddEffects)
    void PlayUfoBeamOff(GameEffectAnimation *);  // a member: the original pops its argument (ret 4)
    void UpdateTargeting(float);  // 0x007E9B00
    void PackUpAndLeave();  // 0x007E9B50
    WeaponSetup_UFOSurface * GetSurfaceSetup();  // 0x007E9BD0
    void SetWeaponObject(WeaponObject*);  // 0x007E9C10
    void PlayUfoBeamOn();  // 0x007E9C30 [file-fp]
    void Destroy();  // 0x007E9C80
    void AddUniqueVictim(Racer*);  // 0x007E9CC0
    void Reset();  // 0x007E9D00
    void InitAlternate();  // 0x007E9DC0
    void InitialiseTargetting(Racer*);  // 0x007E9E10 [file-fp]
    void InitCollision();  // 0x007E9EC0
    void InitMovement();  // 0x007E9F40
    void InitUFOObject();  // 0x007E9FE0 [file-fp]
    int AllowLockOn(Racer*);  // 0x007EA050
    void UpdateState_GoToEntrance(float);  // 0x007EA0A0
    void ResetForNewTarget();  // 0x007EA200
    void UpdateMovement(float);  // 0x007EA260
    void UpdateNavTracker();  // 0x007EA320
    void UpdateAnimation(float);  // 0x007EA3C0
    int CollideWithRacer(Racer*);  // 0x007EA410
    void Init_UFO(WeaponLaunchProperties*, unsigned int);  // 0x007EA540 [callers2]
    void MoveOrLeave();  // 0x007EA680
    void UpdateState_TriggerBeam(float);  // 0x007EA6C0 [fp-callees]
    WeaponObject_UFO();  // 0x007EA7D0
    void Update(float);  // 0x007EA840

    WeaponObject * m_pWeapon; // +0x0
    Racer * m_pVictim; // +0x4
    Racer * m_victims[10]; // +0x8
    unsigned int m_numVictims; // +0x30
    WeaponAnim_UFO m_anim; // +0x40
    UFOState m_state; // +0x220
    WeaponSurfaceTypes m_surface; // +0x224
    SlSimdMath::SlVector4 m_axis; // +0x230
    NavRacingLineLocation m_location; // +0x240
    float m_scaleA; // +0x290
    float m_scaleB; // +0x294
    float m_hoverHeight; // +0x298
    float m_effectTime; // +0x29C
    SlSimdMath::SlMatrix4 m_effectMatrix; // +0x2A0
    float m_beamDelay; // +0x2E0
    float m_beamTime; // +0x2E4
    int m_setupIndex; // +0x2E8
    float m_beamLife; // +0x2EC
    int m_beamPlaying; // +0x2F0
};
