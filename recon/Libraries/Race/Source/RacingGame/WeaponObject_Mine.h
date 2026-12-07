#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "GenericWeaponEffect.h"

class GameEffectAnimation;
class GameEffectParticleSystem;
class NavRacingLineLocation;
class Racer;
class SlCollisionObject;
class SlCollisionPoint;
class WeaponLaunchProperties;
class WeaponObject;
class WeaponSetup_Mine;
namespace SlSimdMath { class SlVector4; }

class WeaponObject_Mine
{
public:
    virtual ~WeaponObject_Mine() {} // 0x006C1F00
    virtual void AddEffects(const WeaponLaunchProperties&); // 0x0073BB70
    virtual void UpdateEffect(GameEffectAnimation*, WeaponObject*); // 0x0073AB00
    virtual void EndEffect(GameEffectAnimation*, int); // 0x0073ABB0
    virtual void TriggerReloadEffect(); // 0x00738840

    WeaponObject_Mine();  // 0x00738230
    void InitialiseTargeting(WeaponLaunchProperties*);  // 0x00738290
    void UpdateForwardTargeting(float);  // 0x00738350 [fp-callees]
    void UpdateCollision(float);  // 0x007384D0
    void Detonate_Mine(Racer*);  // 0x00738790 [file-fp]
    void Destroy_Mine(int);  // 0x007387F0
    void SetWeaponObject(WeaponObject*);  // 0x007388C0
    int RepositionOnLand(SlSimdMath::SlVector4*);  // 0x007388D0 [scored]
    SlSimdMath::SlVector4 PushApartGroupMates(float, const SlSimdMath::SlVector4&);  // 0x00738AF0 [file-fp]
    static void CalculateScaleTransform(SlSimdMath::SlMatrix4&, const WeaponObject*);  // 0x00738BD0 [callgraph3]
    SlSimdMath::SlVector4 CalcSurfacePoint();  // 0x00738DA0
    SlSimdMath::SlVector4 LimitToTrackWidth(const SlSimdMath::SlVector4&);  // 0x00738E60
    void OnCollisionWithOwner();  // 0x00738F20
    static int IsWeaponFiringBackwards(unsigned int, const WeaponSetup_Mine&);  // 0x00738F40
    SlSimdMath::SlMatrix4 GetTransform();  // 0x00738F80
    int GetDriverStatusDuration();  // 0x00738FC0 [callgraph2]
    float GetDriverStatusAnim();  // 0x00738FD0 [callgraph2]
    int RepositionOnWater(SlSimdMath::SlVector4*);  // 0x00738FE0
    SlSimdMath::SlVector4 CalcSurfaceNormal(NavRacingLineLocation*, const SlSimdMath::SlVector4&);  // 0x007390C0
    SlSimdMath::SlVector4 CalculateSinMovementOffset(float, float);  // 0x00739230
    void SetupLaunchDirection(const SlSimdMath::SlVector4&);  // 0x007392D0
    void Init_Mine(WeaponLaunchProperties*, SlSimdMath::SlVector4*);  // 0x00739440
    void RepositionOnSurface(SlSimdMath::SlVector4*);  // 0x00739AA0 [scored]
    void UpdateTrackTarget(float, int);  // 0x00739B60 [callers2]
    int RessolveTrackCollisionInternal(const SlSimdMath::SlVector4&, unsigned int);  // 0x0073A0D0
    void CheckForLaunchPastWall();  // 0x0073A330
    int Update_Water(float, float);  // 0x0073A3D0
    int Update_Land(float, float);  // 0x0073A670
    int Update_Air(float, float);  // 0x0073A7E0
    GameEffectAnimation * CreateAnimEffect(WeaponObject*);  // 0x0073A910
    void AddProjectileEffects();  // 0x0073ACB0
    int RessolveTrackCollision(const SlCollisionPoint*, const SlCollisionObject*);  // 0x0073AEC0
    void Update_Mine(float);  // 0x0073AF00 [callers2]

    GameEffectParticleSystem * m_pEffect; // +0x10
    char m_unknown14[0x4];
    int m_state; // +0x18
    float m_innerTrackingRadius; // +0x1C
    float m_outerTrackingRadius; // +0x20
    Racer * m_pFacing; // +0x24
    WeaponObject * m_pWeapon; // +0x28
    const WeaponSetup_Mine * m_pSetup; // +0x2C
    SlSimdMath::SlVector4 m_position; // +0x30
    SlSimdMath::SlVector4 m_start; // +0x40
    char m_unknown50[0x10];
    SlSimdMath::SlVector4 m_delta; // +0x60
    SlSimdMath::SlVector4 m_transform; // +0x70
    float m_homingStartDelay; // +0x80
    float m_hoverAge; // +0x84
    float m_age; // +0x88
    float m_stallTime; // +0x8C
    float m_scaleStart; // +0x90
    float m_scaleEnd; // +0x94
    float m_scale; // +0x98
    float m_scaleTime; // +0x9C
    int m_unknownA0; // +0xA0
    int m_unknownA4; // +0xA4
    int m_unknownA8; // +0xA8
    int m_dropped; // +0xAC
    int m_rearFired; // +0xB0
    SlSimdMath::SlVector4 m_groundOffset; // +0xC0
    float m_hoverLow; // +0xD0
    float m_hoverHigh; // +0xD4
    float m_hoverTime; // +0xD8
    SlSimdMath::SlVector4 m_waterPosition; // +0xE0
    float m_acceleration; // +0xF0
    float m_maxSpeed; // +0xF4
    SlSimdMath::SlVector4 m_launchDirection; // +0x100
    float m_speed; // +0x110
    SlSimdMath::SlVector4 m_direction; // +0x120
    SlSimdMath::SlVector4 m_side; // +0x130
    SlSimdMath::SlVector4 m_velocity; // +0x140
    float m_homingAcceleration; // +0x150
    float m_topSpeed; // +0x154
    float m_deceleration; // +0x158
    SlSimdMath::SlVector4 m_backDirection; // +0x160
    float m_reevaluateTargetTime; // +0x170
    int m_reevaluateTimer; // +0x174
    float m_travelLimit; // +0x178
    float m_travelled; // +0x17C
    int m_bounces; // +0x180
    float m_damping; // +0x184
    int m_bounceCount; // +0x188
    int m_maxBounces; // +0x18C
    float m_savedArm; // +0x190
    int m_armed; // +0x194
    int m_ownerTouched; // +0x198
    float m_fallSpeed; // +0x19C
    GenericWeaponEffect m_genericEffect; // +0x1A0
    int m_firstStep; // +0x334
    SlSimdMath::SlVector4 m_normal; // +0x340
    SlSimdMath::SlVector4 m_targetPoint; // +0x350
};
