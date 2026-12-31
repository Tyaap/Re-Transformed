#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "Libraries/Race/Source/WeaponAnim_1stPlaceAttack.h"
#include "WeaponAnim_Flippy.h"
#include "SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/WeaponSetup_Rocket.h"
#include "WeaponHomingChaseMode.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "WeaponAnim_IceCannon.h"
#include "eDriveMode.h"
#include "WeaponType.h"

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
	virtual void AddEffects(SeInstanceEntityNode* a, SeInstanceEntityNode* b, SeInstanceEntityNode* c, const WeaponLaunchProperties& properties); // 0x007E0FB0
	virtual void CreateEffects(const WeaponLaunchProperties& properties); // 0x007DBF10
	virtual void UpdateEffects(const SlSimdMath::SlMatrix4& transform); // 0x007DB160
	virtual void EndEffects(); // 0x007DBCF0

	int GetTargetRespotLocation(Racer* racer, NavRacingLineLocation& location);  // 0x007DB0E0
	void UpdateBarrelRollStatus();  // 0x007DB200
	void UpdateMatchSpeed(SlSimdMath::SlSimdFloat& speed, float scale);  // 0x007DB240
	void NotifyTargetPlayer();  // 0x007DB310
	SlSimdMath::SlVector4 Distance(const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, unsigned int withHeight);  // 0x007DB340
	void CheckTurnToTargetThreshold(float dt);  // 0x007DB390
	int GetSplineBasis(SlSimdMath::SlVector4* point, SlSimdMath::SlVector4* direction, SlSimdMath::SlVector4* up, SlSimdMath::SlVector4* crossSection);  // 0x007DB640
	int GetTargetSplineBasis(SlSimdMath::SlVector4* position, SlSimdMath::SlVector4* direction, SlSimdMath::SlVector4* up, SlSimdMath::SlVector4* cross);  // 0x007DB760
	void UpdateDirectionToTarget(const SlSimdMath::SlVector4& target, float dt);  // 0x007DB870
	float GetTrackDistInMeters(NavRacingLineTracker* other);  // 0x007DBA10
	int AllowLockOn(Racer* racer);  // 0x007DBBA0
	int BlockedForLockOn(Racer* racer, unsigned int& lockStrength);  // 0x007DBBD0
	void SetWeaponObject(WeaponObject* weapon);  // 0x007DBCD0
	int CanBeCancelled() const;  // 0x007DBD70
	void Detonate1stPlace();  // 0x007DBD80
	void ClearNotifyTargetPlayer();  // 0x007DBE40
	void AddEffects_Rocket_Muzzle(const WeaponLaunchProperties& properties);  // 0x007DBE70
	float GetDistanceToTarget() const;  // 0x007DBFE0
	void OnRacerEvade(Racer* racer, unsigned int destroyed, unsigned int award);  // 0x007DC030
	int GetDriverStatusAnim();  // 0x007DC0D0
	float GetDriverStatusDuration();  // 0x007DC0E0
	int GetIsInBlockingDistance() const;  // 0x007DC0F0
	void AddIgnoreRacer(Racer* racer);  // 0x007DC170
	void RemoveIgnoreRacer(Racer* racer);  // 0x007DC1B0
	int ShouldIgnoreRacer(Racer* racer);  // 0x007DC1E0
	int GetIsRearFiring() const;  // 0x007DC210
	void InitVelocityDirection();  // 0x007DC270
	void InitIgnoreTargets(WeaponLaunchProperties* properties);  // 0x007DC530
	void RespotWeapon();  // 0x007DC5D0
	float CalculateSteeringYaw();  // 0x007DC720
	void UpdateChaseMode(float dt);  // 0x007DC820
	void UpdateNavTracker(float dt);  // 0x007DC8E0
	void GetTrackUp(SlSimdMath::SlVector4* up);  // 0x007DC9E0
	int HitWater(SlSimdMath::SlSimdFloat& height, SlSimdMath::SlMatrix4& m);  // 0x007DCA50
	int HitGround(SlSimdMath::SlVector4& point, SlSimdMath::SlMatrix4& m);  // 0x007DCC50
	void MoveDirectlyToTarget(float dt);  // 0x007DCF40
	void MoveDirectlyToOffset(float dt);  // 0x007DCF80
	void UpdateChasePosition(float dt);  // 0x007DCFA0
	void GetNearestSplineBasis(SlSimdMath::SlVector4* side, SlSimdMath::SlVector4* up);  // 0x007DD260
	float CalcDistanceToTarget(Racer* racer);  // 0x007DD310
	void Detonate(Racer* victim);  // 0x007DD3D0
	void StartVapourTrails();  // 0x007DD460
	int AllowCollision(Racer* racer);  // 0x007DD4B0
	void ChangeLaunchGroupTargetting(Racer* racer, unsigned int release);  // 0x007DD5D0
	void ProcessTransform(TriggerPhantomCollisionListener* listener);  // 0x007DD670
	int HandleCollisionWithSurface(const SlCollisionPoint& point, const SlCollisionObject&);  // 0x007DD780
	void Init_Rocket(WeaponLaunchProperties* props, SlSimdMath::SlVector4* direction);  // 0x007DD7B0
	void UpdateRespot(float dt);  // 0x007DE180
	void MoveAboveGround(float dt);  // 0x007DE320
	void UpdateSteeringYaw(float dt);  // 0x007DE5E0
	Racer* GetHomingTargetCar();  // 0x007DE6F0
	void Destroy();  // 0x007DE840
	void UpdateTransform();  // 0x007DE950
	void OnChangeTarget(Racer* target);  // 0x007DEC90
	void HitTriggerPhantom(TriggerPhantomCollisionListener* listener);  // 0x007DECE0
	void UpdateCollision(float dt);  // 0x007DEDC0
	void UpdateTargets();  // 0x007DF0E0
	void ApplyAcceleration(float dt);  // 0x007DF2A0
	void ApplyDirectionChanges(float dt);  // 0x007DFE60
	void SetupVapourTrail(SeInstanceEntityNode* entity, const char* material, const char* texture, SePtr<SeInstanceNodeVapourTrail>& trail, int);  // 0x007E03F0
	void CreateVapourTrails(SeInstanceEntityNode* a, SeInstanceEntityNode* b, SeInstanceEntityNode* c, WeaponType type);  // 0x007E05D0
	WeaponObject_Rocket();  // 0x007E0660
	void Update(float dt);  // 0x007E0DF0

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
	Racer* m_pTarget; // +0x238
	Racer* m_pEvadedBy; // +0x23C
	unsigned int m_launcher; // +0x240
	float m_launchDelay; // +0x244
	char m_unknown248[0x8];
	SlSimdMath::SlSimdFloat m_chargeUpOffsetDistance; // +0x250
	WeaponObject* m_pWeaponObject; // +0x260
	char m_unknown264[0xC];
	SlSimdMath::SlSimdFloat m_speed; // +0x270
	WeaponSetup_Rocket* m_pSetup; // +0x280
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
	Racer* m_pIgnoreRacers[10]; // +0x70C
	eDriveMode m_driveMode; // +0x734
	SlSimdMath::SlVector4 m_splineUpSaved; // +0x740
	float m_speedBlendTime; // +0x750
	int m_noAcceleration; // +0x754
};
