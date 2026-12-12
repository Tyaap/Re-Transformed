// The powerslide: while the car is driven on the ground and the slide may go on (fast enough, and
// started by a forced slide, the brake with the steering, the rear wheels' side speed, or held by
// the timer or the slip angle), the slide time grows. The yaw rate about the up axis (the car's, or
// the track's) is driven by the steering (with the slide or against it, more with the brake, less
// at bigger slip angles) and a self-restoring torque; the speed is kept towards the speed at the
// slide's start, along a direction between the velocity and the car's forward axis by the
// throttle; the side velocity is damped. The configuration is the forced one, else the override,
// else the car's.
#include "SlMemory/Common/SlMemory.h"
#include "SlCarControls.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "SlCarSetup.h"
#include "SlPhysics/Common/Shared/CarPowerslide.h"
#include "SlCarWheel.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlMathUtils.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "SeCore/Common/SeTickRate.h"
#include <math.h>

// the configuration in use: the forced slide's, else the override, else the car's
const CarPowerSlideConfig* CarPowerslide::GetConfig() const
{
	if (m_pForcedConfig != 0)
	{
		return m_pForcedConfig;
	}
	if (m_pOverrideConfig != 0)
	{
		return m_pOverrideConfig;
	}
	return m_pConfig;
}

void CarPowerslide::CalcForces(float dt)
{
	if (m_pConfig->m_mBAllowPowerSlide == 0)
	{
		return;
	}
	if (m_slideStartTimer > 0.0f)
	{
		m_slideStartTimer -= dt;
		if (m_slideStartTimer < 0.0f)
		{
			m_slideStartTimer = 0.0f;
		}
	}
	using namespace SlSimdMath;
	CarPhysics* const car = m_pCar;
	const SlVec up = m_useTrackUp != 0 ? SlVec(car->m_trackUp) : SlVec(car->m_shapeTransform.row[1]);
	m_previousRearSideSpeed = m_rearSideSpeed;
	const float yawRate = Dot3(SlVec(car->m_angularVelocityChange), up).X();
	const float rearSideSum = car->m_pWheels[3]->m_sideSpeed + car->m_pWheels[2]->m_sideSpeed;
	m_rearSideSpeed = rearSideSum * 0.5f;
	if (m_slideAmount <= 0.0f)
	{
		m_yawRate = (yawRate < -1.0f ? -1.0f : (yawRate > 1.0f ? 1.0f : yawRate));
		m_maintainedSpeed = car->m_velocityChangeLength;
	}
	if (car->m_driveState >= 2 && GetCanPowerslide() != 0)
	{
		m_slideAmount += dt;
		return;
	}
	m_slideAmount = 0.0f;
	m_pForcedConfig = 0;
}

