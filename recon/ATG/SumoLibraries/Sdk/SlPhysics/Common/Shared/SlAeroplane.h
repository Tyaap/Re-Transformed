#pragma once
#include "SlBarrelRoll.h"
#include "SlPhysics/Common/Aeroplane/SlAeroplaneSetup.h"
#include "SlPhysics/Common/Aeroplane/SlAeroplaneDrift.h"
#include "ePlatformControlType.h"

class SlAeroplaneControls
{
public:
	void UpdateControls(float dt, ePlatformControlType controlType);  // 0x004CE570
	SlAeroplaneControls() { Reset(); }
	void Reset()
	{
		m_stickSensitivityX = 0;
		m_stickSensitivityY = 0;
		m_rawStick = 0;
		m_throttleAxis = 0.0f;
		m_steerMode = 0;
		m_roll = 0.0f;
		m_pitch = 0.0f;
		m_throttle = 0.0f;
		m_brakeScale = 0.0f;
		m_brakeAxis = 0.0f;
		m_brakeScaleAxis = 0.0f;
		m_boostAxis = 0.0f;
		m_elevatorAxis = 0.0f;
		m_rudderAxis = 0.0f;
		m_brake = 0.0f;
		m_boostActive = 0.0f;
		m_unknown28 = 0.0f;
		m_unknown30 = 0.0f;
		m_drift = 0.0f;
		m_throttleAssist = 1.0f;
	}
	void SetPitch(float value);  // 0x004A96C0
	float GetThrottle() const;  // 0x004A9700
	void SetThrottle(float value);  // 0x006B1E30
	void SetRoll(float value);  // 0x006B1E70
	void SetBrake(float value);  // 0x006B1EB0
	void SetDrift(float value);  // 0x006B1EF0
	void SetBoost(float amount);  // 0x007BF9D0
	void SetThrottleAxis(float value);  // 0x007C5FA0
	void SetSteerAxis(float value);  // 0x007C5FE0
	void SetBrakeAxis(float value);  // 0x007C6020

	const SlAeroplaneControlSetup* m_pSetup; // +0x0
	float m_roll; // +0x4
	float m_pitch; // +0x8
	float m_throttle; // +0xC
	float m_brake; // +0x10
	float m_boostActive; // +0x14
	float m_stickSensitivityX; // +0x18
	float m_stickSensitivityY; // +0x1C
	float m_brakeScale; // +0x20
	float m_elevatorAxis; // +0x24
	float m_unknown28; // +0x28
	float m_rudderAxis; // +0x2C
	float m_unknown30; // +0x30
	float m_throttleAxis; // +0x34
	float m_brakeAxis; // +0x38
	float m_brakeScaleAxis; // +0x3C
	float m_boostAxis; // +0x40
	float m_drift; // +0x44
	float m_throttleAssist; // +0x48
	unsigned int m_steerMode; // +0x4C
	unsigned int m_rawStick; // +0x50
};

#include "SlMaths/Common/SlVector4.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlBulletCollision.h"
#include "SlPhysics/Common/Car/SlCarNitro.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlSlowDown.h"
#include "SlPhysics/Common/SlCollShapeClasses.h"
#include "SlPhysics/Common/SlBodyClass.h"

class SlAeroplaneUpAxisListener;
class SlAeroplaneUserCollisionListener;
class SlBodyTimeStep;
namespace SlSimdMath { class SlVector4; }

class SlAeroplane : public SlBody
{
public:
	SlSimdMath::SlVector4 UpdateYaw(float dt);  // 0x004AB450
	void CalculatePitchYawRoll();  // 0x004AA610
	void UpdateThrust();  // 0x004AAD70
	SlSimdMath::SlVector4 UpdateRoll(float dt);  // 0x004AB4F0
	void CalcSpeedMinMaxDistance();  // 0x004ABBF0
	void SetupCollisionShape();  // 0x004A9E50
	void ApplyGravity();  // 0x004AAFA0
	~SlAeroplane();
	SlAeroplane();  // 0x004A9730
	void Create();  // 0x004A9B10
	void Reset();  // 0x004A9B30
	void InitFromPhysicsBody(SlBody* body);  // 0x004A9CF0
	void UpdateSetup();  // 0x004A9D20
	void ApplyAllExternalForces(const SlBodyTimeStep& step);  // 0x004AA020
	void UpdateTrackUp(float deltaTime);  // 0x004AA800
	void ApplyDrag();  // 0x004AB710
	void TriggerBarrelRoll(int type, float duration, float amount);  // 0x004ABB00
	void UpdateVelocity(float time);  // 0x004ABCB0
	void UpdatePosition(float time);  // 0x004ABD90
	void UserCollisionDetect();  // 0x004ABEB0
	void OnAddToWorld();  // 0x004AC330
	void OnRemoveFromWorld();  // 0x004AC360
	void UpdateSAPVisibility(unsigned int visible);  // 0x004AC390
	void UpdateWaterPushAway();  // 0x004AC3D0
	void SetTopSpeedMul(float multiplier);  // 0x004AC860

	SlAeroplaneSetup m_setup; // +0x2F0
	SlAeroplaneControls m_controls; // +0x4E0
	SlAeroplaneDrift m_drift; // +0x534
	SlowDown m_slowDown; // +0x5D0
	SlSimdMath::SlVector4 m_bodyCorners[3]; // +0x5F0
	float m_speed; // +0x620
	float m_topSpeedMul; // +0x624
	float m_trackPitch; // +0x628
	float m_trackRoll; // +0x62C
	float m_speedFraction; // +0x630
	SlBarrelRoll m_barrelRoll; // +0x640
	float m_climbLimit; // +0x7B0
	SlAeroplaneUserCollisionListener* m_pUserCollisionListener; // +0x7B4
	SlAeroplaneUpAxisListener* m_pUpAxisListener; // +0x7B8
	SlSimdMath::SlMatrix4 m_trackFrame; // +0x7C0
	SlSimdMath::SlVector4 m_yawAxis; // +0x800
	SlSimdMath::SlVector4 m_sideAxis; // +0x810
	SlSimdMath::SlVector4 m_rollAxis; // +0x820
	SlSimdMath::SlVector4 m_trackUp; // +0x830
	SlSimdMath::SlVector4 m_worldUp; // +0x840
	SlSimdMath::SlVector4 m_climbPush; // +0x850
	float m_unknown860; // +0x860
	SlCollisionRay m_ray; // +0x870
	float m_thrustSpeedScale; // +0xAC0
	float m_rudder; // +0xAC4
	float m_elevator; // +0xAC8
	float m_stickX; // +0xACC
	float m_stickY; // +0xAD0
	SlCollShapeGroup* m_pShapeGroup; // +0xAD4
	SlSimdMath::SlMatrix4 m_shapeTransforms[2]; // +0xAE0
	SlBulletCollision m_bulletCollision; // +0xB60
	ePlatformControlType m_controlType; // +0xDE0
};
