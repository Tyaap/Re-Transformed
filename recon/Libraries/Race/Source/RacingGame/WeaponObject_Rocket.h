#pragma once
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "Libraries/Race/Source/WeaponAnim_1stPlaceAttack.h"
#include "WeaponAnim_Flippy.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/WeaponSetup_Rocket.h"
#include "WeaponHomingChaseMode.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "WeaponAnim_IceCannon.h"
#include "eDriveMode.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"

class NavRacingLineLocation;
class NavRacingLineTracker;
class Racer;
class SeInstanceEntityNode;
class SeInstanceNodeVapourTrail;
class TriggerPhantomCollisionListener;
class WeaponLaunchProperties;
class WeaponObject;
namespace SlSimdMath { class SlSimdFloat; }
namespace SlSimdMath { class SlVector4; }

class WeaponObject_Rocket
{
public:
    virtual ~WeaponObject_Rocket(); // 0x007E0D30
    virtual void AddEffects(SeInstanceEntityNode*, SeInstanceEntityNode*, SeInstanceEntityNode*, const WeaponLaunchProperties&); // 0x007E0FB0
    virtual void CreateEffects(const WeaponLaunchProperties&); // 0x007DBF10
    virtual void UpdateEffects(const SlSimdMath::SlMatrix4&); // 0x007DB160
    virtual void EndEffects(); // 0x007DBCF0

