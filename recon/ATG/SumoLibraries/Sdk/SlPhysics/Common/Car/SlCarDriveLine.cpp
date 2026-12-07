// The drive line: an engine, a gearbox, the two axle differentials and the centre differential
// (made in one block from the physics allocator, CarDriveLineComponents, a descriptive name: the
// original's constructor builds the same parts at the same offsets). The clutch is the player's clutch
// or the automatic one (the engine below its auto clutch revs, the throttle lifted, or a gear
// change); a slipping clutch drags the engine and the gearbox towards each other. The traction
// control lowers the throttle so that no driven wheel passes its aid speed.
#include "CarDriveDifferential.h"
#include "CarDriveLine.h"
#include "CarDriveLineComponents.h"
#include "SlPhysics/Common/Car/SlCarSetup.h"
#include "CarEngine.h"
#include "CarGearbox.h"
#include "SlMemory/Common/SlMemory.h"

#include "SlPhysics/Common/Shared/SlPhysicsArray.h"

#include <math.h>
#include "SlMaths/Common/SlMathsConstants.h"

CarDriveLineComponents::CarDriveLineComponents()
	: m_frontDifferential(0), m_rearDifferential(1)
{
}

// the block's parts emptied and its memory given back
void CarDriveLine_DeleteComponents(CarDriveLineComponents* components)
{
	if (components != 0)
	{
		components->~CarDriveLineComponents();
		SlPhysicsAllocator::ms_pFreeFunc(components);
	}
}

CarDriveLine::CarDriveLine()
{
	CarDriveLineComponents* const components = SlPhysicsAllocator::Construct<CarDriveLineComponents>();
	m_pComponents = components;
	m_pEngine = &components->m_engine;
	m_pGearbox = &components->m_gearbox;
	m_pDifferential = &components->m_centreDifferential;
	m_automatic = 1;
	m_tractionControl = 1;
	m_wheelAids = 1;
	m_drivingAid = 1;
	m_pFrontDifferential = &components->m_frontDifferential;
	m_pRearDifferential = &components->m_rearDifferential;
}

CarDriveLine::~CarDriveLine()
{
	CarDriveLine_DeleteComponents(m_pComponents);
	m_pSetup = 0;
}

void CarDriveLine::CalcForces(float dt)
{
	CalcEngineAutoClutch();
	m_tractionLimited = 0;
	m_wheelFlagged = 0;
	if (m_pGearbox->m_clutchAmount > 0.0f && m_clutchSlip == 0.0f)
	{
		m_pEngine->m_throttle = 0.0f;
	}
	const float clutch = m_autoClutch > m_clutchSlip ? m_autoClutch : m_clutchSlip;
	m_clutch = clutch;
	const float inertia = (1.0f - clutch) * CalcEffectiveInertia();
	if (clutch == 1.0f)
	{
		m_pGearbox->m_maxRotations = kUnlimited;
		m_pGearbox->m_minRotations = -kUnlimited;
		m_pDifferential->UpdateMinRotations(-kUnlimited);
		m_pDifferential->UpdateMaxRotations(kUnlimited);
	}
	else if (m_pGearbox->m_ratio < 0.0f)
	{
		m_pGearbox->m_maxRotations = kUnlimited;
		m_pGearbox->m_minRotations = m_pEngine->m_maxRotations / m_pGearbox->m_ratio;
		m_pDifferential->UpdateMinRotations(m_pGearbox->m_minRotations);
		m_pDifferential->UpdateMaxRotations(kUnlimited);
	}
	else
	{
		CarGearbox* const gearbox = m_pGearbox;
		gearbox->m_maxRotations = m_pEngine->m_maxRotations / gearbox->m_ratio;
		m_pGearbox->m_minRotations = -kUnlimited;
		m_pDifferential->UpdateMinRotations(-kUnlimited);
		m_pDifferential->UpdateMaxRotations(m_pGearbox->m_maxRotations);
	}
	CarEngine* const engine = m_pEngine;
	const float ratio = engine->m_ratio * m_pGearbox->m_ratio * m_pDifferential->m_ratio;
	if (m_tractionControl != 0 && ratio != 0.0f && fabsf(m_pDifferential->m_velocity) > 10.0f)
	{
		const float torque = m_pDifferential->GetMaxEngineTorqueForTCS(dt, inertia);
		const float throttle = engine->GetThrottleForTorque(torque / fabsf(ratio));
		if (engine->m_throttle > throttle)
		{
			engine->m_throttle = throttle;
			m_tractionLimited = 1;
		}
	}
	engine->CalcCurrentTorques(dt);
	const CarGearbox* const gearbox = m_pGearbox;
	const float engaged = 1.0f - m_clutch;
	m_driveTorque = engaged * m_pEngine->m_torque * ratio;
	m_clutchTorque = 0.0f;
	if (gearbox->m_gear == -1)
	{
		m_driveTorque = 0.0f;
	}
	else if (m_clutch > 0.01f)
	{
		const float sign = gearbox->m_ratio < 0.0f ? -1.0f : 1.0f;
		m_clutchTorque = (m_pEngine->m_velocity * sign - gearbox->m_velocity * gearbox->m_ratio) * inertia;
	}
	m_pDifferential->CalcForces(m_driveTorque + m_clutchTorque, inertia, engaged);
}

