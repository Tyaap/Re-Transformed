#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlMaths/Common/SlSimd.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"

class GameEffectAnimation;
class GameEffectParticleSystem;
class Racer;
class SeInstanceNodeVapourTrail;
class SeInstanceTransformNode;
class WeaponObject;
class WeaponSetup_UFOAnim;
namespace SlSimdMath { class SlVector4; }

class WeaponAnim_UFO
{
public:
	void SetTarget(Racer* racer);  // 0x008AE370
	void SetTrackInFront();  // 0x008AE390
	void UpdateRacingLineOffset(float step);  // 0x008AE3D0
	float CalcYDiffInTrackSpace(const SlSimdMath::SlVector4& from, const SlSimdMath::SlVector4& to, const SlSimdMath::SlVector4& up);  // 0x008AE470
	void UpdateOrientation();  // 0x008AE530
	void UpdateNavTracker(float);  // 0x008AE6B0
	void MoveToNewTarget();  // 0x008AE720
	void InitUFOMovement();  // 0x008AE740
	void PlayAnimBeamOn(GameEffectAnimation* animation);  // 0x008AE8F0
	void PlayAnimBeamOff(GameEffectAnimation* animation);  // 0x008AE910
	void PlayAnimDisappear(GameEffectAnimation* animation);  // 0x008AE930
	void UpdateStates();  // 0x008AE990
	void UpdateSteering(float dt);  // 0x008AE9F0
	void AdjustVerticalPosition(float dt, float rate, const SlSimdMath::SlVector4& point);  // 0x008AED10
	void UpdateAnimStates(GameEffectAnimation* animation, float);  // 0x008AEE70
	int LimitSpeedToHitTargetPosition(float& speed, float dt);  // 0x008AEEF0
	SlSimdMath::SlVector4 GetTargetSplinePoint();  // 0x008AEFE0
	void UpdateVelocity(float dt);  // 0x008AF190
	SlSimdMath::SlVector4 GetTargetPoint();  // 0x008AF380
	void Reset();  // 0x008AF4B0
	void Initialise(Racer* racer, WeaponSetup_UFOAnim* setup, unsigned int target);  // 0x008AF5C0
	GameEffectAnimation* CreateAnim(unsigned int);  // 0x008AF5F0
	void PlayAnimAppear(GameEffectAnimation* animation);  // 0x008AF810
	void DestroyAnimEffect(GameEffectAnimation* animation);  // 0x008AF8B0
	void UpdatePosition(float dt);  // 0x008AF930
	void UpdateModelTransform(GameEffectAnimation* animation, float dt);  // 0x008AFBA0
	void UpdateTargetPoint();  // 0x008AFE20
	WeaponAnim_UFO();  // 0x008AFF00
	void SetupVapourTrail(SeInstanceTransformNode* parent, char* material, char* texture, SePtr<SeInstanceNodeVapourTrail>& trail, float width);  // 0x008AFF70
	GameEffectAnimation* CreateAnimEffect(Racer* racer, unsigned int, unsigned int mode);  // 0x008B0150
	void Update(GameEffectAnimation* animation, float dt);  // 0x008B0440
	void UpdateAnim(GameEffectAnimation* animation, float dt);  // 0x008B0540

	int m_animState; // +0x0
	int m_lastAnimState; // +0x4
	int m_mode; // +0x8
	int m_moveState; // +0xC
	WeaponObject* m_pOwner; // +0x10
	Racer* m_pRacer; // +0x14
	Racer* m_pTargetRacer; // +0x18
	WeaponSetup_UFOAnim* m_pSetup; // +0x1C
	int m_targetPassed; // +0x20
	int m_leaving; // +0x24
	float m_spin; // +0x28
	GameEffectParticleSystem* m_pTrailSystem; // +0x2C
	GameEffectParticleSystem* m_pBeamSystem; // +0x30
	float m_forwardSpeed; // +0x34
	float m_climbRate; // +0x38
	float m_distanceLeft; // +0x3C
	NavRacingLineLocation m_location; // +0x40
	NavRacingLineLocation m_targetLocation; // +0x90
	float m_wantedLineOffset; // +0xE0
	float m_beamTime; // +0xE4
	SlSimdMath::SlMatrix4 m_transform; // +0xF0
	SlSimdMath::SlVector4 m_targetPosition; // +0x130
	SlSimdMath::SlVector4 m_position; // +0x140
	SlSimdMath::SlVector4 m_hoverOffset; // +0x150
	SlSimdMath::SlVector4 m_heading; // +0x160
	float m_acceleration; // +0x170
	float m_braking; // +0x174
	SlSimdMath::SlVector4 m_velocity; // +0x180
	float m_lineOffset; // +0x190
	SlSimdMath::SlVector4 m_targetSplinePoint; // +0x1A0
	float m_blend; // +0x1B0
	char m_unknown1B4[0x4];
	unsigned int m_targetIndex; // +0x1B8
	SlSimdMath::SlVector4 m_hoverPoint; // +0x1C0
	float m_bob; // +0x1D0
	SePtr<SeInstanceNodeVapourTrail> m_pNode; // +0x1D4
};
