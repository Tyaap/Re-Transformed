// Guessed: the names of m_driftTime and the BoatDriftState values.
#include "SlPhysics/Common/Boat/SlBoatBuoyancy.h"
#include "SlPhysics/Common/Boat/SlBoatWaterTest.h"
#include "BoatDrift.h"
#include "SlPhysics/Common/Boat/SlBoatSetup.h"
#include "SlBoatPhysics.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlAeroplane.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include <math.h>
#include <xmmintrin.h>
#include "SeCore/Common/SeTickRate.h"

// in a drift on the water: entering, sliding or ending it
int BoatDrift::IsDrifting() const
{
	return m_state != BoatDriftState_None && m_state != BoatDriftState_WaitingForWater;
}

BoatDrift::BoatDrift(BoatPhysics* boat)
{
	m_pBoat = boat;
	m_totalDriftTime = 0.0f;
	m_pSetup = 0;
	m_driftTime = 0.0f;
	m_state = BoatDriftState_None;
	m_queuedDirection = 0.0f;
	m_driftReleased = 1;
	m_driftDirection = 0.0f;
	m_isDrifting = 0;
	m_yawRate = 0.0f;
	m_chainCount = 0;
	m_slideAngle = 0.0f;
	m_lastCorrection = 0.0f;
	m_driftInput = 0.0f;
	m_steerInput = 0.0f;
	m_throttleInput = 0.0f;
	m_speedMph = 0.0f;
	m_up = g_SlVector4_YAxis;
	m_flow = g_SlVector4_Zero;
}

// ends a drift that is in progress, keeping the reason
void BoatDrift::ForceEndDrift(unsigned int reason)
{
	if (m_state != BoatDriftState_None && m_state != BoatDriftState_Ending)
	{
		m_driftTime = 0.0f;
		m_state = BoatDriftState_Ending;
		m_exitReason = reason;
	}
}

// back to no drift: the state, the drift times and the other drift members
void BoatDrift::InternalReset()
{
	m_state = BoatDriftState_None;
	m_slideAngle = 0.0f;
	m_driftTime = 0.0f;
	m_yawRate = 0.0f;
	m_driftReleased = 1;
	m_lastCorrection = 0.0f;
	m_isDrifting = 0;
	m_totalDriftTime = 0.0f;
	m_chainCount = 0;
	m_queuedDirection = 0.0f;
	m_driftDirection = 0.0f;
}

void BoatDrift::Reset()
{
	SlArcadeDriftBase::InternalReset();
	InternalReset();
}

// The water's plane under the boat: the frame the drift works in, and the boat's velocity over it.
// The water's own numbers stay from the last time there was water.
void BoatDrift::CalcForcesPreUpdate()
{
	using namespace SlSimdMath;
	BoatPhysics* const boat = m_pBoat;
	if (boat->m_waterSurface.m_found != 0)
	{
		m_up = boat->m_waterSurface.m_normal;
		m_flow = boat->m_waterSurface.m_flow;
	}
	const SlVec side(boat->m_shapeTransform.row[0]);
	Normalise3(Cross3(side, SlVec(m_up))).Store(m_forward);
	Normalise3(Cross3(SlVec(m_up), SlVec(m_forward))).Store(m_right);
	Normalise3(Cross3(SlVec(m_right), SlVec(m_up))).Store(m_forward);
	(SlVec(boat->m_velocity.m_linear) - SlVec(m_flow)).Store(m_velocityOnWater);
	if (boat->m_upsideDown != 0)
	{
		ForceEndDrift(2);
	}
}

// All of it has to hold: not already sliding, the button pressed anew (or a direction waiting), the
// button and the throttle held, the stick to one side (or a direction waiting), enough speed.
int BoatDrift::GetCanStartDrift()
{
	return m_state != BoatDriftState_Sliding
		&& (m_driftReleased != 0 || m_queuedDirection != 0.0f)
		&& 0.05f < m_driftInput
		&& 0.05f < m_throttleInput
		&& (0.1f <= fabsf(m_steerInput) || m_queuedDirection != 0.0f)
		&& m_pSetup->m_mFMinSpeedForDriftMph < m_speedMph;
}

