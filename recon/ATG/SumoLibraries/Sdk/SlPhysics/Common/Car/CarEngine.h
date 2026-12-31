#pragma once
#include "SlCarSetup.h"
#include "SlPhysics/Common/Camera/SlCarDriveLineComponent.h"

class CarEngine : public CarDriveLineComponent
{
public:
	CarEngine()
	{
		m_pSetup = 0;
		m_frictionScale = 1.0f;
		m_torqueScale = 1.0f;
		m_boostTorqueScale = 1.0f;
	}
	virtual ~CarEngine();  // 0x004A5AD0
	virtual void Reset();  // 0x004A5B10
	float GetMinTorque(float rpm) const;
	float GetMaxTorque(float rpm) const;
	void CalcCurrentTorques(float dt);  // 0x004A5C50
	float GetThrottleForTorque(float torque) const;  // 0x004A5D40
	void UpdateSetup()
	{
		const CarDrivelineSetup* const setup = m_pSetup;
		m_inertia = setup->m_mFEngineInertia;
		m_inverseInertia = setup->m_mFEngineInertia != 0.0f ? 1.0f / setup->m_mFEngineInertia : 1.0f;
		m_maxRotations = setup->m_torqueCurve.m_fXMax * 0.10471971f;
		m_minRotations = setup->m_torqueCurve.m_fXMin * 0.10471971f;
		CalculateIdleThrottle();
	}
	void CalculateIdleThrottle();  // 0x004A5BC0

	CarDrivelineSetup* m_pSetup; // +0x20
	float m_minTorque; // +0x24
	float m_maxTorque; // +0x28
	float m_torque; // +0x2C
	float m_frictionScale; // +0x30
	int m_noTorqueScale; // +0x34
	float m_idleThrottle; // +0x38
	float m_throttle; // +0x3C
	float m_torqueScale; // +0x40
	float m_boostTorqueScale; // +0x44
	float m_limiterTimer; // +0x48
};
