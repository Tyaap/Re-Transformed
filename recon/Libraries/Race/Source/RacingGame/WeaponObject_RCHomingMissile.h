#pragma once
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Race/Source/RCHomingVehicleSetup.h"
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "WeaponHomingChaseMode.h"
#include "Libraries/Race/Source/GameEffectAnimation.h"
#include "eDriveMode.h"
#include "RCHomingVarients.h"
#include "WeaponSurfaceTypes.h"

class GameEffectParticleSystem;
class Racer;
class SeInstanceNodeVapourTrail;
class SeInstanceTransformNode;
class SeNodeBase;
class SlCollisionObject;
class SlCollisionPoint;
class TriggerPhantomCollisionListener;
class WeaponLaunchProperties;
class WeaponObject;
class WeaponSetup_RCHomingMissile;
namespace SlSimdMath { class SlSimdFloat; }
namespace SlSimdMath { class SlVector4; }

// Guessed: the names (behaviour). How the missile moves, in m_movementType (names kept from the old file-local consts); no code stores or tests 0 to 2.
enum RCHomingMissileMovement
{
    RCHomingMissileMovement_Free = 3,
    RCHomingMissileMovement_Catch = 4,
    RCHomingMissileMovement_Chase = 5,
};

class WeaponObject_RCHomingMissile
{
public:
    void TurnToTarget_Rear(float, RCHomingVehicleSetup &);
    const RCHomingVehicleSetup *GetVehicleSetupPtr();
    void UpdateTargets(float dt);  // no PC copy
    void UpdateSurfaceOrientation();  // no PC copy
    void StartBoostParticle();  // no PC copy
    void UpdateParticles();  // no PC copy
    void UpdatePosition();  // no PC copy
    void UpdateCollision();  // no PC copy
    void InitialiseNavTracker();  // no PC copy
    void SetupSurfaceVehicle();  // no PC copy
    void SetupVapourTrail(SeInstanceTransformNode*, const char*, const char*, SePtr<SeInstanceNodeVapourTrail>&);
    int HitGround(SlSimdMath::SlVector4 &, SlSimdMath::SlMatrix4 &);
    int HitWater(SlSimdMath::SlSimdFloat &, SlSimdMath::SlMatrix4 &);
    void GetTrackUp(SlSimdMath::SlVector4* up);  // in line at the PC sites (UpdateAirOrientation 007E7520, the surface orientation)
    void ShowEntity(GameEffectAnimation* effect, unsigned int show);  // in line at the PC sites (ChangeModelForSurfaceType 007E8CD0)
    void UpdateChaseMode(float);  // 0x007E53D0 [callers2]
    float GetDistanceToTarget(Racer*);  // 0x007E5450 [file-fp]
    // HitGround(SlSimdMath::SlVector4&, SlSimdMath::SlMatrix4&);  // 0x007E54E0
    void UpdateRacingLineOffset(float);  // 0x007E5780
    bool GetTargetSplinePoint(SlSimdMath::SlVector4&);  // 0x007E5800 [scored]
    int GetTargetPointInZDirection(SlSimdMath::SlVector4&);  // 0x007E58A0
    void UpdateMatchSpeed();  // 0x007E58E0
    void Detonate_RCHomingMissile(Racer*);  // 0x007E5970 [scored]
    void SetWeaponObject(WeaponObject*);  // 0x007E59B0
    int AllowCollisionWithSurface();  // 0x007E59C0
    int AllowLockOn(Racer*);  // 0x007E59E0
    int AllowCollisionWithRacer(Racer*);  // 0x007E5A30
    int IsChasing() const;  // 0x007E5A70
    static RCHomingVehicleSetup * GetVehicleSetup(RCHomingVarients, WeaponSurfaceTypes);  // 0x007E5AA0
    static int DetermineVarient(unsigned int);  // 0x007E5AD0
    int CheckHitVehicle(Racer*);  // 0x007E5AF0
    float CalcDistanceToTarget(Racer*);  // 0x007E5C10
    static WeaponSetup_RCHomingMissile* GetDefaultSetup();  // 0x007E5C80
    void InitialiseMovementVariables(Racer*);  // 0x007E5C90
    void InitialiseWeaponObject();  // 0x007E5E20
    void InitialiseTargetting(WeaponLaunchProperties*);  // 0x007E5EA0 [callers2]
    void UpdateTravelForward(float);  // 0x007E5FC0
    void UpdateMovementType(float);  // 0x007E6030
    // HitWater(SlSimdMath::SlSimdFloat&, SlSimdMath::SlMatrix4&);  // 0x007E60E0
    void UpdateNavTracker();  // 0x007E62D0 [file-fp]
    // GetVehicleSetupPtr();  // 0x007E6350
    // TurnToTarget_Rear(float, WeaponSetup_RCHomingMissile::WeaponSetup_RCVehicle&);  // 0x007E63B0
    float GetTargetPitchCos() const;  // 0x007E6420
    void UpdateSteeringRollForAir();  // 0x007E64F0
    void UpdateSteeringRollForWater(float);  // 0x007E6660
    float GetTargetYawCos() const;  // 0x007E68A0
    void UpdateVelocity(float);  // 0x007E6970 [scored]
    void HandleTrackWallCollision(const SlCollisionPoint&, const SlCollisionObject&);  // 0x007E6B80
    void ProcessTransform(TriggerPhantomCollisionListener*);  // 0x007E6E80
    void OnRacerEvade(Racer*, unsigned int, unsigned int);  // 0x007E6F90 [fp-callees]
    void UpdateRacerAvoid(float);  // 0x007E7080 [file-fp]
    void Reset();  // 0x007E72C0
    void UpdateAirOrientation();  // 0x007E7520
    void UpdateLandWaterOrientation();  // 0x007E7780
    void UpdateSteering_Rear();  // 0x007E7A30 [file-fp]
    void UpdateSteering_Forward();  // 0x007E7AF0 [file-fp]
    void UpdateSteeringPitch();  // 0x007E7C00
    void UpdateSteeringYaw(float);  // 0x007E7D90
    void Destroy();  // 0x007E7F20 [file-fp]
    void HitTriggerPhantom(TriggerPhantomCollisionListener*);  // 0x007E8000
    WeaponObject_RCHomingMissile();  // 0x007E8050
    int CreateAnimEffect(GameEffectAnimation**, unsigned int);  // 0x007E80D0 [callgraph2]
    // SetupVapourTrail(SeInstanceTransformNode*, const char*, const char*, SePtr<SeInstanceNodeVapourTrail>&);  // 0x007E81F0
    void UpdateModelTransforms();  // 0x007E8410
    void UpdateSteering(float);  // 0x007E8550
    SePtr<SeNodeBase > GetParentNode() const;  // 0x007E85E0 [file-fp]
    void InitialiseVFX(WeaponLaunchProperties*);  // 0x007E8670 [scored]
    void ChangeVFXForSurfaceType();  // 0x007E8900
    void ChangeModelForSurfaceType();  // 0x007E8CD0
    void UpdateSurfaceType(float);  // 0x007E8F90
    void InitialiseSurfaceVariables(Racer*);  // 0x007E9050
    void Update_RCHomingMissile(float);  // 0x007E90D0 [callers2]
    void Init_RCHomingMissile(WeaponLaunchProperties*);  // 0x007E9250

