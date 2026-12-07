// The boat's controls: the throttle, pitch and brake axes (-1 to 1) and the boost (0 to 1) move towards
// their inputs at the setup's speeds. The steer input is shaped by the control power of the platform's
// controller (or the tilt power), eased towards (faster when coming back to the middle), then reduced
// with speed by the setup's steer reduction curve, as much as the given reduction asks.
//
// Calling conventions: whole-program optimisation passes the controls in a register; written as
// ordinary members (differs by design).
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/Boat/SlBoatControls.h"
#include "SlPhysics/Common/Boat/BoatControlsSetup.h"
#include "SlPhysics/Common/Shared/ePlatformControlType.h"
#include "BoatControlsSetup.h"
#include <math.h>

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"

void BoatControls::UpdateSetup()
{
	const BoatControlsSetup* const setup = m_pSetup;
	m_boostRate = fabsf(1.0f / setup->m_mFNitroSpeed);
	m_restoreSteerRate = fabsf(1.0f / setup->m_mFRestoreSteerSpeed);
	m_steerRate = fabsf(1.0f / setup->m_mFSteerSpeed);
	m_throttleRate = fabsf(1.0f / setup->m_mFThrottleSpeed);
}

void BoatControls::Update(float dt, float speed, float steerReduction, ::ePlatformControlType controlType)
{
	SlMoveTowards(&m_throttleAxis, m_throttle, dt * m_throttleRate);
	const float throttle = m_throttleAxis;
	m_throttleAxis = throttle < -1.0f ? -1.0f : (throttle > 1.0f ? 1.0f : throttle);

	SlMoveTowards(&m_boost, m_boostActive, m_boostRate * dt);
	const float boost = m_boost;
	m_boost = boost < 0.0f ? 0.0f : (boost > 1.0f ? 1.0f : boost);

	SlMoveTowards(&m_pitchAxis, m_pitch, m_steerRate * dt);
	const float pitch = m_pitchAxis;
	m_pitchAxis = pitch < -1.0f ? -1.0f : (pitch > 1.0f ? 1.0f : pitch);

	SlMoveTowards(&m_brakeAxis, m_brake, dt * m_throttleRate);
	const float brake = m_brakeAxis;
	m_brakeAxis = brake < -1.0f ? -1.0f : (brake > 1.0f ? 1.0f : brake);

	// the steer input shaped by the controller's power
	const float power = m_steerMode != 0 ? m_pSetup->m_mFTiltControlPower : m_pSetup->m_controlMapPower[controlType];
	const float sign = m_steer < 0.0f ? -1.0f : 1.0f;
	const float steer = powf(fabsf(m_steer), power) * sign;

	// eased towards it, faster back towards the middle
	float target = steer;
	float rate = m_steerRate * dt;
	if (m_easedSteer > 0.0f && m_easedSteer > steer)
	{
		target = steer > 0.0f ? steer : 0.0f;
		rate = m_restoreSteerRate * dt;
	}
	else if (m_easedSteer < 0.0f && m_easedSteer < steer)
	{
		target = steer < 0.0f ? steer : 0.0f;
		rate = m_restoreSteerRate * dt;
	}
	SlMoveTowards(&m_easedSteer, target, rate);

	// reduced with speed
	const float reduce = m_pSetup->m_steerReduce.GetSplineValue(speed);
	m_steerReduction = reduce * steerReduction + (1.0f - steerReduction);
	const float axis = m_steerReduction * m_easedSteer;
	m_steerAxis = axis < -1.0f ? -1.0f : (axis > 1.0f ? 1.0f : axis);
}
