#include "SlMemory/Common/SlMemory.h"
#include "CarAerodynamics.h"
#include "SlCarSetup.h"
#include "SlCarInAir.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "SlMaths/Common/SlQuaternionSimd.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlMathUtils.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "SlCarControls.h"
#include "SlMaths/Common/SlMatrix4Helpers.h"
#include "SeCore/Common/SeTickRate.h"
#include <math.h>

CarInAir::CarInAir(CarPhysics& car)
	: m_pSetup(0), m_pCar(&car)
{
	Reset();
}

CarInAir::~CarInAir()
{
	m_pCar = 0;
	m_pSetup = 0;
}

// on the ground, upright, everything allowed
void CarInAir::Reset()
{
	using SlSimdMath::SlVec;
	m_airTime = 0.0f;
	m_afterTouch[0] = 0.0f;
	m_afterTouch[1] = 0.0f;
	m_groundTimer = 0.0f;
	m_wheelContactTimer = 0.0f;
	m_allowOrientate[0] = 1;
	m_allowOrientate[1] = 1;
	m_allowAfterTouch = 1;
	m_orientateState = 0;
	m_justLeftGround = 0;
	SlVec(SlSimdMath::cXAxis).Store(m_orientation.row[0]);
	SlVec(SlSimdMath::cYAxis).Store(m_orientation.row[1]);
	SlVec(SlSimdMath::cZAxis).Store(m_orientation.row[2]);
	SlVec(SlSimdMath::cWAxis).Store(m_orientation.row[3]);
}

// as if long in the air
void CarInAir::InitialiseAsInAir()
{
	m_justLeftGround = 0;
	m_airTime = 100.0f;
	m_groundTimer = 0.0f;
	m_wheelContactTimer = 0.0f;
}

// in the air (no drive state, both landing timers out) the air time runs (just left the ground
// when it starts), else it is 0; the landing timers run down to 0; the aerodynamics use the simple
// downforce while airborne
void CarInAir::CalcForces(float dt)
{
	CarPhysics* const car = m_pCar;
	m_justLeftGround = 0;
	if (car->m_driveState == 0 && m_groundTimer == 0.0f && m_wheelContactTimer == 0.0f)
	{
		if (m_airTime == 0.0f)
		{
			m_justLeftGround = 1;
		}
		m_airTime = m_airTime + dt;
	}
	else
	{
		m_airTime = 0.0f;
	}
	if (m_groundTimer > 0.0f)
	{
		m_groundTimer = m_groundTimer - dt;
		if (m_groundTimer < 0.0f)
		{
			m_groundTimer = 0.0f;
		}
	}
	if (m_wheelContactTimer > 0.0f)
	{
		m_wheelContactTimer = m_wheelContactTimer - dt;
		if (m_wheelContactTimer < 0.0f)
		{
			m_wheelContactTimer = 0.0f;
		}
	}
	if (m_airTime > 0.0f)
	{
		car->m_pAerodynamics->m_useSimpleDownforce = 1;
	}
	else
	{
		car->m_pAerodynamics->m_useSimpleDownforce = 0;
	}
}

// In the air with damping allowed (on the ground for no time, airborne for some), or on the
// track's edge: the car's spin about each of its axes (side, up, forward: the pitch, yaw and roll
// rates per second over the step) is damped toward zero, never past it, and the body wakes.
void CarInAir::ApplyDampen(float dt)
{
	using namespace SlSimdMath;
	const CarInAirSetup* const setup = m_pSetup;
	if (!((setup->m_allowDamping != 0 && !(0.0f < m_groundTimer) && 0.0f < m_airTime) || m_pCar->m_onEdgeOfTrack != 0))
	{
		return;
	}
	// (the setup gives the share of the spin the original took off each step, here as rates a second)
	const float inverse = 1.0f / dt;
	float rate[3];
	rate[0] = SeTickRate::FractionOfShare(setup->m_pitchDampRatePs, dt) * inverse;
	rate[1] = SeTickRate::FractionOfShare(setup->m_yawDampRatePs, dt) * inverse;
	rate[2] = inverse * SeTickRate::FractionOfShare(setup->m_rollDampRatePs, dt);
	CarPhysics* const car = m_pCar;
	const SlVec angular(car->m_velocity.m_angular);
	SlVec damped = SlVec::Zero();
	for (unsigned int i = 0; i < 3; ++i)
	{
		const SlVec axis(car->m_shapeTransform.row[i]);
		const float spin = Dot3(axis, angular).X();
		float left = spin;
		const float amount = fabsf(rate[i] * spin) * dt;
		if (spin < 0.0f)
		{
			left = spin + amount;
			if (0.0f < left)
			{
				left = 0.0f;
			}
		}
		else if (spin > 0.0f)
		{
			left = spin - amount;
			if (0.0f > left)
			{
				left = 0.0f;
			}
		}
		damped = SlVec::Splat(left) * axis + damped;
	}
	CarPhysics* const body = m_pCar;
	body->SetAngularVelocity(SlVector4(damped));
}

