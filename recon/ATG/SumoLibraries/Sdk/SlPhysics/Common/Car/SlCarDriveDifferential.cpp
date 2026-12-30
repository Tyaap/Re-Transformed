
#include "SlMemory/Common/SlMemory.h"
#include "CarDifferential.h"
#include "CarDriveDifferential.h"
#include "SlCarSetup.h"
#include "SlCarWheel.h"
#include "SlPhysics/Common/Camera/SlCarDriveLineComponent.h"
#include "SeCore/Common/SeTickRate.h"
#include <math.h>

CarDriveDifferential::~CarDriveDifferential()
{
	m_pDifferentials[0] = 0;
	m_pDifferentials[1] = 0;
}

// the axle differentials get ratio 1 and their setup's inertia; the drive gets the final drive's ratio and inertia
void CarDriveDifferential::UpdateSetup()
{
	CarDifferential* const front = m_pDifferentials[0];
	front->m_ratio = 1.0f;
	const float frontInertia = front->m_pSetup->m_mFDiffInertia;
	front->m_inertia = frontInertia;
	front->m_inverseInertia = frontInertia == 0.0f ? 1.0f : 1.0f / frontInertia;
	CarDifferential* const rear = m_pDifferentials[1];
	rear->m_ratio = 1.0f;
	const float rearInertia = rear->m_pSetup->m_mFDiffInertia;
	rear->m_inertia = rearInertia;
	rear->m_inverseInertia = rearInertia == 0.0f ? 1.0f : 1.0f / rearInertia;
	m_ratio = m_pSetup->m_mFFinalDriveRatio;
	const float inertia = m_pSetup->m_finalDriveInertia;
	m_inertia = inertia;
	if (inertia != 0.0f)
	{
		m_inverseInertia = 1.0f / inertia;
		return;
	}
	m_inverseInertia = 1.0f;
}

void CarDriveDifferential::Reset()
{
	CarDriveLineComponent::Reset();
	m_pDifferentials[0]->Reset();
	m_pDifferentials[1]->Reset();
	m_ratioScale = 1.0f;
}

void CarDriveDifferential::CalcForces(float torque, float inertia, float peakMix)
{
	const CarDrivelineSetup* const setup = m_pSetup;
	m_ratio = setup->m_mFFinalDriveRatio * m_ratioScale;
	float frontTorque = torque * setup->m_mFDriveRatioFront;
	float rearTorque = (1.0f - setup->m_mFDriveRatioFront) * torque;
	float frontInertia = inertia;
	float rearInertia = inertia;
	if (setup->m_mFDriveRatioFront == 1.0f)
	{
		rearInertia = 0.0f;
	}
	else if (setup->m_mFDriveRatioFront == 0.0f)
	{
		frontInertia = 0.0f;
	}
	float locking = 0.0f;
	if (setup->m_mFDriveRatioFront < 1.0f && setup->m_mFDriveRatioFront > 0.0f)
	{
		locking = m_pDifferentials[0]->m_velocity - m_pDifferentials[1]->m_velocity;
		locking *= -setup->m_mF4WDDiffLockingCoeff;
	}
	CarDifferential* const front = m_pDifferentials[0];
	frontTorque = locking + frontTorque;
	front->m_pWheelA->SetDriveInertia(frontInertia, peakMix);
	front->m_pWheelB->SetDriveInertia(frontInertia, peakMix);
	front->m_pWheelA->m_driveTorque = frontTorque;
	front->m_pWheelB->m_driveTorque = frontTorque;
	front->m_torque = frontTorque;
	CarDifferential* const rear = m_pDifferentials[1];
	rearTorque = rearTorque - locking;
	rear->m_pWheelA->SetDriveInertia(rearInertia, peakMix);
	rear->m_pWheelB->SetDriveInertia(rearInertia, peakMix);
	rear->m_pWheelA->m_driveTorque = rearTorque;
	rear->m_pWheelB->m_driveTorque = rearTorque;
	rear->m_torque = rearTorque;
}

