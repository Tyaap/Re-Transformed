#include "CarArcadeDrift.h"
#include "SlPhysics/Common/Car/SlCarSetup.h"
#include "SlPhysics/Common/Car/SlCarControls.h"
#include "SlPhysics/Common/Car/CarDriveLine.h"
#include "SlPhysics/Common/Car/CarGearbox.h"
#include "CarPhysics.h"
#include "SlPhysics/Common/Car/SlCarWheel.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlPhysicsSolverClasses.h"
#include "SlMaths/Common/SlQuaternionSimd.h"
#include "SlPhysics/Common/Car/SlCarInAir.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "SeCore/Common/SeTickRate.h"
#include <math.h>

// A drift can start when the car is fast enough (the setting is in miles per hour), in gear, on
// the throttle and on the drift button, steering or already holding a drift value.
int CarArcadeDrift::GetCanStartDrift() const
{
	if (m_state != CarDriftState_Drifting && (m_driftPhase != 0 || m_queuedSteer != 0.0f))
	{
		const CarPhysics* const car = m_pCar;
		if (m_pConfig->m_mFSpeedMinForDrifting < static_cast<float>(car->m_velocityChangeLength * static_cast<double>(kMetresPerSecondToMph))
			&& car->m_pDriveLine->m_pGearbox->m_gear != 0)
		{
			const CarControls* const controls = car->m_pControls;
			if (controls->m_drift > 0.05f && controls->m_throttleTarget > 0.05f)
			{
				if (fabs(controls->m_steer) >= 0.1f || m_queuedSteer != 0.0f)
				{
					return 1;
				}
			}
		}
	}
	return 0;
}

// Ends a drift that is in progress: remember why, then go to the ending state.
void CarArcadeDrift::ForceEndDrift(unsigned int reason)
{
	if (m_state != CarDriftState_None && m_state != CarDriftState_Ending)
	{
		m_exitReason = reason;
		m_state = CarDriftState_Ending;
	}
}

// The signed angle from the car's forward axis to its velocity, both in the plane of the drift's
// up vector, and how fast the car is turning about that vector.
void CarArcadeDrift::UpdateDriftAngle()
{
	using namespace SlSimdMath;
	const SlVec up(m_up);
	const CarPhysics* const car = m_pCar;
	const SlVec velocity(car->m_velocityChange);
	const SlVec direction = Normalise3(velocity - SplatX(Dot3(up, velocity)) * up);
	const float cosine = Dot3(SlVec(car->m_shapeTransform.row[2]), direction).X();
	const float side = Dot3(SlVec(car->m_shapeTransform.row[0]), direction).X();
	const float angle = acosf(cosine < -1.0f ? -1.0f : (cosine > 1.0f ? 1.0f : cosine));
	m_driftAngle = angle;
	if (side > 0.0f)
	{
		m_driftAngle = -angle;
	}
	m_yawRate = Dot3(SlVec(car->m_angularVelocityChange), up).X();
}

CarArcadeDrift::CarArcadeDrift(CarPhysics* car)
{
	m_pCar = car;
	m_rotation = 0.0f;
	InternalReset();
}

void CarArcadeDrift::Reset()
{
	SlArcadeDriftBase::Reset();
	InternalReset();
}

void CarArcadeDrift::InternalReset()
{
	m_driftDirection = 0.0f;
	m_queuedSteer = 0.0f;
	m_stateTime = 0.0f;
	m_totalDriftTime = 0.0f;
	m_state = CarDriftState_None;
	m_turnVelocity = 0;
	m_timeSinceCollision = 50.0f;
	m_reachedLimit = 0;
	m_restartCount = 0;
	m_driftRate = 0.0f;
	m_useTrackUp = 1;
	m_driftYawRate = 0.0f;
	m_driftPhase = 1;
	m_currentStickRate = 0.0f;
	m_yawRateBias = 0.0f;
	m_turnRateScale = 1.0f;
	SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(m_up);
	m_up = m_pCar->m_trackUp;
	PostCalcForces();
}