    WeaponObject * m_pWeaponObject; // +0x0
    SlSimdMath::SlMatrix4 m_matrix; // +0x10
    RCHomingVehicleSetup m_setup; // +0x50
    SlSimdMath::SlVector4 m_velocity; // +0x120
    float m_speed; // +0x130
    float m_pitch; // +0x134
    float m_matchSpeed; // +0x138
    SlSimdMath::SlVector4 m_targetPoint; // +0x140
    SlSimdMath::SlVector4 m_steerGoal; // +0x150
    float m_travel; // +0x160
    float m_fallSpeed; // +0x164
    float m_roll; // +0x168
    float m_surfaceTimer; // +0x16C
    int m_launchKind; // +0x170
    float m_lineOffset; // +0x174
    GameEffectAnimation * m_pEffectA; // +0x178
    GameEffectAnimation * m_pEffectC; // +0x17C
    GameEffectAnimation * m_pEffectB; // +0x180
    GameEffectParticleSystem * m_pParticlesA; // +0x184
    GameEffectParticleSystem * m_pParticlesB; // +0x188
    GameEffectParticleSystem * m_pParticlesC; // +0x18C
    GameEffectParticleSystem * m_pParticlesE; // +0x190
    GameEffectParticleSystem * m_pBoostParticles; // +0x194
    int m_boostStarted; // +0x198
    SePtr<SeInstanceNodeVapourTrail > m_trail; // +0x19C
    ::eDriveMode m_driveMode; // +0x1A4
    int m_appliedDriveMode; // +0x1A8
    NavRacingLineLocation m_location; // +0x1B0
    RCHomingMissileMovement m_movementType; // +0x200
    WeaponHomingChaseMode m_chaseMode; // +0x210
    char m_unknown350[0x4];
    float m_boostDelay; // +0x354
    SlSimdMath::SlVector4 m_launchPosition; // +0x360
    int m_avoiding; // +0x370
    int m_measuresOnTrack; // +0x374
};
