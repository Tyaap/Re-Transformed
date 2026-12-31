#pragma once
#include "SlMaths/Common/SlVector4.h"
#include "SlArcadeDriftBaseClass.h"

class CarArcadeDriftConfig;
class CarPhysics;
namespace SlSimdMath { class SlVector4; }

// Guessed: the names (behaviour; no symbol or string names them). The arcade drift step in m_state.
enum CarDriftState
{
	CarDriftState_None = 0,
	CarDriftState_WaitingForGround = 1,  // mid-air starts not allowed
	CarDriftState_Entering = 2,  // the enter spring until the enter time
	CarDriftState_Drifting = 3,  // no new drift may start
	CarDriftState_Ending = 4,  // the exit turn rates
};

class CarArcadeDrift : public SlArcadeDriftBase
{
public:
	virtual void Reset();  // 0x004A6090
	int GetCanStartDrift() const;  // 0x004A70D0
	void CalculateCurrAngleAndAngVel();  // 0x004A6F50
	explicit CarArcadeDrift(CarPhysics* car);  // 0x004A5FF0
	void InternalReset();  // 0x004A60B0
	void CalcForces(float dt);  // 0x004A6130
	void UpdateVelocity(float dt);  // 0x004A6C50
	void ForceEndDrift(unsigned int reason);  // 0x004A71B0
	void SetCOMTransformAdjust(float angle);  // 0x004A71D0
	void RevertCOMTransformAdjust();  // 0x004A7600

	CarPhysics* m_pCar; // +0x34
	CarArcadeDriftConfig* m_pConfig; // +0x38
	CarDriftState m_state; // +0x3C
	int m_useTrackUp; // +0x40
	SlSimdMath::SlVector4 m_up; // +0x50
	float m_queuedSteer; // +0x60
	float m_rotation; // +0x64
	float m_turnRateScale; // +0x68
	float m_driftDirection; // +0x6C
	int m_driftPhase; // +0x70
	float m_targetAngle; // +0x74
	float m_driftAngle; // +0x78
	float m_stateTime; // +0x7C
	float m_totalDriftTime; // +0x80
	float m_driftRate; // +0x84
	float m_driftYawRate; // +0x88
	float m_currentStickRate; // +0x8C
	float m_yawRateBias; // +0x90
	char m_unknown94[0x4];
	float m_extraYawRate; // +0x98
	float m_yawRate; // +0x9C
	int m_turnVelocity; // +0xA0
	int m_restartCount; // +0xA4
	int m_reachedLimit; // +0xA8
	float m_timeSinceCollision; // +0xAC
};