void CarPowerslide::UpdateYaw(float dt)
{
	CarPhysics* const car = m_pCar;
	const CarControls* const controls = car->m_pControls;
	float steer = controls->m_steer;
	if (m_forcedSteer != 0.0f)
	{
		// a forced slide steers against its direction (or with the player's steering once held)
		float forced = m_forcedSteer < 0.0f ? -1.0f : 1.0f;
		forced = -forced;
		if (steer * forced < 0.0f && m_forcedHold <= 0.0f)
		{
			forced = steer;
		}
		steer = (forced < -1.0f ? -1.0f : (forced > 1.0f ? 1.0f : forced));
		SlMoveTowards(&m_forcedSteer, 0.0f, dt);
		SlMoveTowards(&m_forcedHold, 0.0f, dt);
		if (m_forcedTime > 0.25f)
		{
			if (m_forcedSlideStarted == 0)
			{
				if (((m_forcedSteer > 0.0f && fabsf(m_rearSideSpeed) > m_pConfig->m_mFSlideStartLateralSpeed) ||
					(m_forcedSteer < 0.0f && fabsf(m_rearSideSpeed) > m_pConfig->m_mFSlideStartLateralSpeed)) &&
					m_forcedHold == 0.0f)
				{
					m_forcedSlideStarted = 1;
				}
			}
			else if ((m_forcedSteer > 0.0f && m_rearSideSpeed <= 0.0f) || (m_forcedSteer <= 0.0f && m_rearSideSpeed > 0.0f))
			{
				m_forcedSteer = 0.0f;
				m_forcedHold = 0.0f;
			}
		}
		m_forcedTime += dt;
	}
	const float slipAngle = fabsf(car->m_slipAngle);
	const unsigned int intoSlide = steer * m_rearSideSpeed > 0.0f;
	m_steeringIntoSlide = intoSlide;
	const CarPowerSlideConfig* const config = GetConfig();
	float torque = 0.0f;
	if (config->m_mFSelfRestoreMaxAngle > 0.0f)
	{
		const float sign = m_rearSideSpeed < 0.0f ? -1.0f : 1.0f;
		const float angle = slipAngle / config->m_mFSelfRestoreMaxAngle;
		torque = (1.0f - (angle < 0.0f ? 0.0f : (angle > 1.0f ? 1.0f : angle))) * config->m_mFSelfRestoreTorque * -sign + 0.0f;
	}
	float steerTorque = 0.0f;
	if (intoSlide == 0)
	{
		// against the slide: less at bigger slip angles
		if (config->m_mFSteerMaxAngle > 0.0f)
		{
			const float angle = slipAngle / config->m_mFSteerMaxAngle;
			steerTorque = (1.0f - (angle < 0.0f ? 0.0f : (angle > 1.0f ? 1.0f : angle))) * config->m_mFSteerTorque + 0.0f;
		}
		if (config->m_mFSteerMaxAngleBraking > 0.0f)
		{
			const float angle = slipAngle / config->m_mFSteerMaxAngleBraking;
			steerTorque = (1.0f - (angle < 0.0f ? 0.0f : (angle > 1.0f ? 1.0f : angle))) * config->m_mFSteerTorqueBraking * controls->m_brakeAxis + steerTorque;
		}
	}
	else
	{
		// with the slide: more at bigger slip angles
		if (config->m_mFOppSteerMaxAngle > 0.0f)
		{
			const float angle = slipAngle / config->m_mFOppSteerMaxAngle;
			steerTorque = config->m_mFOppSteerTorqueAtMaxAngle * (angle < 0.0f ? 0.0f : (angle > 1.0f ? 1.0f : angle)) + 0.0f;
		}
		if (config->m_mFOppSteerMaxAngleBraking > 0.0f)
		{
			const float angle = slipAngle / config->m_mFOppSteerMaxAngleBraking;
			steerTorque = config->m_mFOppSteerTorqueAtMaxAngleBraking * (angle < 0.0f ? 0.0f : (angle > 1.0f ? 1.0f : angle)) * controls->m_brakeAxis + steerTorque;
		}
	}
	torque = steer * steerTorque + torque;
	m_yawAcceleration = torque;
	m_yawRate = torque * dt + m_yawRate;

	// the spin about the up axis replaced by the yaw rate
	using namespace SlSimdMath;
	const SlVec up = m_useTrackUp != 0 ? SlVec(car->m_trackUp) : SlVec(car->m_shapeTransform.row[1]);
	const SlVec spin(car->m_angularVelocityChange);
	const SlVec yawSpin = spin - Dot3Splat(spin, up) * up + SlVec::Splat(m_yawRate) * up;
	yawSpin.Store(car->m_angularVelocityChange);
	car->SetAngularVelocity(SlVector4(SlVec(car->m_groundAngularVelocity) + yawSpin));
}

