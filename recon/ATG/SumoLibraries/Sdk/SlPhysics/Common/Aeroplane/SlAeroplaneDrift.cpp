#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "SlAeroplaneDrift.h"
#include "SlAeroplaneSetup.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include <math.h>

void SlAeroplaneDrift::ForceEndDrift(unsigned int reason)
{
	if (m_state != AeroplaneDriftState_None && m_state != AeroplaneDriftState_Ending)
	{
		m_stateTime = 0.0f;
		m_state = AeroplaneDriftState_Ending;
		m_exitReason = reason;
	}
}

// The drift's tilt: a critically scaled spring towards the angle the turn asks for (between the
// setup's two angles by the stick rate, none outside a drift), further by how far the plane has
// rolled towards a quarter turn.
void SlAeroplaneDrift::UpdateTilt(float dt)
{
	const float rate = fabsf(m_stickRate.m_rate);
	const float angle = m_state != AeroplaneDriftState_None
		? (1.0f - rate) * m_pSetup->m_drift.m_fTiltAngleMinDegs + m_pSetup->m_drift.m_fTiltAngleMaxDegs * rate
		: 0.0f;
	const float rolled = fabsf(static_cast<float>(m_pPlane->m_trackRoll / static_cast<double>(kHalfPi)));
	const float ratio = rolled < 0.0f ? 0.0f : (rolled > 1.0f ? 1.0f : rolled);
	const SlAeroplaneSetup* const setup = m_pSetup;
	const float target = ratio * angle;
	const double pull = (target - m_tilt) * setup->m_drift.m_fTiltSpring;
	const float root = sqrtf(setup->m_drift.m_fTiltSpring);
	const float damping = (root + root) * setup->m_drift.m_fTiltDamping;
	m_tiltSpeed = static_cast<float>(m_tiltSpeed + dt * (pull - damping * m_tiltSpeed));
	m_tilt = m_tiltSpeed * dt + m_tilt;
	m_pitchTrim = m_tilt;
}

SlAeroplaneDrift::SlAeroplaneDrift(SlAeroplane* plane)
{
	m_pPlane = plane;
	m_driftRequest = 0.0f;
	m_pSetup = 0;
	m_driftDirection = 0.0f;
	m_state = AeroplaneDriftState_None;
	m_rollBlend = 0.0f;
	m_released = 1;
	m_exitBlend = 0.0f;
	m_restarts = 0;
	m_stateTime = 0.0f;
	m_drifting = 0;
	m_enterTime = 0.0f;
	m_totalDriftTime = 0.0f;
	m_speedBlend = 1.0f;
	m_pitchTurnScale = 1.0f;
	m_driftSpeed = 0.0f;
	m_driftRate = 0.0f;
	m_driftRoll = 0.0f;
	m_driftInput = 0.0f;
	m_throttle = 0.0f;
	m_stick = 0.0f;
	m_pitchInput = 0.0f;
	m_pitchTrim = 0.0f;
	m_tilt = 0.0f;
	m_tiltSpeed = 0.0f;
	m_driftRollRate = 1.0f;
}

// The roll while drifting; the stick seen in the direction of the drift (plus the extra rate of a player)
// moves the stick rate. Over one the rate counts in full, below it rises by the rudder power, and blends
// the smallest rudder into the biggest; entering the drift scales both.
void SlAeroplaneDrift::InternalCalcDriftForces(float dt)
{
	const SlAeroplaneDriftSetup& setup = m_pSetup->m_drift;
	if (m_state == AeroplaneDriftState_Entering || m_state == AeroplaneDriftState_Drifting)
	{
		m_driftRoll = -m_driftDirection * (setup.m_rollAngleDegs * kDegreesToRadians);
		m_driftRollRate = setup.m_rollRateMul;
	}
	else
	{
		m_driftRoll = 0.0f;
		m_driftRollRate = 1.0f;
	}
	float stick;
	if (!(m_driftDirection < 0.0f))
	{
		stick = (m_stick + 1.0f) * 0.5f;
	}
	else
	{
		stick = -(1.0f - (m_stick + 1.0f) * 0.5f);
	}
	float extra = 0.0f;
	if (m_playerControlled != 0)
	{
		extra = m_extraRate.Update(setup.m_extraRate, stick, dt, m_pPlane->m_speed);
		const float sign = m_driftDirection < 0.0f ? -1.0f : 1.0f;
		extra = sign * extra;
	}
	m_stickRate.Update(setup.m_stickRate, extra + stick, m_driftDirection, dt);
	const float rate = m_stickRate.m_rate;
	m_driftRate = rate;
	const float rateSize = fabsf(rate);
	const float over = rateSize > 1.0f ? rateSize - 1.0f : 0.0f;
	const float blend = powf(rateSize - over, setup.m_rudderPower) + over;
	float smallest = setup.m_minRudder;
	float biggest = (1.0f - m_throttle) * setup.m_noThrottleExtraRudder + setup.m_maxRudder;
	if (m_state == AeroplaneDriftState_Entering)
	{
		const float enter = powf(m_rollBlend, setup.m_enterTurnRatePower);
		smallest = enter * smallest;
		biggest = enter * biggest;
	}
	const float speed = (1.0f - blend) * smallest + blend * biggest;
	const float sign = m_driftDirection < 0.0f ? -1.0f : 1.0f;
	m_driftSpeed = sign * speed;
}

