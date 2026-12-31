#pragma once
#include "SlCarSetup.h"
#include "SlPhysics/Common/Camera/SlCarDriveLineComponent.h"

class CarDifferential;

class CarDriveDifferential : public CarDriveLineComponent
{
public:
	CarDriveDifferential()
	{
		m_pDifferentials[0] = 0;
		m_pDifferentials[1] = 0;
		m_ratioScale = 1.0f;
	}
	virtual ~CarDriveDifferential();
	virtual void Reset();  // 0x004DB370
	void CalcForces(float torque, float inertia, float peakMix);  // 0x004DB3B0
	float GetMaxEngineTorqueForTCS(float dt, float inertia);  // 0x004DB640
	void ApplyDifferential(float dt);
	void UpdateSetup();  // 0x004DB2D0
	void LockVelocityToWheels();  // 0x004DB510
	void UpdateMaxRotations(float maxRotations);  // 0x004DB580
	void UpdateMinRotations(float minRotations);  // 0x004DB5E0

	CarDrivelineSetup* m_pSetup; // +0x20
	CarDifferential* m_pDifferentials[2]; // +0x24
	float m_ratioScale; // +0x2C
};