// the speed kept towards the slide's along a direction between the velocity and the forward axis
// (by the throttle), while sliding on the ground off the brake
void CarPowerslide::UpdateMaintainSpeed(float speed)
{
	using namespace SlSimdMath;
	CarPhysics* const car = m_pCar;
	const CarControls* const controls = car->m_pControls;
	if (car->m_driveState != 4 || controls->m_brakeAxis > 0.05f || m_timeSinceCollision < 0.0f)
	{
		m_maintainedSpeed = speed;
		return;
	}
	const float throttle = (controls->m_throttleAxis > controls->m_throttleAssist ? controls->m_throttleAxis : controls->m_throttleAssist);
	const CarPowerSlideConfig* const config = GetConfig();
	float change = (config->m_mFSpeedMaintainScale * throttle +
		(1.0f - (controls->m_throttleAxis > controls->m_throttleAssist ? controls->m_throttleAxis : controls->m_throttleAssist)) *
		GetConfig()->m_mFSpeedMaintainScaleNoAccel) *
		(m_maintainedSpeed - speed);
	const SlVec moving = Normalise3(SlVec(car->m_velocity.m_linear));
	const SlVec forward(car->m_shapeTransform.row[2]);
	const SlVec direction = Lerp(moving, forward, (controls->m_throttleAxis > controls->m_throttleAssist ? controls->m_throttleAxis : controls->m_throttleAssist));
	const SlVec inverseLength = InvLength(Dot3(direction, direction));
	if (Dot3(forward, moving).X() < 0.0f)
	{
		change = 0.0f;
	}
	const SlVector4 impulse(SlVec::Splat(car->m_mass * change) * SplatX(inverseLength) * direction);
	car->ApplyBodyWorldImpulse(impulse, g_SlVector4_Zero);
	m_maintainedSpeed = change + speed;
}

// the side velocity damped (more with the throttle)
void CarPowerslide::UpdateDampSideVelocity(float dt)
{
	using namespace SlSimdMath;
	CarPhysics* const car = m_pCar;
	const CarControls* const controls = car->m_pControls;
	const CarPowerSlideConfig* const config = GetConfig();
	float accel = (controls->m_throttleAxis > controls->m_throttleAssist ? controls->m_throttleAxis : controls->m_throttleAssist) - controls->m_brakeAxis;
	accel = (accel < 0.0f ? 0.0f : (accel > 1.0f ? 1.0f : accel));
	const SlVec side(car->m_shapeTransform.row[0]);
	const float damping = (config->m_mFSideDampingAccel - config->m_mFSideDampingNoAccel) * accel + config->m_mFSideDampingNoAccel;
	const float force = -Dot3(SlVec(car->m_velocityChange), side).X() * car->m_mass * damping;
	float amount = force * dt;
	const float n = SeTickRate::N();
	if (n != 1.0f)
	{
		// a fast tick: the side speed kept, 1 - damping * dt at 60 Hz (dt / n), to the power n
		float keep = 1.0f - damping * (dt / n);
		keep = keep < 0.0f ? 0.0f : (keep > 1.0f ? 1.0f : keep);
		amount = -Dot3(SlVec(car->m_velocityChange), side).X() * car->m_mass * (1.0f - powf(keep, n));
	}
	const SlVector4 impulse(SlVec::Splat(amount) * side);
	car->ApplyBodyWorldImpulse(impulse, g_SlVector4_Zero);
}

// whether the car may slide: fast enough, and a forced slide, the brake with the steering, the
// rear wheels' side speed, the start timer or (while sliding) the slip angle
int CarPowerslide::GetCanPowerslide()
{
	const CarPhysics* const car = m_pCar;
	if (!(m_pConfig->m_mFSpeedMinForDrifting < car->m_velocityChangeLength * kMetresPerSecondToMph))
	{
		m_forcedSteer = 0.0f;
		m_forcedHold = 0.0f;
		return 0;
	}
	const CarPowerSlideConfig* const config = GetConfig();
	if (fabsf(m_forcedSteer) > 0.01f)
	{
		return 1;
	}
	if (config->m_mBAllowSlideBasedOnControls != 0 && car->m_pControls->m_brakeAxis > config->m_mFSlideStartBrakeAmount &&
		fabsf(car->m_pControls->m_steer) > config->m_mFSlideStartSteerAmount)
	{
		m_slideStartTimer = config->m_mFMinTimeToStartSlide;
		return 1;
	}
	if (config->m_mBAllowSlideLateralSpeed != 0 && fabsf(m_rearSideSpeed) > config->m_mFSlideStartLateralSpeed)
	{
		return 1;
	}
	if (m_slideStartTimer > 0.0f)
	{
		return 1;
	}
	if (!(m_slideAmount > 0.0f))
	{
		return 0;
	}
	return fabsf(car->m_slipAngle) > config->m_mFSlideHoldMinLateralSpeed;
}