// Airborne (on the ground for no time, in the air for some) with aftertouch allowed by the setup and
// the car: the aftertouch amount moves toward the steering's size (on leaving the ground it
// starts from the car's spin about the track's up), the spin rate builds with the steering
// (reset when it turns the other way) within the maximum times the amount. The car's spin about the
// track's up gains that rate, kept within the maximum, and its velocity turns about the same axis
// by the rate over the step, scaled by the angle between the flattened velocity and the forward
// (full at K_MAX_ANGLE). Otherwise both are 0.
// The original added the whole rate to the spin at each of its steps, after the stabiliser (ApplyOrientate) had taken a
// share of the spin off (stabilised). Not in the original: the step's part of the rate is as large, against the whole, as
// the stabiliser's part of its share, so the spin builds and settles as the original's did, whatever the step.
void CarInAir::ApplyAfterTouch(float dt, float stabilised)
{
	using namespace SlSimdMath;
	static const double K_MAX_ANGLE = 0.34906584f;
	const CarInAirSetup* setup = m_pSetup;
	if (setup->m_mBAllowAftertouch == 0 || m_pCar->m_axis != 0 || 0.0f < m_groundTimer)
	{
		m_afterTouch[0] = 0.0f;
		m_afterTouch[1] = 0.0f;
		return;
	}
	const float airTime = m_airTime;
	if (!(0.0f < airTime) || m_allowAfterTouch == 0)
	{
		m_afterTouch[0] = 0.0f;
		m_afterTouch[1] = 0.0f;
		return;
	}
	CarPhysics* car = m_pCar;
	SlVector4 axis = SlVec(car->m_trackUp);
	if (m_justLeftGround != 0)
	{
		float spin = Dot3(SlVec(car->m_velocity.m_angular), SlVec(axis)).X();
		if (spin < -setup->m_mFAftertouchMaxRadsPS)
		{
			spin = -setup->m_mFAftertouchMaxRadsPS;
		}
		else if (spin > setup->m_mFAftertouchMaxRadsPS)
		{
			spin = setup->m_mFAftertouchMaxRadsPS;
		}
		m_afterTouch[0] = fabsf(spin / setup->m_mFAftertouchMaxRadsPS);
	}
	const float steer = car->m_pControls->m_steer;
	SlMoveTowards(&m_afterTouch[0], fabsf(steer), dt);
	setup = m_pSetup;
	const float maxRate = setup->m_mFAftertouchMaxRadsPS * m_afterTouch[0];
	if (m_afterTouch[1] * steer < 0.0f)
	{
		m_afterTouch[1] = 0.0f;
	}
	m_afterTouch[1] = steer * setup->m_mFAftertouchAccelRadsPSPS * dt + m_afterTouch[1];
	const float minRate = -maxRate;
	float rate = m_afterTouch[1];
	if (rate < minRate)
	{
		rate = minRate;
	}
	else if (rate > maxRate)
	{
		rate = maxRate;
	}
	m_afterTouch[1] = rate;
	const float turn = m_afterTouch[1] * m_afterTouch[0];
	const float part = stabilised > 0.0001f ? SeTickRate::FractionOfShare(stabilised, dt) / stabilised : 60.0f * dt;
	const float added = part * turn;

	// the spin about the track's up gains the rate, within the maximum
	car = m_pCar;
	const SlVec angular(car->m_velocity.m_angular);
	const float along = Dot3(angular, SlVec(axis)).X();
	const float total = added + along;
	float gain = added;
	if (total > maxRate)
	{
		gain = maxRate - along;
		if (gain < 0.0f)
		{
			gain = 0.0f;
		}
	}
	else if (total < minRate)
	{
		gain = minRate - along;
		if (gain > 0.0f)
		{
			gain = 0.0f;
		}
	}
	SlVector4 spin;
	(SlVec::Splat(gain) * SlVec(axis) + angular).Store(spin);
	car->SetAngularVelocity(spin);

	// the velocity turned about the same axis, by more the further it points off the forward
	car = m_pCar;
	const SlVec velocity(car->m_velocity.m_linear);
	const SlVec up(car->m_shapeTransform.row[1]);
	const SlVec flat = Normalise3(velocity - SplatX(Dot3(velocity, up)) * up);
	float cosine = Dot3(flat, SlVec(car->m_shapeTransform.row[2])).X();
	if (cosine < -1.0f)
	{
		cosine = -1.0f;
	}
	else if (cosine > 1.0f)
	{
		cosine = 1.0f;
	}
	const float angle = acosf(cosine);
	const float scale = static_cast<float>(angle / K_MAX_ANGLE < 0.0 ? 0.0 : (angle / K_MAX_ANGLE > 1.0 ? 1.0 : angle / K_MAX_ANGLE));
	const float step = turn * dt * scale;
	SlVector4 rotation;
	rotation = QuaternionAxisAngle(SlVec(axis), step * 0.5f);
	SlVec r0, r1, r2;
	QuaternionRows(rotation, r0, r1, r2);
	SlVector4 turned;
	TransformNormal(SlVec(car->m_velocity.m_linear), SlMat(r0, r1, r2, r2)).Store(turned);
	car->SetLinearVelocity(turned);
}

