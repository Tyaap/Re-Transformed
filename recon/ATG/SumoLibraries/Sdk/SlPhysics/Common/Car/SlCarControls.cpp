// The controls move each axis towards its target at the setup's speeds (the rates are the inverse
// speeds): the pedals (throttle, brake, clutch and reverse; reverse only while the throttle is at
// most 0.1) at the pedal speed, the handbrake at the handbrake speed and the steering at the steer
// speed, or the restore speed while it returns towards the centre. The steering target is shaped
// by the platform's analog gradient curve (or a power, by the steer mode) when that flag is set,
// and the steering scaled down with the speed (the setup's maximum steer at speed) unless that is
// turned off. Flag 1 (the flags or the one-step flags, cleared each step) takes the targets at once.
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/Car/SlCarSetup.h"
#include "SlPhysics/Common/Car/SlCarControls.h"
#include "SlPhysics/Common/Car/CarControlsUpdateParams.h"
#include "SlPhysics/Common/Shared/ePlatformControlType.h"

#include <math.h>

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"

// the rates: the inverse of the setup's speeds
CarControls::~CarControls()
{
	m_pSetup = 0;
}

void CarControls::UpdateSetup()
{
	const CarControlSetup* const setup = m_pSetup;
	m_handbrakeRate = fabsf(1.0f / setup->m_mFHandbrakeSpeed);
	m_restoreSteerRate = fabsf(1.0f / setup->m_mFRestoreSteerSpeed);
	m_steerRate = fabsf(1.0f / setup->m_mFSteerSpeed);
	m_pedalRate = fabsf(1.0f / setup->m_mFPedalSpeed);
}

void CarControls::UpdateControls(float dt, const CarControlsUpdateParams& params, ::ePlatformControlType controlType)
{
	m_steerScale = 1.0f;
	const unsigned int flags = m_flags | m_stepFlags;
	m_stepFlags = 0;
	if ((flags & 1) != 0)
	{
		m_steerAxis = m_steer;
		m_steerAxis = (m_steerAxis < -1.0f ? -1.0f : (m_steerAxis > 1.0f ? 1.0f : m_steerAxis));
		m_throttleAxis = m_throttleTarget;
		m_throttleAxis = (m_throttleAxis < 0.0f ? 0.0f : (m_throttleAxis > 1.0f ? 1.0f : m_throttleAxis));
		m_brakeAxis = m_brakeTarget;
		m_brakeAxis = (m_brakeAxis < 0.0f ? 0.0f : (m_brakeAxis > 1.0f ? 1.0f : m_brakeAxis));
		m_clutchAxis = m_clutch;
		m_clutchAxis = (m_clutchAxis < 0.0f ? 0.0f : (m_clutchAxis > 1.0f ? 1.0f : m_clutchAxis));
		m_reverseAxis = m_reverse;
		m_reverseAxis = (m_reverseAxis < 0.0f ? 0.0f : (m_reverseAxis > 1.0f ? 1.0f : m_reverseAxis));
	}
	else
	{
		if ((flags & 2) == 0)
		{
			m_steerScale = m_pSetup->m_maxSteerAtSpeed.GetValue(params.m_speedMph);
		}
		float steer = m_steer;
		if ((flags & 8) != 0)
		{
			const float sign = steer < 0.0f ? -1.0f : 1.0f;
			if (m_steerMode != 0)
			{
				steer = powf(fabsf(steer), m_pSetup->m_mFCarTiltControlPower) * sign;
			}
			else
			{
				steer = m_pSetup->m_analogGradientCurves[controlType].GetValue(fabsf(steer)) * sign;
			}
		}
		float steerStep;
		if (m_smoothedSteer > 0.0f && steer < m_smoothedSteer)
		{
			// returning towards the centre (not past it)
			if (!(steer > 0.0f))
			{
				steer = 0.0f;
			}
			steerStep = m_restoreSteerRate * dt;
		}
		else if (m_smoothedSteer < 0.0f && steer > m_smoothedSteer)
		{
			steer = steer > 0.0f ? 0.0f : steer;
			steerStep = m_restoreSteerRate * dt;
		}
		else
		{
			steerStep = m_steerRate * dt;
		}
		SlMoveTowards(&m_smoothedSteer, steer, steerStep);
		m_steerAxis = m_steerScale * m_smoothedSteer;
		m_steerAxis = (m_steerAxis < -1.0f ? -1.0f : (m_steerAxis > 1.0f ? 1.0f : m_steerAxis));
		SlMoveTowards(&m_throttleAxis, m_throttleTarget, m_pedalRate * dt);
		m_throttleAxis = (m_throttleAxis < 0.0f ? 0.0f : (m_throttleAxis > 1.0f ? 1.0f : m_throttleAxis));
		SlMoveTowards(&m_brakeAxis, m_brakeTarget, m_pedalRate * dt);
		m_brakeAxis = (m_brakeAxis < 0.0f ? 0.0f : (m_brakeAxis > 1.0f ? 1.0f : m_brakeAxis));
		SlMoveTowards(&m_clutchAxis, m_clutch, m_pedalRate * dt);
		m_clutchAxis = (m_clutchAxis < 0.0f ? 0.0f : (m_clutchAxis > 1.0f ? 1.0f : m_clutchAxis));
		const float reverse = m_throttleTarget > 0.1f ? 0.0f : m_reverse;
		SlMoveTowards(&m_reverseAxis, reverse, m_pedalRate * dt);
		m_reverseAxis = (m_reverseAxis < 0.0f ? 0.0f : (m_reverseAxis > 1.0f ? 1.0f : m_reverseAxis));
	}
	SlMoveTowards(&m_handbrakeAxis, m_handbrake, m_handbrakeRate * dt);
	m_handbrakeAxis = (m_handbrakeAxis < 0.0f ? 0.0f : (m_handbrakeAxis > 1.0f ? 1.0f : m_handbrakeAxis));
}