    int GetTargetRespotLocation(Racer*, NavRacingLineLocation&);  // 0x007DB0E0 (int: eax 1 / 0, the caller tests eax)
    void UpdateBarrelRollStatus();  // 0x007DB200 [file-fp]
    void UpdateMatchSpeed(SlSimdMath::SlSimdFloat&, float);  // 0x007DB240
    void NotifyTargetPlayer();  // 0x007DB310
    SlSimdMath::SlVector4 Distance(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, unsigned int);  // 0x007DB340
    void CheckTurnToTargetThreshold(float);  // 0x007DB390
    int GetSplineBasis(SlSimdMath::SlVector4*, SlSimdMath::SlVector4*, SlSimdMath::SlVector4*, SlSimdMath::SlVector4*);  // 0x007DB640
    void GetTargetSplineBasis(SlSimdMath::SlVector4*, SlSimdMath::SlVector4*, SlSimdMath::SlVector4*, SlSimdMath::SlVector4*);  // 0x007DB760
    void UpdateDirectionToTarget(const SlSimdMath::SlVector4&, float);  // 0x007DB870
    float GetTrackDistInMeters(NavRacingLineTracker*);  // 0x007DBA10 [scored]
    int AllowLockOn(Racer*);  // 0x007DBBA0
    int BlockedForLockOn(Racer*, unsigned int&);  // 0x007DBBD0 [file-fp]
    void SetWeaponObject(WeaponObject*);  // 0x007DBCD0 [callgraph2]
    int CanBeCancelled() const;  // 0x007DBD70
    void Detonate1stPlace();  // 0x007DBD80 [file-fp]
    void ClearNotifyTargetPlayer();  // 0x007DBE40
    void AddEffects_Rocket_Muzzle(const WeaponLaunchProperties&);  // 0x007DBE70
    float GetDistanceToTarget() const;  // 0x007DBFE0 [file-fp]
    void OnRacerEvade(Racer*, unsigned int, unsigned int);  // 0x007DC030 [scored]
    int GetDriverStatusDuration();  // 0x007DC0D0 [callgraph2]
    float GetDriverStatusAnim();  // 0x007DC0E0 [callgraph2]
    int GetIsInBlockingDistance() const;  // 0x007DC0F0
    void AddIgnoreRacer(Racer*);  // 0x007DC170
    void RemoveIgnoreRacer(Racer*);  // 0x007DC1B0
    int ShouldIgnoreRacer(Racer*);  // 0x007DC1E0
    bool GetIsRearFiring() const;  // 0x007DC210
    void InitVelocityDirection();  // 0x007DC270 [scored]
    void InitIgnoreTargets(WeaponLaunchProperties*);  // 0x007DC530 [scored]
    void RespotWeapon();  // 0x007DC5D0
    float CalculateSteeringYaw();  // 0x007DC720
    void UpdateChaseMode(float);  // 0x007DC820
    void UpdateNavTracker(float);  // 0x007DC8E0
    void GetTrackUp(SlSimdMath::SlVector4*);  // 0x007DC9E0
    int HitWater(SlSimdMath::SlSimdFloat&, SlSimdMath::SlMatrix4&);  // 0x007DCA50
    int HitGround(SlSimdMath::SlVector4&, SlSimdMath::SlMatrix4&);  // 0x007DCC50
    void MoveDirectlyToTarget(float);  // 0x007DCF40
    void MoveDirectlyToOffset(float);  // 0x007DCF80
    void UpdateChasePosition(float);  // 0x007DCFA0
    void GetNearestSplineBasis(SlSimdMath::SlVector4*, SlSimdMath::SlVector4*);  // 0x007DD260
    float CalcDistanceToTarget(Racer*);  // 0x007DD310
    void Detonate(Racer*);  // 0x007DD3D0
    void StartVapourTrails();  // 0x007DD460
    int AllowCollision(Racer*);  // 0x007DD4B0
    void ChangeLaunchGroupTargetting(Racer*, unsigned int);  // 0x007DD5D0 [fp-callees]
    void ProcessTransform(TriggerPhantomCollisionListener*);  // 0x007DD670
    bool HandleCollisionWithSurface(const SlCollisionPoint&, const SlCollisionObject&);  // 0x007DD780
    void Init_Rocket(WeaponLaunchProperties*, SlSimdMath::SlVector4*);  // 0x007DD7B0 [callgraph2]
    void UpdateRespot(float);  // 0x007DE180
    void MoveAboveGround(float);  // 0x007DE320
    void UpdateSteeringYaw(float);  // 0x007DE5E0
    Racer * GetHomingTargetCar();  // 0x007DE6F0 [file-fp]
    void Destroy();  // 0x007DE840 [callgraph2]
    void UpdateTransform();  // 0x007DE950
    void OnChangeTarget(Racer*);  // 0x007DEC90
    void HitTriggerPhantom(TriggerPhantomCollisionListener*);  // 0x007DECE0
    // ~WeaponObject_Rocket();  // 0x007DED30
    void UpdateCollision(float);  // 0x007DEDC0 [scored]
    void UpdateTargets();  // 0x007DF0E0 [callers2]
    void ApplyAcceleration(float);  // 0x007DF2A0
    void ApplyDirectionChanges(float);  // 0x007DFE60
    void SetupVapourTrail(SeInstanceEntityNode*, const char*, const char*, SePtr<SeInstanceNodeVapourTrail >&, int);  // 0x007E03F0
    void CreateVapourTrails(SeInstanceEntityNode*, SeInstanceEntityNode*, SeInstanceEntityNode*, WeaponType);  // 0x007E05D0
    WeaponObject_Rocket();  // 0x007E0660
    void Update(float);  // 0x007E0DF0 [file-fp]

