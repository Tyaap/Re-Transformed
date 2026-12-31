#pragma once
#include "SlPhysics/Common/Camera/SlCarDriveLineComponent.h"

class CarDrivelineSetup;
class CarWheel;

class CarDifferential : public CarDriveLineComponent
{
public:
	explicit CarDifferential(int index)
	{
		m_pWheelA = 0;
		m_pWheelB = 0;
		m_index = index;
	}
	virtual ~CarDifferential();  // 0x004DB280
	virtual void Reset();  // 0x004DB0F0
	void ApplyDifferential();  // 0x004DB120
	void UpdateMaxRotations(float maxRotations);
	void UpdateMinRotations(float minRotations);
	void LockVelocityToWheels();  // 0x004DB220

	CarDrivelineSetup* m_pSetup; // +0x20
	CarWheel* m_pWheelA; // +0x24
	CarWheel* m_pWheelB; // +0x28
	unsigned int m_unlockedSteps; // +0x2C
	float m_torque; // +0x30
	int m_index; // +0x34
};
