#include "SlCameraCarSubject.h"
#include "SlCameraSubject.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "SlPhysics/Common/Car/SlCarSetup.h"
#include "SlPhysics/Common/Car/SlCarControls.h"
#include "SlPhysics/Common/Shared/CarPowerslide.h"
#include "SlPhysics/Common/Shared/CarArcadeDrift.h"
#include "SlPhysics/Common/Car/SlCarInAir.h"
#include "SlPhysics/Common/Car/CarDriveLine.h"
#include "SlPhysics/Common/Car/CarGearbox.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include <math.h>

SlCameraCarSubject::SlCameraCarSubject(CarPhysics& physics)
{
	m_pPhysics = &physics;
}

// Destroying the subject lets go of the vehicle.
SlCameraCarSubject::~SlCameraCarSubject()
{
	m_pPhysics = 0;
}

// The subject follows the car: its matrix with the side and up axes re-orthonormalised, the extent
// of its collision box, its velocity change, the air time once off the ground, the brake while in
// neutral, the up axis against the applied gravity, the slide or drift angle (its size as the
// "no acceleration" amount, and the steering scaled by it against 50 degrees), sliding while a
// drift is being entered or the car powerslides, the engine's revs between its limits, the
// largest impulse taken into the car's frame, the boost (throttle less any brake) and the roll.
void SlCameraCarSubject::Update(float)
{
	using namespace SlSimdMath;
	CopyMatrix(m_transform, m_pPhysics->m_worldTransform);
	Normalise3(SlVec(m_transform.row[0])).Store(m_transform.row[0]);
	Normalise3(SlVec(m_transform.row[1])).Store(m_transform.row[1]);
	Cross3(SlVec(m_transform.row[0]), SlVec(m_transform.row[1])).Store(m_transform.row[2]);
	Cross3(SlVec(m_transform.row[2]), SlVec(m_transform.row[0])).Store(m_transform.row[1]);
	(SlVec(m_pPhysics->m_pSetup->m_general.m_mVCollisionMax) - SlVec(m_pPhysics->m_pSetup->m_general.m_mVCollisionMin)).Store(m_size);
	m_velocity = m_pPhysics->m_velocityChange;
	m_airTime = 0.0f < m_pPhysics->m_pInAir->m_groundTimer ? 0.0f : m_pPhysics->m_pInAir->m_airTime;
	const float inNeutral = m_pPhysics->m_pDriveLine->m_pGearbox->m_gear == 0 ? 1.0f : 0.0f;
	m_brake = m_pPhysics->m_pControls->m_brakeAxis * inNeutral;
	(SlVec(m_pPhysics->m_appliedGravity) * SlVec(g_SlVector4_NegativeOne)).Store(m_up);
	Normalise3(SlVec(m_up)).Store(m_up);
	m_slipAngle = 0.0f;
	m_drifting = 0;
	float angle = 0.0f;
	if (0.0f < m_pPhysics->m_pPowerslide->m_slideAmount)
	{
		m_slipAngle = fabsf(m_pPhysics->m_slipAngle);
		angle = m_pPhysics->m_slipAngle;
	}
	else if (m_pPhysics->m_pArcadeDrift->m_state >= CarDriftState_Entering && m_pPhysics->m_pArcadeDrift->m_state <= CarDriftState_Ending)
	{
		m_drifting = 1;
		m_slipAngle = fabsf(m_pPhysics->m_pArcadeDrift->m_driftAngle);
		angle = m_pPhysics->m_pArcadeDrift->m_driftAngle;
	}
	float steer;
	if (angle != 0.0f)
	{
		const double ratio = angle / 0.87266463f;
		float scale;
		if (angle < 0.0f)
		{
			scale = static_cast<float>(ratio < -1.0f ? -1.0f : (ratio > 0.0f ? 0.0f : ratio));
		}
		else
		{
			scale = static_cast<float>(ratio < 0.0f ? 0.0f : (ratio > 1.0f ? 1.0f : ratio));
		}
		steer = fabsf(m_pPhysics->m_pControls->m_steerAxis) * scale;
	}
	else
	{
		steer = m_pPhysics->m_pControls->m_steerAxis;
	}
	m_steer = steer;
	const CarArcadeDrift* const drift = m_pPhysics->m_pArcadeDrift;
	m_sliding = (drift->m_state >= CarDriftState_Entering && drift->m_state <= CarDriftState_Ending && drift->m_driftPhase == 0) || 0.0f < m_pPhysics->m_pPowerslide->m_slideAmount;
	const CarEngine* const engine = m_pPhysics->m_pDriveLine->m_pEngine;
	const float maxRevs = engine->m_maxRotations * kRadPerSecToRpm;
	const float minRevs = engine->m_minRotations * kRadPerSecToRpm;
	if (0.0f < maxRevs - minRevs)
	{
		const float revs = engine->m_velocity * kRadPerSecToRpm;
		m_revFraction = (revs - minRevs) / (maxRevs - minRevs);
		m_revFraction = m_revFraction < 0.0f ? 0.0f : (m_revFraction > 1.0f ? 1.0f : m_revFraction);
	}
	m_impulse = m_pPhysics->m_maxImpulse;
	(SlVec::Splat(m_pPhysics->m_inverseMass) * SlVec(m_impulse)).Store(m_impulse);
	m_sideHit = 0.0f;
	InverseRotate(SlVec(m_impulse), m_transform).Store(m_impulse);
	m_boostShake = m_pPhysics->m_pControls->m_boost;
	m_pCollisionObject = m_pPhysics;
	if (m_brake == 0.0f)
	{
		const CarControls* const controls = m_pPhysics->m_pControls;
		m_boostAmount = controls->m_throttleAssist < controls->m_throttleAxis ? controls->m_throttleAxis : controls->m_throttleAssist;
		float brake = m_pPhysics->m_pControls->m_brakeAxis;
		if (0.0f < m_pPhysics->m_pPowerslide->m_slideAmount ||
			(m_pPhysics->m_pArcadeDrift->m_state >= CarDriftState_Entering && m_pPhysics->m_pArcadeDrift->m_state <= CarDriftState_Ending))
		{
			brake = 0.0f;
		}
		m_boostAmount = m_boostAmount - brake;
	}
	else
	{
		m_boostAmount = 0.0f;
	}
	m_slopeAngle = m_pPhysics->m_rollAngle;
}
