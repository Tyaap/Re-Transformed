#pragma once
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "GenericWeaponEffect.h"
#include "Libraries/Navigation/Game/Source/NavObjectInfo.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/RacingGame/WeaponSinMovement.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "WeaponTargetAquisition.h"
#include "Libraries/Race/Source/WeaponObjectCollision.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "Libraries/Race/Source/WeaponSetup_Rocket.h"
#include "Libraries/Race/Source/WeaponEffect_Flippy.h"
#include "eDriveMode.h"
#include "Libraries/Race/Source/RacingGame/WeaponSurfaceTypes.h"
#include "AudioNodesType.h"
#include "Libraries/Race/Source/kWeaponAudioEvent.h"
#include "WeaponHitLevel.h"
#include "Libraries/Race/Source/status_type.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "FixedPoolObjectBase.h"  // hand-written template base
#include "Libraries/Race/Source/RacingGame/uAnimFlags.h"
#include "Libraries/Race/Source/WeaponFxDefinitionType.h"

class GameEffectAnimation;
class Racer;
class SeAudio_Wwise_ParamControl_InstanceNode;
class SlBody;
class TriggerPhantomInstanceNode;
class WeaponLaunchProperties;
class WeaponObject_1stPlaceAttack;
class WeaponObject_Blast;
class WeaponObject_Boost;
class WeaponObject_Explosion;
class WeaponObject_MachineGun;
class WeaponObject_Mine;
class WeaponObject_RCHomingMissile;
class WeaponObject_Rocket;
class WeaponObject_Shield;
class WeaponObject_UFO;
namespace Siff { namespace NavData { class NavRacingLine; }}
namespace SlSimdMath { class SlSimdFloat; }
namespace SlSimdMath { class SlVector4; }

class WeaponObject : public FixedPoolObjectBase<WeaponObject >
{
public:
    virtual void OnCreate(); // 0x006C3FA0
    virtual void OnDestroy(unsigned int); // 0x006C7590
    virtual ~WeaponObject(); // 0x006C7800

    SePtr<SeNodeBase > GetSceneNode(int index) const;  // 0x007F8640

    unsigned int GetMaxWeaponObjectSize();  // 0x006C2220
    void PlaySound(int, AudioNodesType, unsigned int, unsigned int);  // 0x006C22D0
    int ExtendTime(unsigned int);  // 0x006C23E0
    int HasCollidedWithRacerBefore(Racer*);  // 0x006C2440
    void RegisterCollidedRacer(Racer*);  // 0x006C2480
    void OnWorldUpdate(float);  // 0x006C24E0
    void Destroy(unsigned int);  // 0x006C2520 [scored]
    void Detonate(Racer*);  // 0x006C26A0 [callers2]
    void CheckCollision(unsigned int, const SlSimdMath::SlVector4&, const SlSimdMath::SlMatrix4*);  // 0x006C2730 [callgraph2]
    static void CreateScaleModel(SlSimdMath::SlMatrix4*, const SlSimdMath::SlSimdFloat&, const SlSimdMath::SlSimdFloat&, const SlSimdMath::SlSimdFloat&);  // 0x006C28F0
    static int IsTypeRocket(int);  // 0x006C2A40
    static int IsTypeMine(int);  // 0x006C2A80
    static int IsTypeNonHomingRocket(int);  // 0x006C2AB0
    static int IsTypeBlast(int);  // 0x006C2AE0
    int GetSurfacePointInfo(const SlSimdMath::SlVector4&, NavRacingLineLocation**);  // 0x006C2B20
    static int GetWeaponEffectHash(::status_type);  // 0x006C2B60 [const]
    static ::WeaponEffect_Base * GetWeaponEffectPtr(Racer*, ::status_type);  // 0x006C2C30 [callgraph3]
    int CheckRacingLineChange(Siff::NavData::NavRacingLine*, unsigned int);  // 0x006C2C60
    static void GetWeaponHitResult(WeaponType, WeaponHitLevel, Racer*, SlowdownSeverity&, unsigned int&);  // 0x006C2C90
    int IsFiringBackwards() const;  // 0x006C2D20
    int AllowCollisionWithSurface();  // 0x006C2D40
    int AllowLockOn(Racer*);  // 0x006C2E20
    const WeaponObjectSetup* GetWeaponObjectSetup() const;  // 0x006C2E60
    WeaponFx::FxDefinitionType GetFxDefinitionType() const;  // 0x006C2FB0
    void SetKill(unsigned int);  // 0x006C3010
    int GetIsInBlockingDistance() const;  // 0x006C3020
    // the model scale, in line (no symbol on PC or Wii U; name guessed)
    float GetModelScale() const { return m_modelScale; }
    void RemoveFromWorld();  // 0x006C31C0 [log-string]
    int IsPlayerCentric();  // 0x006C3240
    void AddEffects_WeaponCancelledOut();  // 0x006C32E0 [scored]
    void RessolveCollisionWithWeapon(WeaponObjectCollision*);  // 0x006C33A0 [scored]
    int AllowCollisionWithRacer(Racer*);  // 0x006C35F0
    void CancelOutWith(WeaponObject*);  // 0x006C3650
    void UpdateWeaponBlocking();  // 0x006C36C0
    void Explode(Racer*);  // 0x006C3770
    int GetSurfacePoint(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&);  // 0x006C3A20
    void PickRandomSafeRacingLineForDriveMode(::eDriveMode, unsigned int);  // 0x006C3AF0
    void InitRacingLine(Racer*);  // 0x006C3C40 [callgraph2]
    void ChangeNetRacingLine(unsigned int);  // 0x006C3CB0 [file-fp]
    void HandleCollisionWithTriggerPhantom(TriggerPhantomInstanceNode*);  // 0x006C3D00
    void HandleCollisionWithSurface(const SlCollisionPoint&, const SlCollisionObject&);  // 0x006C3D50
    static void ApplyFullWeaponEffect(Racer*, ::status_type, SlowdownSeverity, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, unsigned int, Racer*);  // 0x006C3EA0 [callgraph2]
    void ApplyWeaponEffect(Racer*, ::status_type, WeaponHitLevel, ::uAnimFlags::sStatusEffects, float);  // 0x006C4170 [callgraph3]
    static void ApplyFullWeaponEffect(Racer*, ::status_type, SlowdownSeverity);  // 0x006C4270
    WeaponObject();  // 0x006C43C0 [callers2]
    void AddToWorld();  // 0x006C4700 [log-string]
    void SetUpAudioInstance(const SlSimdMath::SlVector4&);  // 0x006C4890
    void AddEffects(WeaponLaunchProperties*, const SlSimdMath::SlVector4&);  // 0x006C48F0
    void OnCollisionNetMessage(Racer*);  // 0x006C4B50
    void SetModelTransform();  // 0x006C54D0 [scored]
    int SetupWeaponObject(WeaponType);  // 0x006C5F20
    void CreateModelInstance(int);  // 0x006C6470
    void RessolveCollision(const SlBody*);  // 0x006C6780 [callers2]
    void Update(float);  // 0x006C6890 [scored]
    void Init(WeaponLaunchProperties*);  // 0x006C6B20 [callgraph2]
    void RessolveCollisionForObject(const SlCollisionPoint*, const SlCollisionObject*);  // 0x006C71D0
    void DestroyWeaponObject(WeaponType);  // 0x006C7400
    // ~WeaponObject();  // 0x006C7690
    void SetModelMatrix(const SlSimdMath::SlMatrix4&);  // 0x007381F0
    int CanBeCancelled() const;  // 0x007BD640
    // GetSceneNode(int) const;  // 0x007F8640