// While the drift is held the water drags the boat sideways as hard as it holds it back. The rates
// follow the stick.
void BoatDrift::CalcForcesIsDrifting(float dt)
{
	using namespace SlSimdMath;
	const float along = Dot3(SlVec(m_up), SlVec(m_velocityOnWater)).X();
	(SlVec(m_velocityOnWater) - SlVec(m_up) * along).Store(m_planeVelocity);
	if (m_state == BoatDriftState_Entering || m_state == BoatDriftState_Sliding)
	{
		BoatPhysics* const boat = m_pBoat;
		const SlVec direction = Normalise3(SlVec(m_planeVelocity));
		const float drag = Sqrt(LengthSq3(SlVec(boat->m_pBuoyancy->m_longForce))).X();
		if (boat->IsDynamic())
		{
			(direction * drag * SlVec(g_SlVector4_NegativeOne) + SlVec(boat->m_force)).Store(boat->m_force);
		}
	}
	float stick;
	if (!(m_driftDirection < 0.0f))
	{
		stick = (m_steerInput + 1.0f) * 0.5f;
	}
	else
	{
		stick = -(1.0f - (m_steerInput + 1.0f) * 0.5f);
	}
	float extra = 0.0f;
	if (m_playerControlled != 0)
	{
		extra = m_extraRate.Update(m_pSetup->m_extraRate, stick, dt, m_pBoat->m_speed);
		const float sign = m_driftDirection < 0.0f ? -1.0f : 1.0f;
		extra = sign * extra;
	}
	m_stickRate.Update(m_pSetup->m_stickRate, extra + stick, m_driftDirection, dt);
}

// A step of the drift's state.
void BoatDrift::CalcForces(float dt)
{
	using namespace SlSimdMath;
	if (m_pSetup->m_mBAllowDrifting == 0)
	{
		return;
	}
	CalcForcesPreUpdate();
	BoatPhysics* boat = m_pBoat;
	const BoatDriftState entryState = m_state;
	int released = m_driftReleased;
	m_speedMph = boat->m_speed * kMetresPerSecondToMph;
	m_driftInput = boat->m_pControls->m_drift;
	m_throttleInput = boat->m_pControls->m_throttle;
	m_steerInput = boat->m_pControls->m_steer;
	const float queued = m_queuedDirection;
	bool started = false;
	if (entryState == BoatDriftState_WaitingForWater)
	{
		if (boat->m_pBuoyancy->m_submergedRatio > 0.0f)
		{
			m_state = BoatDriftState_Entering;
			released = 1;
		}
	}
	else if (entryState != BoatDriftState_Entering && GetCanStartDrift())
	{
		if (entryState == BoatDriftState_None)
		{
			Reset();
			boat = m_pBoat;
			if (!(boat->m_pBuoyancy->m_submergedRatio > 0.0f) && m_queuedDirection == 0.0f)
			{
				// in the air: wait for the water unless the setup lets it start there
				m_state = m_pSetup->m_mBAllowStartMidAir != 0 ? BoatDriftState_Entering : BoatDriftState_WaitingForWater;
				m_driftReleased = 0;
				m_queuedDirection = queued != 0.0f ? queued : m_steerInput;
				m_driftTime = 0.0f;
				started = true;
			}
		}
		else
		{
			++m_chainCount;
		}
		if (!started)
		{
			m_driftTime = 0.0f;
			m_state = BoatDriftState_Entering;
			m_driftReleased = 0;
		}
	}
	if (m_speedMph < m_pSetup->m_mFMinSpeedForDriftMph)
	{
		ForceEndDrift(1);
	}
	if (m_driftInput < 0.05f)
	{
		m_driftReleased = 1;
		ForceEndDrift(0);
	}
	const BoatDriftState state = m_state;
	if (state == BoatDriftState_None || state == BoatDriftState_WaitingForWater)
	{
		m_yawRate = Dot3(SlVec(boat->m_velocity.m_angular), SlVec(m_up)).X();
	}
	else
	{
		if (state == BoatDriftState_Entering)
		{
			if (m_driftTime == 0.0f)
			{
				if (released != 0)
				{
					m_driftDirection = m_steerInput < 0.0f ? -1.0f : 1.0f;
					if (queued != 0.0f)
					{
						m_driftDirection = queued < 0.0f ? -1.0f : 1.0f;
					}
				}
				m_yawRate = Dot3(SlVec(boat->m_velocity.m_angular), SlVec(m_up)).X();
			}
			else if (m_pSetup->m_mFEnterTimer <= m_driftTime)
			{
				m_state = BoatDriftState_Sliding;
			}
		}
		else if (state == BoatDriftState_Ending)
		{
			const float exitAngle = m_pSetup->m_mFExitAngleDegs * kDegreesToRadians;
			if (fabsf(boat->m_slipAngle) < exitAngle + exitAngle)
			{
				const int keepReleased = m_driftReleased;
				Reset();
				m_driftReleased = keepReleased;
			}
		}
		m_driftTime = dt + m_driftTime;
		CalcForcesIsDrifting(dt);
	}
	const BoatDriftState after = m_state;
	m_isDrifting = (after < BoatDriftState_Entering || after > BoatDriftState_Ending || m_driftReleased != 0) ? 0 : 1;
	if (after != BoatDriftState_WaitingForWater)
	{
		m_queuedDirection = 0.0f;
	}
	if (after != BoatDriftState_None && after != BoatDriftState_WaitingForWater)
	{
		m_totalDriftTime = dt + m_totalDriftTime;
		return;
	}
	m_totalDriftTime = 0.0f;
	m_extraRate.DecTimer(dt, m_pBoat->m_speed);
}