// Back to not drifting, with the drift button counted as released.
void SlAeroplaneDrift::Reset()
{
	InternalReset();
	m_state = AeroplaneDriftState_None;
	m_driftRequest = 0.0f;
	m_released = 1;
	m_driftDirection = 0.0f;
	m_restarts = 0;
	m_rollBlend = 0.0f;
	m_drifting = 0;
	m_exitBlend = 0.0f;
	m_stateTime = 0.0f;
	m_enterTime = 0.0f;
	m_totalDriftTime = 0.0f;
	m_speedBlend = 1.0f;
	m_pitchTurnScale = 1.0f;
	m_driftSpeed = 0.0f;
	m_driftRate = 0.0f;
	m_driftRoll = 0.0f;
	m_driftRollRate = 1.0f;
}

// How far into the entry and the exit the drift is, and what the controls ask for this frame.
void SlAeroplaneDrift::CalculateTelem()
{
	const SlAeroplaneDriftSetup& setup = m_pSetup->m_drift;
	m_rollBlend = m_enterTime / setup.m_enterTime < 0.0f ? 0.0f
		: (m_enterTime / setup.m_enterTime > 1.0f ? 1.0f : m_enterTime / setup.m_enterTime);
	m_exitBlend = m_stateTime / setup.m_exitTime < 0.0f ? 0.0f
		: (m_stateTime / setup.m_exitTime > 1.0f ? 1.0f : m_stateTime / setup.m_exitTime);
	const SlAeroplaneControls& controls = m_pPlane->m_controls;
	m_driftInput = controls.m_drift;
	m_throttle = controls.m_throttle;
	const float stick = controls.m_stickSensitivityX + controls.m_roll;
	m_stick = stick < -1.0f ? -1.0f : (stick > 1.0f ? 1.0f : stick);
	const float pitchInput = controls.m_stickSensitivityY + controls.m_pitch;
	m_pitchInput = pitchInput < -1.0f ? -1.0f : (pitchInput > 1.0f ? 1.0f : pitchInput);
}

// A drift starts with the button and the throttle held and either the stick over or a direction
// asked for; holding the button through a whole drift does not start another.
int SlAeroplaneDrift::GetCanStartDrift() const
{
	if (m_state == AeroplaneDriftState_Drifting || m_released == 0 || !(m_driftInput > 0.05f) || !(m_throttle > 0.05f))
	{
		return 0;
	}
	if (fabsf(m_stick) >= 0.1f)
	{
		return 1;
	}
	return m_driftRequest != 0.0f;
}

void SlAeroplaneDrift::CalcForces(float dt)
{
	if (m_pSetup->m_drift.m_allow == 0)
	{
		return;
	}
	CalculateTelem();
	const float request = m_driftRequest;
	const AeroplaneDriftState previousState = m_state;
	const int wasReleased = m_released;
	if (previousState != AeroplaneDriftState_Entering && GetCanStartDrift() != 0)
	{
		if (previousState == AeroplaneDriftState_None)
		{
			Reset();
		}
		else
		{
			++m_restarts;
		}
		m_released = 0;
		m_enterTime = 0.0f;
		m_state = AeroplaneDriftState_Entering;
	}
	if (m_driftInput < 0.05f)
	{
		m_released = 1;
		ForceEndDrift(0);
	}
	if (m_state != AeroplaneDriftState_None)
	{
		const float pitchRate = m_pSetup->m_drift.m_pitchRateMul;
		switch (m_state)
		{
		case AeroplaneDriftState_Entering:
			if (m_enterTime != 0.0f)
			{
				if (m_pSetup->m_drift.m_enterTime <= m_enterTime)
				{
					m_state = AeroplaneDriftState_Drifting;
				}
			}
			else if (wasReleased != 0)
			{
				m_driftDirection = m_stick < 0.0f ? -1.0f : 1.0f;
				if (request != 0.0f)
				{
					m_driftDirection = request < 0.0f ? -1.0f : 1.0f;
				}
			}
			m_speedBlend = 1.0f - m_rollBlend;
			m_pitchTurnScale = pitchRate * m_rollBlend + (1.0f - m_rollBlend);
			break;
		case AeroplaneDriftState_Drifting:
			m_speedBlend = 0.0f;
			m_pitchTurnScale = pitchRate;
			break;
		case AeroplaneDriftState_Ending:
			m_stateTime += dt;
			if (m_exitBlend >= 1.0f)
			{
				const int released = m_released;
				Reset();
				m_released = released;
			}
			else
			{
				m_speedBlend = 1.0f - m_exitBlend;
				m_pitchTurnScale = (1.0f - m_exitBlend) * pitchRate + m_exitBlend;
			}
			break;
		}
		InternalCalcDriftForces(dt);
		m_enterTime = dt + m_enterTime;
	}
	m_drifting = m_state >= AeroplaneDriftState_Entering && m_state <= AeroplaneDriftState_Ending && m_released == 0;
	m_driftRequest = 0.0f;
	if (m_state != AeroplaneDriftState_None)
	{
		m_totalDriftTime = dt + m_totalDriftTime;
	}
	else
	{
		m_totalDriftTime = 0.0f;
		m_extraRate.DecTimer(dt, m_pPlane->m_speed);
	}
}