// Turns the car by the angle about its up vector, in place: the shape's rows go through the rotation
// and take the lengths of the world transform's rows. The constraints are locked meanwhile, the
// previous transform forgets the move and they are reset to the new place.
void CarArcadeDrift::RotateBody(float angle)
{
	using namespace SlSimdMath;
	m_rotation = angle;
	const SlVector4 rotation = QuaternionAxisAngle(SlVec(m_up), static_cast<float>(angle * 0.5));
	SlVec row0, row1, row2;
	QuaternionRows(rotation, row0, row1, row2);
	const SlMat turned = Multiply(m_pCar->m_shapeTransform, SlMat(row0, row1, row2, SlVec(g_SlVector4_WAxis)));
	SlMatrix4 moved;
	moved.row[3] = m_pCar->m_shapeTransform.row[3];
	(SplatX(Sqrt(LengthSq3(SlVec(m_pCar->m_worldTransform.row[0])))) * turned.r[0]).Store(moved.row[0]);
	(SplatX(Sqrt(LengthSq3(SlVec(m_pCar->m_worldTransform.row[1])))) * turned.r[1]).Store(moved.row[1]);
	(SplatX(Sqrt(LengthSq3(SlVec(m_pCar->m_worldTransform.row[2])))) * turned.r[2]).Store(moved.row[2]);
	for (unsigned int i = 0; i < m_pCar->m_constraints.m_count; ++i)
	{
		m_pCar->m_constraints.m_pData[i]->Lock();
	}
	CarPhysics* const car = m_pCar;
	car->SetWorldTransformInternal(moved, 1);
	CopyMatrix(car->m_previousTransform, car->m_bodyTransform);
	car->ResetConstraints();
	for (unsigned int i = 0; i < m_pCar->m_constraints.m_count; ++i)
	{
		m_pCar->m_constraints.m_pData[i]->Unlock();
	}
}

// Undoes the turn, when there was one.
void CarArcadeDrift::PostCalcForces()
{
	if (m_rotation != 0.0f)
	{
		RotateBody(-m_rotation);
	}
	m_rotation = 0.0f;
}

// While drifting the car spins about its up vector (the track's, or the car's own): on the ground its
// velocity change turns along, and the spin goes on top of the angular velocity change. The in-air
// handling gets no say meanwhile.
void CarArcadeDrift::UpdateVelocity(float dt)
{
	if (m_pConfig->m_mBAllowDrift == 0 || m_state < CarDriftState_Entering || m_state > CarDriftState_Ending)
	{
		return;
	}
	CarPhysics* const car = m_pCar;
	if (m_useTrackUp == 0)
	{
		m_up = car->m_shapeTransform.row[1];
	}
	else
	{
		m_up = car->m_trackUp;
	}
	if (car->m_driveState != 0)
	{
		using namespace SlSimdMath;
		const float rate = m_turnVelocity == 0 ? 0.0f : m_driftYawRate;
		const float angle = rate * dt;
		SlVector4 rotation;
		rotation = QuaternionAxisAngle(SlVec(m_up), static_cast<float>(angle * 0.5));
		SlVec r0, r1, r2;
		QuaternionRows(rotation, r0, r1, r2);
		SlVector4 velocity;
		TransformNormal(SlVec(car->m_velocityChange), SlMat(r0, r1, r2, r2)).Store(velocity);
		car->SetLinearVelocityChange(velocity);
	}
	const float yawRate = m_extraYawRate + m_driftYawRate;
	SlSimdMath::SlVector4 spin;
	(SlSimdMath::SlVec::Splat(yawRate) * SlSimdMath::SlVec(m_up) + SlSimdMath::SlVec(m_pCar->m_angularVelocityChange)).Store(spin);
	m_pCar->SetAngularVelocityChange(spin);
	m_pCar->m_pInAir->m_allowOrientate[1] = 0;
	m_pCar->m_pInAir->m_allowAfterTouch = 0;
}