// The slide angle to hold: in the drift it follows the stick rate between the setup's two angles,
// out of it the exit angle by the stick.
void BoatDrift::CalculateMaintainSlideAngle()
{
	if (m_state == BoatDriftState_Entering || m_state == BoatDriftState_Sliding)
	{
		const float rate = fabsf(m_stickRate.m_rate);
		const float degrees = (1.0f - rate) * m_pSetup->m_mFMinAngleDegs + m_pSetup->m_mFMaxAngleDegs * rate;
		m_slideAngle = kDegreesToRadians * degrees;
		return;
	}
	float steer = m_steerInput;
	if (!(m_driftDirection > 0.0f))
	{
		steer = -steer;
	}
	const float exitAngle = kDegreesToRadians * m_pSetup->m_mFExitAngleDegs;
	m_slideAngle = steer * exitAngle;
}

// The drift steers the velocity: the boat's velocity relative to the water splits into its part
// along the water's normal and its part on the water. The yaw rate springs towards the slide angle,
// and the part on the water turns about the normal, aimed along the plane velocity.
void BoatDrift::UpdateVelocity(float dt)
{
	using namespace SlSimdMath;
	if (m_state == BoatDriftState_None || m_state == BoatDriftState_WaitingForWater)
	{
		return;
	}
	const SlVec relative = SlVec(m_pBoat->m_velocity.m_linear) - SlVec(m_flow);
	const SlVec alongUp = Dot3Splat(relative, SlVec(m_up));
	relative.Store(m_velocityOnWater);
	const SlVec onWater = relative - alongUp * SlVec(m_up);
	const SlVec onWaterSq = LengthSq3(onWater);
	const SlVec onWaterInverse = InvLength(onWaterSq);
	float speed = (onWaterSq * onWaterInverse).X();
	if (Dot3(onWater * SplatX(onWaterInverse), SlVec(m_forward)).X() < 0.0f)
	{
		speed = -speed;
	}
	const SlVec planeVelocity(m_planeVelocity);
	const SlVec direction = planeVelocity * SplatX(InvLength(LengthSq3(planeVelocity)));
	float cosine = Dot3(direction, SlVec(m_forward)).X();
	if (cosine < -1.0f)
	{
		cosine = -1.0f;
	}
	else if (cosine > 1.0f)
	{
		cosine = 1.0f;
	}
	float angle = acos(cosine);
	if (Dot3(direction, SlVec(m_right)).X() < 0.0f)
	{
		angle = -angle;
	}
	CalculateMaintainSlideAngle();

	const BoatDriftSetup* const setup = m_pSetup;
	const float slowRate = setup->m_mFRotationMinAngleDegsPs;
	float rate = (1.0f - m_throttleInput) * setup->m_mFRotationNoThrottleExtraAngleDegsPs + setup->m_mFRotationMaxAngleDegsPs;
	const float stickSign = m_stickRate.m_rate < 0.0f ? -1.0f : 1.0f;
	const float blend = pow(fabs(m_stickRate.m_rate), setup->m_mFRotationAnglePower) * stickSign;
	rate = slowRate * (1.0f - blend) + rate * blend;
	BoatPhysics* boat = m_pBoat;
	if (boat->m_pBuoyancy->m_submergedRatio <= 0.0f)
	{
		rate = setup->m_mFInAirControl * rate;
	}
	if (m_state == BoatDriftState_Entering)
	{
		float entered = 1.0f;
		if (setup->m_mFEnterTimer > 0.0f)
		{
			entered = m_driftTime / setup->m_mFEnterTimer;
		}
		rate = pow(entered, setup->m_mFEnterPower) * rate;
	}
	if (boat->m_slipAngle * m_driftDirection > 0.0)
	{
		rate = 0.0f;
	}
	const float radians = static_cast<float>(rate * static_cast<double>(kDegreesToRadians));
	float directionSq = LengthSq3(direction).X();
	if (directionSq < -1.0f)
	{
		directionSq = -1.0f;
	}
	else if (directionSq > 1.0f)
	{
		directionSq = 1.0f;
	}
	const float shortfall = m_slideAngle - fabs(angle);
	// not in the original, which divided by dt: the direction is a unit vector, so the angle is only what rounding leaves of
	// its length (up to 0.001), and by a shorter step it turned the boat more. In 1/60 s at any rate, as the original's step
	const float kTurnsPerSecond = 60.0f;
	const float turnRate = acos(directionSq) * kTurnsPerSecond;
	const float correction = turnRate + shortfall + fabs(radians);
	m_lastCorrection = correction;

	float strength = setup->m_mFSpringStrengthDefault;
	float dampening = setup->m_mFSpringDampeningDefault;
	if (m_state == BoatDriftState_Entering)
	{
		strength = setup->m_mFSpringStrengthEnter;
		dampening = setup->m_mFSpringDampeningEnter;
	}
	else if (m_state == BoatDriftState_Ending)
	{
		strength = setup->m_mFSpringStrengthExit;
		dampening = setup->m_mFSpringDampeningExit;
	}
	const float driftSign = m_driftDirection < 0.0f ? -1.0f : 1.0f;
	const float error = -(-driftSign * m_slideAngle - angle);
	// (the original's spring a step, "rate += error * strength; rate -= rate * dampening", by the time)
	m_yawRate = SeTickRate::DampedPush(m_yawRate, error * strength, dampening, dt);
	float yawRate = m_yawRate;
	if (yawRate < -(2.0f * kTwoPi))
	{
		yawRate = -(2.0f * kTwoPi);
	}
	else if (yawRate > 2.0f * kTwoPi)
	{
		yawRate = 2.0f * kTwoPi;
	}
	m_yawRate = yawRate;

	const SlVec up(m_up);
	const SlVec angular(boat->m_velocity.m_angular);
	const float signedCorrection = (m_driftDirection < 0.0f ? -1.0f : 1.0f) * correction;
	const float spin = yawRate + signedCorrection;
	boat->SetAngularVelocity(SlVector4(spin * up + (angular - Dot3Splat(angular, up) * up)));

	const SlVec aimed = direction * speed;
	const float half = radians * dt * 0.5f;
	const float halfCos = cos(half);
	const float halfSin = sin(half);
	float rotation[4];
	rotation[0] = halfSin * m_up.X();
	rotation[1] = halfSin * m_up.Y();
	rotation[2] = halfSin * m_up.Z();
	rotation[3] = halfCos;
	SlVector4 row0;
	SlVector4 row1;
	SlVector4 row2;
	QuaternionToRows(rotation, row0, row1, row2);
	boat = m_pBoat;
	boat->SetLinearVelocity(SlVector4(SplatY(aimed) * SlVec(row1) + SplatX(aimed) * SlVec(row0) + SplatZ(aimed) * SlVec(row2)
		+ alongUp * SlVec(m_up) + SlVec(m_flow)));
}