// both axle differentials
void CarDriveDifferential::ApplyDifferential(float dt)
{
	m_pDifferentials[0]->ApplyDifferential(dt);
	m_pDifferentials[1]->ApplyDifferential(dt);
}

void CarDriveDifferential::LockVelocityToWheels()
{
	m_pDifferentials[0]->LockVelocityToWheels();
	m_pDifferentials[1]->LockVelocityToWheels();
	const float split = m_pSetup->m_mFDriveRatioFront;
	const float mixed = m_pDifferentials[0]->m_velocity * split
		+ (1.0f - split) * m_pDifferentials[1]->m_velocity;
	m_velocity = ClampRotations(mixed);
}

void CarDriveDifferential::UpdateMaxRotations(float maxRotations)
{
	m_maxRotations = maxRotations == kUnlimited ? kUnlimited : maxRotations / m_ratio;
	m_pDifferentials[0]->UpdateMaxRotations(m_maxRotations);
	m_pDifferentials[1]->UpdateMaxRotations(m_maxRotations);
}

void CarDriveDifferential::UpdateMinRotations(float minRotations)
{
	m_minRotations = minRotations == -kUnlimited ? -kUnlimited : minRotations / m_ratio;
	m_pDifferentials[0]->UpdateMinRotations(m_minRotations);
	m_pDifferentials[1]->UpdateMinRotations(m_minRotations);
}

// the most engine torque (at the wheels) that keeps every driven wheel within its aid speed
float CarDriveDifferential::GetMaxEngineTorqueForTCS(float dt, float inertia)
{
	float limit = kUnlimited;
	// not in the original: the torque that brings the wheel to its aid speed by the end of the 60 Hz
	// tick (the time left in it), as the original does over its one step. Over one tick it let the wheel spin up
	// close to the limit every step, for more grip and quicker starts than the original; over a whole 60 Hz step every
	// tick it lagged, for less
	const float kStepTime = 1.0f / 60.0f;
	const unsigned int perBase = SeTickRate::TicksPerBaseTick();
	dt = dt * static_cast<float>(perBase - SeTickRate::g_fastTick % perBase);
	dt = dt < kStepTime ? dt : kStepTime;  // (the rolling road's steps are whole ones at any tick)
	if (dt > 0.0f)
	{
		for (unsigned int i = 0; i < 2; ++i)
		{
			const CarDifferential* const differential = m_pDifferentials[i];
			if (differential->m_torque != 0.0f)
			{
				{
					// the drive torque that keeps the wheel within its aid speed over the step
					const CarWheel* const wheel = differential->m_pWheelA;
					const float headroom = wheel->m_maxVelocityForAids - wheel->m_velocity;
					if (wheel->m_velocity > 0.0f)
					{
						if (headroom > 0.0f)
						{
							const float totalInertia = wheel->m_inertia + inertia;
							const float torque = headroom * totalInertia / dt;
							if (torque < limit)
							{
								limit = torque;
							}
						}
						else
						{
							limit = 0.0f;
						}
					}
					else if (headroom < 0.0f)
					{
						const float totalInertia = wheel->m_inertia + inertia;
						const float torque = fabsf(headroom * totalInertia / dt);
						if (torque < limit)
						{
							limit = torque;
						}
					}
					else
					{
						limit = 0.0f;
					}
				}
				{
					const CarWheel* const wheel = differential->m_pWheelB;
					const float headroom = wheel->m_maxVelocityForAids - wheel->m_velocity;
					if (wheel->m_velocity > 0.0f)
					{
						if (headroom > 0.0f)
						{
							const float totalInertia = wheel->m_inertia + inertia;
							const float torque = headroom * totalInertia / dt;
							if (torque < limit)
							{
								limit = torque;
							}
						}
						else
						{
							limit = 0.0f;
						}
					}
					else if (headroom < 0.0f)
					{
						const float totalInertia = wheel->m_inertia + inertia;
						const float torque = fabsf(headroom * totalInertia / dt);
						if (torque < limit)
						{
							limit = torque;
						}
					}
					else
					{
						limit = 0.0f;
					}
				}
			}
		}
	}
	return limit;
}