    SlSimdMath::SlVector4 m_position; // +0x10
    SlSimdMath::SlVector4 m_vector20; // +0x20
    float m_age; // +0x30
    float m_age0; // +0x34
    WeaponSurfaceTypes m_surfaceType; // +0x38
    WeaponType m_type; // +0x3C
    Racer * m_pOwnerRacer; // +0x40
    Racer * m_pLastOwner; // +0x44
    float m_scale; // +0x48
    float m_lifetime; // +0x4C
    float m_hitRadius; // +0x50
    float m_armDelay; // +0x54
    float m_dropBack; // +0x58
    unsigned int m_launcherSlot; // +0x5C
    int m_scoreBlock; // +0x60
    unsigned int m_defaultAsForwardStick; // +0x64
    ::eDriveMode m_driveMode; // +0x68
    unsigned int m_ownerIsAI; // +0x6C
    float m_armTime; // +0x70
    float m_modelScale; // +0x74
    SlSimdMath::SlMatrix4 m_model; // +0x80
    float m_unknownC0; // +0xC0
    float m_unknownC4; // +0xC4
    unsigned int m_unknownC8; // +0xC8 (WeaponSetup_Mine::m_unknown44, copied with mov)
    unsigned int m_launchDeflector; // +0xCC
    SlBody * m_pPhysicsBody; // +0xD0
    NavRacingLineTracker m_tracker; // +0xE0
    Siff::NavData::NavRacingLine * m_pNetRacingLine; // +0x2B0
    Racer * m_pHitRacers[10]; // +0x2B4
    Racer * m_pTarget; // +0x2DC
    int m_numHitRacers; // +0x2E0
    int m_numHits; // +0x2E4
    SePtr<SeNodeBase > m_sceneNodes[3]; // +0x2E8
    GameEffectAnimation * m_pAnimation; // +0x300
    SlCollisionRay m_ray; // +0x310
    SeAudio_Wwise_ParamControl_InstanceNode * m_pAudio; // +0x560
    float m_audioRange; // +0x564
    int m_unknown568; // +0x568
    int m_quietDestroy; // +0x56C
    int m_blocked; // +0x570
    int m_launchedHolding; // +0x574
    int m_holdingDrift; // +0x578
    WeaponObject_Blast * m_pBlast; // +0x57C
    WeaponObject_Mine * m_pMine; // +0x580
    WeaponObject_Rocket * m_pRocket; // +0x584
    WeaponObject_Boost * m_pBoost; // +0x588
    WeaponObject_MachineGun * m_pMachineGun; // +0x58C
    WeaponObject_1stPlaceAttack * m_pFirstPlace; // +0x590
    WeaponObject_RCHomingMissile * m_pRCVehicle; // +0x594
    WeaponObject_UFO * m_pUFO; // +0x598
    WeaponObject_Shield * m_pShield; // +0x59C
    WeaponObject_Mine * m_pMine1A; // +0x5A0
    WeaponObject_Explosion * m_pExplosion; // +0x5A4
    WeaponObject_Mine * m_pMine27; // +0x5A8
    WeaponTargetAquisition m_targetting; // +0x5B0
    WeaponObjectCollision m_collision; // +0x670
    SlSimdMath::SlVector4 m_direction; // +0x800
    Weapons::SinMovementController m_sinMovement; // +0x810
    Racer * m_pLastDeflector; // +0x850
    GenericWeaponEffect m_effect; // +0x854
    int m_extra0; // +0x9E8
    int m_launchGroup; // +0x9EC
    void * m_pLaunchBlock; // +0x9F0
};