// after the wheels moved: the differentials follow them, the gearbox the centre differential, and
// the engine is pulled towards the gearbox's speed through the clutch
void CarDriveLine::PostWheelIntegration(float dt, float inverseDt, float speed)
{
	m_pDifferential->ApplyDifferential();
	m_pDifferential->LockVelocityToWheels();
	CarGearbox* const gearbox = m_pGearbox;
	gearbox->m_velocity = m_pDifferential->m_ratio * m_pDifferential->m_velocity;
	gearbox->m_velocity = gearbox->ClampRotations(gearbox->m_velocity);
	if (m_clutch == 1.0f || m_pGearbox->m_gear == -1)
	{
		CarEngine* const engine = m_pEngine;
		engine->m_acceleration = engine->m_torque * engine->m_inverseInertia;
	}
	else
	{
		CarEngine* const engine = m_pEngine;
		const float target = m_pGearbox->m_ratio * m_pGearbox->m_velocity;
		if (m_clutch == 0.0f)
		{
			engine->m_acceleration = (target - engine->m_velocity) * inverseDt;
		}
		else
		{
			const float acceleration = (target - engine->m_velocity) * inverseDt;
			engine->m_acceleration = (1.0f - m_clutch) * acceleration;
		}
	}
	m_pEngine->Integrate(dt);
	if (m_automatic != 0)
	{
		m_pGearbox->CalcAutomaticGears(speed, m_pDifferential->m_velocity, m_pDifferential->m_ratio);
	}
	m_pGearbox->Integrate(dt);
}

// the inertia of the engine, gearbox and centre differential at the axles
float CarDriveLine::CalcEffectiveInertia()
{
	float ratio = m_pDifferential->m_ratio;
	float inertia = m_pDifferential->m_inertia * ratio * ratio;
	ratio *= m_pGearbox->m_ratio;
	inertia += m_pGearbox->m_inertia * ratio * ratio;
	ratio *= m_pEngine->m_ratio;
	inertia += m_pEngine->m_inertia * ratio * ratio;
	return inertia;
}

void CarDriveLine::LockSystemToWheels()
{
	m_pGearbox->m_maxRotations = kUnlimited;
	m_pGearbox->m_minRotations = -kUnlimited;
	m_pDifferential->UpdateMinRotations(-kUnlimited);
	m_pDifferential->UpdateMaxRotations(kUnlimited);
	m_pDifferential->LockVelocityToWheels();
	const float speed = m_pDifferential->m_ratio * m_pDifferential->m_velocity;
	CarGearbox* const gearbox = m_pGearbox;
	gearbox->SetGear(static_cast<int>(gearbox->GetBestGear(speed)));
	gearbox->m_velocity = speed;
	gearbox->m_velocity = gearbox->ClampRotations(gearbox->m_velocity);
	gearbox->m_clutchAmount = 0.0f;
	CarEngine* const engine = m_pEngine;
	engine->m_velocity = m_pGearbox->m_ratio * m_pGearbox->m_velocity;
	engine->m_velocity = engine->ClampRotations(engine->m_velocity);
	m_clutchSlip = 0.0f;
}

// the automatic clutch: lifted with the throttle while the engine and the gearbox are both below
// the auto clutch revs, and at least the gear change's clutch
void CarDriveLine::CalcEngineAutoClutch()
{
	m_autoClutch = 0.0f;
	if (m_pEngine->m_velocity * kRadPerSecToRpm < m_pSetup->m_mFEngineAutoClutchRPM &&
		m_pGearbox->m_velocity * kRadPerSecToRpm * m_pGearbox->m_ratio < m_pSetup->m_mFEngineAutoClutchRPM)
	{
		m_autoClutch = 1.0f - m_pEngine->m_throttle;
	}
	m_autoClutch = m_pGearbox->m_clutchAmount > m_autoClutch ? m_pGearbox->m_clutchAmount : m_autoClutch;
}