namespace
{
	// the cosine kept within [-1, 1]
	inline float ClampCosine(float cosine)
	{
		if (cosine < -1.0f)
		{
			return -1.0f;
		}
		if (cosine > 1.0f)
		{
			return 1.0f;
		}
		return cosine;
	}
}

// (returns the share of the spin the stabiliser took off at each step of the original's, 0 when it did nothing)
float CarInAir::ApplyOrientate(float dt)
{
	using namespace SlSimdMath;
	float blend = 0.0f;
	m_orientateState = 0;
	CopyMatrix(m_orientation, m_pCar->m_shapeTransform);
	SlVec::Zero().Store(m_orientation.row[3]);
	CarPhysics* car = m_pCar;
	if (car->m_performingStunt == 0 &&
		((!(m_groundTimer > 0.0f) && m_airTime > 0.0f) || car->m_onEdgeOfTrack != 0) &&
		car->m_axis == 0 && dt != 0.0f)
	{
		const SlVector4& trackUp = car->m_trackUp;
		const SlVec up(trackUp);
		if (Dot3(SlVec(car->m_shapeTransform.row[1]), up).X() > 0.0f && car->GetCarPracticallyStill(1) == 0)
		{
			// the up turned onto the track's up
			if (m_allowOrientate[0] != 0 && m_pSetup->m_mBOrientateUpWithSurface != 0)
			{
				const float angle = acosf(ClampCosine(Dot3(up, SlVec(m_orientation.row[1])).X()));
				const SlVec axis = Cross3(SlVec(m_orientation.row[1]), up);
				const float lengthSq = Dot3(axis, axis).X();
				if (lengthSq > 0.001f)
				{
					SlVector4 rotation;
					rotation = QuaternionAxisAngle(Normalise3(axis), angle * 0.5f);
					SlVec r0, r1, r2;
					QuaternionRows(rotation, r0, r1, r2);
					Multiply(m_orientation, SlMat(r0, r1, r2, SlVec(cWAxis))).Store(m_orientation);
					m_orientateState = 1;
				}
			}

			// the forward turned onto the velocity
			const CarInAirSetup* const setup = m_pSetup;
			car = m_pCar;
			if (m_allowOrientate[1] != 0 && setup->m_mBOrientateFwdWithVelocity != 0 && car->m_barrelRoll.m_performingStunt == 0)
			{
				SlVec velocity(car->m_velocity.m_linear);
				if (setup->m_mBOrientateUpWithSurface != 0)
				{
					velocity = velocity - SplatX(Dot3(velocity, SlVec(trackUp))) * SlVec(trackUp);
				}
				const float speedSq = Dot3(velocity, velocity).X();
				if (speedSq > 20.0f)
				{
					const SlVec direction = Normalise3(velocity);
					const float angle = acosf(ClampCosine(Dot3(direction, SlVec(m_orientation.row[2])).X()));
					SlVector4 rotation;
					rotation = QuaternionAxisAngle(Normalise3(Cross3(SlVec(m_orientation.row[2]), direction)), angle * 0.5f);
					SlVec r0, r1, r2;
					QuaternionRows(rotation, r0, r1, r2);
					Multiply(m_orientation, SlMat(r0, r1, r2, SlVec(cWAxis))).Store(m_orientation);
					m_orientateState = 1;
				}
			}

			// the car spun toward the orientation
			if (m_orientateState != 0)
			{
				car = m_pCar;
				SlMatrix4A turn;
				Multiply(Inverse(SlMat(car->m_shapeTransform)), m_orientation).Store(turn);
				SlVector4 q;
				{
					const SlMatrix4& matrix = turn.AsMatrix4();
					const float m00 = matrix.row[0].X(), m01 = matrix.row[0].Y(), m02 = matrix.row[0].Z();
					const float m10 = matrix.row[1].X(), m11 = matrix.row[1].Y(), m12 = matrix.row[1].Z();
					const float m20 = matrix.row[2].X(), m21 = matrix.row[2].Y(), m22 = matrix.row[2].Z();
					const float trace = m00 + m11 + m22;
					if (trace > 0.0f)
					{
						const float root = sqrtf(trace + 1.0f);
						const float k = 0.5f / root;
						q.X() = k * (m12 - m21);
						q.Y() = (m20 - m02) * k;
						q.Z() = (m01 - m10) * k;
						q.W() = 0.5f * root;
					}
					else if (m11 < m00 && m22 < m00)
					{
						const float root = sqrtf(((m00 + 1.0f) - m11) - m22);
						const float k = 0.5f / root;
						q.X() = root * 0.5f;
						q.Y() = k * (m10 + m01);
						q.Z() = (m02 + m20) * k;
						q.W() = (m12 - m21) * k;
					}
					else if (m11 > m22)
					{
						const float root = sqrtf(((m11 + 1.0f) - m00) - m22);
						const float k = 0.5f / root;
						q.X() = k * (m10 + m01);
						q.Y() = root * 0.5f;
						q.Z() = (m21 + m12) * k;
						q.W() = (m20 - m02) * k;
					}
					else
					{
						const float root = sqrtf(((m22 + 1.0f) - m00) - m11);
						const float k = 0.5f / root;
						q.X() = k * (m02 + m20);
						q.Y() = (m21 + m12) * k;
						q.Z() = root * 0.5f;
						q.W() = (m01 - m10) * k;
					}
				}
				SlVector4 quat = SlVec(q[0], q[1], q[2], q[3]);
				const float angle = acosf(quat.W()) * 2.0f;
				const float sine = sqrtf(1.0f - quat.W() * quat.W());
				SlVec axis(quat);
				if (sine > 1.0e-7f)
				{
					axis = axis / SlVec::Splat(sine);
				}
				const CarInAirSetup* const stabiliser = m_pSetup;
				const float minRate = -stabiliser->m_airStabiliserMaxRotVelRadsSec;
				const float rate = stabiliser->m_airStabiliserSpeedMul * angle < minRate ? minRate
					: (stabiliser->m_airStabiliserSpeedMul * angle > stabiliser->m_airStabiliserMaxRotVelRadsSec
					? stabiliser->m_airStabiliserMaxRotVelRadsSec : stabiliser->m_airStabiliserSpeedMul * angle);
				const SlVec target = SlVec::Splat(rate) * axis;
				blend = 1.0f;
				if (stabiliser->m_airStabiliserBlendInTime > 0.0f)
				{
					const float t = m_airTime / stabiliser->m_airStabiliserBlendInTime < 0.0f ? 0.0f
						: (m_airTime / stabiliser->m_airStabiliserBlendInTime > 1.0f ? 1.0f
						: m_airTime / stabiliser->m_airStabiliserBlendInTime);
					blend = sinf(static_cast<float>(t * static_cast<double>(kHalfPi)));
				}
				const SlVec angular(car->m_velocity.m_angular);
				SlVector4 spin;
				// (the original's share a step, here as a rate a second)
				(SlVec::Splat(SeTickRate::FractionOfShare(blend, dt)) * (target - angular) + angular).Store(spin);
				car->SetAngularVelocity(spin);
			}
		}
	}
	m_orientation.row[3] = m_pCar->m_shapeTransform.row[3];
	return blend;
}