    SlSimdMath::SlVector4 m_direction; // +0x10
    SlSimdMath::SlVector4 m_up; // +0x20
    SlSimdMath::SlVector4 m_crossSection; // +0x30
    SlSimdMath::SlVector4 m_velocityDirection; // +0x40
    SlSimdMath::SlVector4 m_launchPosition; // +0x50
    SlSimdMath::SlSimdFloat m_initSpeed; // +0x60
    SlSimdMath::SlVector4 m_launchOffset; // +0x70
    SlSimdMath::SlVector4 m_climbDirection; // +0x80
    float m_climbTime; // +0x90
    char m_unknown94[0xC];
    SlSimdMath::SlSimdFloat m_launchSpeed; // +0xA0  Guessed name: the owner's speed at launch, added to m_initSpeed until the climb
    SlSimdMath::SlSimdFloat m_changeDirectionRate; // +0xB0
    SlSimdMath::SlSimdFloat m_turnToTargetThreshold; // +0xC0
    SlSimdMath::SlSimdFloat m_acceleration; // +0xD0
    SlSimdMath::SlSimdFloat m_maxSpeed; // +0xE0
    SlSimdMath::SlSimdFloat m_maxSpeedAir; // +0xF0
    SlSimdMath::SlSimdFloat m_targetDistance; // +0x100
    SlSimdMath::SlSimdFloat m_turnRate; // +0x110
    float m_respotOffset; // +0x120
    float m_minHover; // +0x124
    int m_keepAcross; // +0x128
    char m_unknown12C[0x14];
    SlSimdMath::SlSimdFloat m_unknown140; // +0x140
    float m_blockingDistance; // +0x150
    char m_unknown154[0xC];
    SlSimdMath::SlSimdFloat m_chaseOffsetZ; // +0x160
    SlSimdMath::SlSimdFloat m_chaseOffsetY; // +0x170
    SlSimdMath::SlVector4 m_offsetPoint; // +0x180
    SlSimdMath::SlSimdFloat m_chaseAccn; // +0x190
    SlSimdMath::SlSimdFloat m_chaseDuration; // +0x1A0
    SlSimdMath::SlSimdFloat m_speedThreshold; // +0x1B0
    SlSimdMath::SlSimdFloat m_speedThresholdFlying; // +0x1C0
    SlSimdMath::SlSimdFloat m_chaseDistanceScale; // +0x1D0
    float m_snakingPhase; // +0x1E0
    float m_snakingSpeed; // +0x1E4
    float m_sideSpeed; // +0x1E8
    float m_snakingMaxOffsetX; // +0x1EC
    float m_diveSpeed; // +0x1F0
    float m_sideLimit; // +0x1F4
    float m_homingLead; // +0x1F8
    float m_retargetTime; // +0x1FC
    float m_hitDistance; // +0x200
    int m_fixedTime; // +0x204
    float m_turnTime; // +0x208
    char m_unknown20C[0x4];
    SlSimdMath::SlSimdFloat m_turnSpeed; // +0x210
    char m_unknown220[0x10];
    int m_picksTargets; // +0x230
    int m_state; // +0x234
    Racer * m_pTarget; // +0x238
    Racer * m_pEvadedBy; // +0x23C
    unsigned int m_launcher; // +0x240
    float m_launchDelay; // +0x244
    char m_unknown248[0x8];
    SlSimdMath::SlSimdFloat m_chargeUpOffsetDistance; // +0x250
    WeaponObject * m_pWeaponObject; // +0x260
    char m_unknown264[0xC];
    SlSimdMath::SlSimdFloat m_speed; // +0x270
    WeaponSetup_Rocket * m_pSetup; // +0x280
    SlSimdMath::SlMatrix4 m_matrix; // +0x290
    SePtr<SeInstanceNodeVapourTrail> m_trails[3]; // +0x2D0
    SlSimdMath::SlVector4 m_launchDirection; // +0x2F0
    int m_autoAim; // +0x300
    unsigned int m_defaultFireForward; // +0x304
    SlCollisionRay m_ray; // +0x310
    int m_retarget; // +0x560
    float m_turnDistance; // +0x564
    float m_life; // +0x568
    float m_startOffset; // +0x56C
    float m_offset; // +0x570
    float m_targetOffset; // +0x574
    float m_offsetBlend; // +0x578
    float m_expireDistFromTrack; // +0x57C
    unsigned int m_detectWaterSurface; // +0x580
    int m_launchedInStunt; // +0x584
    WeaponAnim_1stPlaceAttack m_1stPlaceAttack; // +0x588
    WeaponAnim_IceCannon m_iceCannon; // +0x590
    WeaponAnim_Flippy m_flippy; // +0x59C
    float m_fallSpeed; // +0x5A0
    WeaponHomingChaseMode m_chaseMode; // +0x5B0
    float m_respotTimer; // +0x6F0
    float m_targetTrackDist; // +0x6F4
    float m_matchSpeedMinimum; // +0x6F8
    float m_matchSpeedScale; // +0x6FC
    float m_matchSpeedTime; // +0x700
    float m_targetTimer; // +0x704
    float m_targetInterval; // +0x708
    Racer * m_pIgnoreRacers[10]; // +0x70C
    ::eDriveMode m_driveMode; // +0x734
    SlSimdMath::SlVector4 m_splineUpSaved; // +0x740
    float m_speedBlendTime; // +0x750
    int m_noAcceleration; // +0x754
};