// A step of the drift: the up vector (the track's or the car's), the angle to the velocity. A
// drift starts on the ground, or waits for it (unless the setup lets it start in the air), or
// chains onto one in progress; it ends when the drift button is let go or the car is too slow.
// Entering it springs to its angle (the default, more or less with the steer against or along
// it), then holds it until the angle falls below the exit angle, then springs back towards the
// steer's share of the exit angle until it gets there. Meanwhile the body is turned back by the
// angle, the wheels go straight with no side grip, and the turn rate follows the stick (with the
// enter time's power while entering).
void CarArcadeDrift::CalcForces(float dt)
{
	const CarArcadeDriftConfig* const config = m_pConfig;
	if (config->m_mBAllowDrift == 0)
	{
		return;
	}
	const CarControls* const controls = m_pCar->m_pControls;
	float steer = controls->m_steer;
	const float steerShare = controls->m_steerAxis / controls->m_steerScale;
	float drift = controls->m_drift;
	const float throttle = controls->m_throttleTarget;
	const SlSimdMath::SlVec up = m_useTrackUp != 0 ? SlSimdMath::SlVec(m_pCar->m_trackUp) : SlSimdMath::SlVec(m_pCar->m_shapeTransform.row[1]);
	up.Store(m_up);
	UpdateDriftAngle();
	const float queued = m_queuedSteer;
	CarDriftState state = m_state;
	int released = m_driftPhase;
	m_turnVelocity = 0;
	if (state != CarDriftState_Entering)
	{
		if (state == CarDriftState_WaitingForGround)
		{
			const CarPhysics* const car = m_pCar;
			if (car->m_driveState != 0)
			{
				m_state = CarDriftState_Entering;
				m_driftRate = SlSimdMath::Dot3(SlSimdMath::SlVec(car->m_angularVelocityChange), SlSimdMath::SlVec(m_up)).X();
				released = 1;
			}
		}
		else if (GetCanStartDrift() != 0)
		{
			if (state < CarDriftState_Entering || state > CarDriftState_Ending)
			{
				Reset();
				if (m_pCar->m_driveState == 0 && m_queuedSteer == 0.0f)
				{
					m_state = m_pConfig->m_mBAllowStartMidAir != 0 ? CarDriftState_Entering : CarDriftState_WaitingForGround;
					m_driftPhase = 0;
					m_reachedLimit = 0;
					m_queuedSteer = queued != 0.0f ? queued : steer;
					m_stateTime = 0.0f;
				}
				else
				{
					const CarPhysics* const car = m_pCar;
					m_state = CarDriftState_Entering;
					m_driftRate = SlSimdMath::Dot3(SlSimdMath::SlVec(car->m_angularVelocityChange), SlSimdMath::SlVec(m_up)).X();
					m_driftPhase = 0;
					m_reachedLimit = 0;
					m_stateTime = 0.0f;
				}
			}
			else
			{
				++m_restartCount;
				const CarPhysics* const car = m_pCar;
				m_state = CarDriftState_Entering;
				m_driftRate = SlSimdMath::Dot3(SlSimdMath::SlVec(car->m_angularVelocityChange), SlSimdMath::SlVec(m_up)).X();
				m_driftPhase = 0;
				m_reachedLimit = 0;
				m_stateTime = 0.0f;
			}
		}
	}
	if (drift < 0.1f)
	{
		m_driftPhase = 1;
		ForceEndDrift(0);
	}
	const float speedMph = m_pCar->m_velocityChangeLength * kMetresPerSecondToMph;
	if (speedMph < m_pConfig->m_mFSpeedMinForDrifting)
	{
		ForceEndDrift(1);
	}
	if (m_state >= CarDriftState_Entering && m_state <= CarDriftState_Ending)
	{
		const float exitAngle = config->m_exitAngle * kDegreesToRadians;
		RotateBody(-m_driftAngle);
		if ((state == CarDriftState_Drifting || state == CarDriftState_Ending) && m_state == CarDriftState_None)
		{
			m_stateTime = 0.0f;
		}
		m_targetAngle = 0.0f;
		float spring = 0.0f;
		bool turn = true;
		float damping = 0.0f;
		const CarDriftState now = m_state;
		if (now == CarDriftState_Entering)
		{
			if (m_stateTime == 0.0f)
			{
				if (released != 0)
				{
					m_driftDirection = steer < 0.0f ? -1.0f : 1.0f;
					if (queued != 0.0f)
					{
						m_driftDirection = queued < 0.0f ? -1.0f : 1.0f;
					}
				}
			}
			else if (config->m_enterTime <= m_stateTime)
			{
				m_state = CarDriftState_Drifting;
			}
			spring = config->m_mFEnterSpring;
			damping = config->m_mFEnterDampening;
		}
		else if (now == CarDriftState_Drifting)
		{
			if (fabsf(m_driftAngle) < exitAngle || controls->m_drift == 0.0f)
			{
				ForceEndDrift(0);
			}
			spring = config->m_mFDefaultSpring;
			damping = config->m_mFDefaultDampening;
		}
		else if (now == CarDriftState_Ending)
		{
			spring = config->m_mFExitSpring;
			damping = config->m_mFExitDampening;
			const float target = exitAngle * steer + 0.0f;
			m_targetAngle = target;
			if (m_reachedLimit == 0)
			{
				const float twice = target * 2.0f;
				bool reached;
				if (m_driftDirection > 0.0f)
				{
					const float limit = twice > exitAngle * 2.0f ? twice : exitAngle * 2.0f;
					reached = limit > m_driftAngle;
				}
				else
				{
					const float limit = twice < exitAngle * -2.0f ? twice : exitAngle * -2.0f;
					reached = limit < m_driftAngle;
				}
				if (reached)
				{
					float rate = m_driftRate;
					turn = false;
					if (m_yawRate * steerShare < 0.0f)
					{
						rate = 0.0f;
					}
					m_reachedLimit = 1;
					m_driftRate = rate;
					m_extraYawRate = rate - m_yawRate;
				}
			}
			else
			{
				const int phase = m_driftPhase;
				Reset();
				m_driftPhase = phase;
				turn = false;
			}
		}
		if (m_state == CarDriftState_Entering || m_state == CarDriftState_Drifting)
		{
			m_targetAngle = m_driftDirection * (config->m_driftAngleDefault * kDegreesToRadians);
			const float share = fabsf(steerShare);
			float angle;
			if ((m_driftAngle > 0.0f && steerShare < 0.0f) || (m_driftAngle < 0.0f && steerShare > 0.0f))
			{
				angle = (1.0f - share) * (config->m_driftAngleDefault * kDegreesToRadians) + share * (config->m_driftAngleMin * kDegreesToRadians);
			}
			else
			{
				angle = (1.0f - share) * (config->m_driftAngleDefault * kDegreesToRadians) + share * (config->m_fDriftAngleMax * kDegreesToRadians);
			}
			m_targetAngle = (m_driftDirection < 0.0f ? -1.0f : 1.0f) * angle;
		}
		if (turn)
		{
			for (int i = 0; i < 4; ++i)
			{
				CarWheel* const wheel = m_pCar->m_pWheels[i];
				const float minAngle = -wheel->m_maxSteerAngle;
				const float angle = 0.0f < minAngle ? minAngle : (0.0f > wheel->m_maxSteerAngle ? wheel->m_maxSteerAngle : 0.0f);
				wheel->m_steerAngle = angle;
				wheel->m_angle = angle + wheel->m_toeAngle;
				m_pCar->m_pWheels[i]->m_sideGripMul = 0.0f;
			}
			const float error = m_targetAngle - m_driftAngle;
			// a spring per step: its push a fast tick's share, the damping compounded (exact at 60 Hz)
			const float n = SeTickRate::N();
			float rate = error * SeTickRate::PerTick(spring, n) + m_driftRate;
			m_driftRate = rate;
			rate = rate - SeTickRate::FractionToTarget(damping, n) * rate;
			m_driftRate = rate;
			if (rate < static_cast<double>(-12.566371f))
			{
				rate = -12.566371f;
			}
			else if (rate > static_cast<double>(12.566371f))
			{
				rate = 12.566371f;
			}
			m_driftRate = rate;
			m_extraYawRate = rate + m_yawRateBias - m_yawRate;
			float minRate = config->m_turnRateDefaultMin;
			float maxRate = config->m_turnRateDefaultMax;
			if (m_state == CarDriftState_Ending)
			{
				minRate = config->m_turnRateExitMin;
				maxRate = config->m_turnRateExitMax;
			}
			else if (m_state == CarDriftState_Entering)
			{
				const float t = m_stateTime / config->m_enterTime < 0.0f ? 0.0f : (m_stateTime / config->m_enterTime > 1.0f ? 1.0f : m_stateTime / config->m_enterTime);
				const float power = static_cast<float>(pow(t, config->m_turnRateEnterPower));
				minRate = power * minRate;
				maxRate = power * maxRate;
			}
			maxRate = m_turnRateScale * maxRate;
			float stick = m_pCar->m_pControls->m_steer;
			if (m_driftDirection < 0.0f)
			{
				stick = -(1.0f - (stick + 1.0f) * 0.5f);
			}
			else
			{
				stick = (stick + 1.0f) * 0.5f;
			}
			if (stick * m_driftAngle >= 0.0f)
			{
				m_turnVelocity = 1;
			}
			float extra = 0.0f;
			if (m_playerControlled != 0)
			{
				extra = m_extraRate.Update(m_pConfig->m_extraRate, stick, dt, m_pCar->m_velocityChangeLength);
				extra = (m_driftDirection < 0.0f ? -1.0f : 1.0f) * extra;
			}
			m_stickRate.Update(m_pConfig->m_stickRate, stick + extra, m_driftDirection, dt);
			const float stickRate = m_stickRate.m_rate;
			m_currentStickRate = stickRate;
			const float power = static_cast<float>(pow(fabsf(stickRate), config->m_turnRateDefaultPower));
			maxRate = config->m_turnRateExtraNoThrottle * (1.0f - throttle) + maxRate;
			const float turnRate = power * maxRate + (1.0f - power) * minRate;
			const float sign = m_driftDirection < 0.0f ? -1.0f : 1.0f;
			m_driftYawRate = turnRate * kDegreesToRadians * sign;
		}
		m_stateTime = dt + m_stateTime;
	}
	state = m_state;
	if (state != CarDriftState_WaitingForGround)
	{
		m_queuedSteer = 0.0f;
	}
	if (state > CarDriftState_WaitingForGround && state < 5)
	{
		m_totalDriftTime = dt + m_totalDriftTime;
		return;
	}
	m_totalDriftTime = 0.0f;
	if (m_extraRate.m_value > 0.0f)
	{
		m_extraRate.m_value = m_extraRate.m_value - m_pCar->m_velocityChangeLength * dt * 2.0f;
		if (m_extraRate.m_value < 0.0f)
		{
			m_extraRate.m_value = 0.0f;
		}
	}
}
