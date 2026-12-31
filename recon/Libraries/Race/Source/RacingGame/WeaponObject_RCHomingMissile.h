#pragma once
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Race/Source/WeaponSetup_RCHomingMissile.h"
#include "SeCore/Common/SePtr.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlVector4.h"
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

// Guessed: the names (behaviour). How the missile moves, in m_movementType; no code stores or tests 0 to 2.
enum RCHomingMissileMovement
{
	RCHomingMissileMovement_Free = 3,
	RCHomingMissileMovement_Catch = 4,
	RCHomingMissileMovement_Chase = 5,
};

class WeaponObject_RCHomingMissile
{
public:
	void TurnToTarget_Rear(float distance, WeaponSetup_RCHomingMissile::WeaponSetup_RCVehicle& setup);  // 0x007E63B0
	const WeaponSetup_RCHomingMissile::WeaponSetup_RCVehicle* GetVehicleSetupPtr();  // 0x007E6350
	void UpdateTargets(float dt);
	void UpdateSurfaceOrientation();
	void StartBoostParticle();
	void UpdateParticles();
	void UpdatePosition();
	void UpdateCollision();
	void InitialiseNavTracker();
	void SetupSurfaceVehicle();
	void SetupVapourTrail(SeInstanceTransformNode* parent, const char* material, const char* texture, SePtr<SeInstanceNodeVapourTrail>& trail);  // 0x007E81F0
	int HitGround(SlSimdMath::SlVector4& point, SlSimdMath::SlMatrix4& m);  // 0x007E54E0
	int HitWater(SlSimdMath::SlSimdFloat& height, SlSimdMath::SlMatrix4& m);  // 0x007E60E0
	void GetTrackUp(SlSimdMath::SlVector4* up);
	void ShowEntity(GameEffectAnimation* effect, unsigned int show);
	void UpdateChaseMode(float dt);  // 0x007E53D0
	float GetDistanceToTarget(Racer* racer);  // 0x007E5450
	void UpdateRacingLineOffset(float deltaTime);  // 0x007E5780
	int GetTargetSplinePoint(SlSimdMath::SlVector4& point);  // 0x007E5800
	int GetTargetPointInZDirection(SlSimdMath::SlVector4& point);  // 0x007E58A0
	void UpdateMatchSpeed();  // 0x007E58E0
	void Detonate_RCHomingMissile(Racer* victim);  // 0x007E5970
	void SetWeaponObject(WeaponObject* weapon);  // 0x007E59B0
	int AllowCollisionWithSurface();  // 0x007E59C0
	int AllowLockOn(Racer* racer);  // 0x007E59E0
	int AllowCollisionWithRacer(Racer* racer);  // 0x007E5A30
	int IsChasing() const;  // 0x007E5A70
	static WeaponSetup_RCHomingMissile::WeaponSetup_RCVehicle* GetVehicleSetup(RCHomingVarients variant, WeaponSurfaceTypes surface);  // 0x007E5AA0
	static int DetermineVarient(unsigned int backwards);  // 0x007E5AD0
	int CheckHitVehicle(Racer* racer);  // 0x007E5AF0
	float CalcDistanceToTarget(Racer* racer);  // 0x007E5C10
	static WeaponSetup_RCHomingMissile* GetDefaultSetup();  // 0x007E5C80
	void InitialiseMovementVariables(Racer* racer);  // 0x007E5C90
	void InitialiseWeaponObject();  // 0x007E5E20
	void InitialiseTargetting(WeaponLaunchProperties* properties);  // 0x007E5EA0
	void UpdateTravelForward(float dt);  // 0x007E5FC0
	void UpdateMovementType(float);  // 0x007E6030
	void UpdateNavTracker();  // 0x007E62D0
	float CalculateSteeringPitch() const;  // 0x007E6420
	void UpdateSteeringRollForAir(float dt);  // 0x007E64F0
	void UpdateSteeringRollForWater(float dt);  // 0x007E6660
	float CalculateSteeringYaw() const;  // 0x007E68A0
	void UpdateVelocity(float dt);  // 0x007E6970
	void HandleTrackWallCollision(const SlCollisionPoint& point, const SlCollisionObject& object);  // 0x007E6B80
	void ProcessTransform(TriggerPhantomCollisionListener* listener);  // 0x007E6E80
	void OnRacerEvade(Racer* racer, unsigned int destroyed, unsigned int award);  // 0x007E6F90
	void UpdateRacerAvoid(float);  // 0x007E7080
	void Reset();  // 0x007E72C0
	void UpdateAirOrientation();  // 0x007E7520
	float GetAirLevelShare();  // not in the original: a part of UpdateAirOrientation
	float GetAirTurnPart(float dt);  // not in the original
	void UpdateLandWaterOrientation();  // 0x007E7780
	void EaseTargetPoint();  // not in the original: the step both steerings take toward the goal
	void UpdateSteering_Rear();  // 0x007E7A30
	void UpdateSteering_Forward();  // 0x007E7AF0
	void UpdateSteeringPitch(float dt);  // 0x007E7C00
	void UpdateSteeringYaw(float dt);  // 0x007E7D90
	void Destroy();  // 0x007E7F20
	void HitTriggerPhantom(TriggerPhantomCollisionListener* listener);  // 0x007E8000
	WeaponObject_RCHomingMissile();  // 0x007E8050
	int CreateAnimEffect(GameEffectAnimation** slot, unsigned int model);  // 0x007E80D0
	void UpdateModelTransforms();  // 0x007E8410
	void UpdateSteering(float dt);  // 0x007E8550
	SePtr<SeNodeBase> GetParentNode() const;  // 0x007E85E0
	void InitialiseVFX(WeaponLaunchProperties* properties);  // 0x007E8670
	void ChangeVFXForSurfaceType();  // 0x007E8900
	void ChangeModelForSurfaceType();  // 0x007E8CD0
	void UpdateSurfaceType(float dt);  // 0x007E8F90
	void InitialiseSurfaceVariables(Racer* racer);  // 0x007E9050
	void Update_RCHomingMissile(float dt);  // 0x007E90D0
	void Init_RCHomingMissile(WeaponLaunchProperties* properties);  // 0x007E9250

	WeaponObject* m_pWeaponObject; // +0x0
	SlSimdMath::SlMatrix4 m_matrix; // +0x10
	WeaponSetup_RCHomingMissile::WeaponSetup_RCVehicle m_setup; // +0x50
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
	GameEffectAnimation* m_pEffectA; // +0x178
	GameEffectAnimation* m_pEffectC; // +0x17C
	GameEffectAnimation* m_pEffectB; // +0x180
	GameEffectParticleSystem* m_pParticlesA; // +0x184
	GameEffectParticleSystem* m_pParticlesB; // +0x188
	GameEffectParticleSystem* m_pParticlesC; // +0x18C
	GameEffectParticleSystem* m_pParticlesE; // +0x190
	GameEffectParticleSystem* m_pBoostParticles; // +0x194
	int m_boostStarted; // +0x198
	SePtr<SeInstanceNodeVapourTrail> m_trail; // +0x19C
	eDriveMode m_driveMode; // +0x1A4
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
