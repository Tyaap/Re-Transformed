// A car's wheel: a drive line part whose speed the brakes, the drive torque and
// the tyre's forward force change. Each step it finds its tyre's axes from the steering, toe and
// camber in the body's frame, the contact's speed along and across the tyre, the slip ratio and
// angle, asks the tyre model for the forces (scaled by the setup's frictions, the surface and the
// grip multipliers), keeps them within what stops the contact in one step, and applies them to the
// body at the contact point lifted by the anti roll / anti pitch. At low speed the slip ratio comes
// from a damped spring (the low speed slip) instead of the speed ratio.
#include "SlCarWheel.h"
#include "CarTyreFriction.h"
#include "CarTyreModel.h"
#include "SlCarSetupSaveLoad.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlSimd.h"
#include "WheelSurface.h"
#include "SlCore/Common/SlColourStatic.h"
#include "SlPhysics/Common/Camera/SlSharedFloats.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "SeCore/Common/SeTickRate.h"
#include <math.h>

using namespace SlSimdMath;

extern const SlSimdMath::SlVector4 g_SlVector4_XAxis(1.0f, 0.0f, 0.0f, 0.0f);  // 0x00AA2790 (1, 0, 0, 0)

namespace
{
	const float kMinSlideSpeedSq = 0.0001f;
}

// a wheel on the body, with no setup or tyre model until they are given.
CarWheel::CarWheel(SlBody& body)
{
	m_pSetup = 0;
	m_pTyreSetup = 0;
	m_pTyreModel = 0;
	m_pBody = &body;
	m_active = 1;
	m_contactFlags = 0;
	m_cosCamber = 0.0f;
	m_debugColour = SlColourStatic<SlColourRGBA>::WHITE.m_packed;
	m_sinCamber = 1.0f;
	m_pSurfaceFunction = 0;
}

CarWheel::~CarWheel()
{
	m_pBody = 0;
	m_pSurfaceFunction = 0;
}

void CarWheel::UpdateEffectiveInertia()
{
	const float inertia = m_driveInertia + m_inertia;
	m_effectiveInertia = inertia;
	m_inverseEffectiveInertia = inertia == 0.0f ? 1.0f : 1.0f / inertia;
	const float peak = inertia > m_peakInertia ? inertia : m_peakInertia;
	m_peakInertia = peak;
	m_stabilityInertia = (1.0f - m_peakInertiaMix) * inertia + fabsf(peak * m_peakInertiaMix);
}

// the angle between two directions folded into +-90 degrees, with the opposite sign to sign
float CarWheel::SignedAngle(const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, float sign)
{
	float cosine = Dot3(SlVec(b), SlVec(a)).X();
	cosine = (cosine < -1.0f ? -1.0f : (cosine > 1.0f ? 1.0f : cosine));
	float angle = acosf(cosine);
	if (angle < -kHalfPi)
	{
		angle = angle + kPi;
	}
	else if (kHalfPi < angle)
	{
		angle = angle - kPi;
	}
	return -(sign < 0.0f ? -1.0f : 1.0f) * fabsf(angle);
}

// the tyre's forward direction (across the axle and the normal) and side direction in the ground
void CarWheel::InternalCalcTyreDirection(const SlSimdMath::SlVector4& axis, const SlSimdMath::SlVector4& normal, SlSimdMath::SlVector4& forward, SlSimdMath::SlVector4& side)
{
	SlVec ahead = Cross3(SlVec(axis), SlVec(normal));
	ahead.Store(forward);
	ahead = Normalise3(ahead);
	ahead.Store(forward);
	SlVec across = Cross3(SlVec(normal), ahead);
	across.Store(side);
	across = Normalise3(across);
	across.Store(side);
	Normalise3(Cross3(across, SlVec(normal))).Store(forward);
}

void CarWheel::UpdateSetup()
{
	const CarWheelSetup* const setup = m_pSetup;
	m_inverseRadius = 1.0f / setup->m_mFWheelRadiusLogic;
	m_maxSteerAngle = static_cast<float>(setup->m_mFMaxSteerAngle * static_cast<double>(kDegreesToRadians));
	const float inertia = setup->m_mFWheelInertia;
	m_inertia = inertia;
	m_inverseInertia = inertia == 0.0f ? 1.0f : 1.0f / inertia;
	UpdateEffectiveInertia();
	float toe = m_pSetup->m_mFToe;
	if (m_isLeft != 0)
	{
		toe = -toe;
	}
	m_toeAngle = toe;
	m_angle = toe + m_steerAngle;
	const CarWheelSetup* const wheel = m_pSetup;
	float camber = wheel->m_mFCamber;
	if (m_isLeft != 0)
	{
		camber = -camber;
	}
	m_camber = camber;
	m_cosCamber = cosf(camber);
	m_sinCamber = sinf(camber);
	const float drop = static_cast<float>(wheel->m_suspension.m_mFMaxLength * 0.5 + wheel->m_mFWheelRadiusGraphical);
	const SlVector4 point = SlVec(wheel->m_suspension.m_mVHardPoint) - SlVec(0.0f, drop, 0.0f, 0.0f) + SlVec(m_pBody->m_worldTransform.row[3]);
	m_impulseDenominator = m_pBody->GetPointInertiaInDir(point, g_SlVector4_XAxis);
	CalcTyreDirection();
	const float range = m_pSetup->m_skidAngleFull - m_pSetup->m_skidAngleStart;
	m_inverseSkidAngleRange = 0.0f;
	if (range != 0.0f)
	{
		m_inverseSkidAngleRange = 1.0f / range;
	}
}

void CarWheel::Reset()
{
	m_maxRotations = kUnlimited;
	SlVec(cXAxis).Store(m_contactSide);
	m_minRotations = -kUnlimited;
	SlVec(cZAxis).Store(m_rollAxis);
	m_acceleration = 0.0f;
	m_velocity = 0.0f;
	m_rollScale = 0.0f;
	m_contactSpeed = 0.0f;
	SlVec(g_SlVector4_Zero).Store(m_slideDirection);
	m_forwardSpeed = 0.0f;
	m_locked = 0;
	m_previousForwardSpeed = 0.0f;
	m_upright = 1;
	m_sideSpeed = 0.0f;
	m_surface = 0;
	m_load = 0.0f;
	m_surfaceType = 0;
	m_sideForce = 0.0f;
	m_surfaceAssumed = 0;
	m_forwardForce = 0.0f;
	m_unlimitedSideForce = 0.0f;
	m_unlimitedForwardForce = 0.0f;
	m_forwardForceLimit = 0.0f;
	m_sideForceLimit = 0.0f;
	m_rollAngle = 0.0f;
	m_slipAngle = 0.0f;
	m_zeroSlipAngle = 0.0f;
	m_slipRatio = 0.0f;
	m_maxVelocityForAids = kUnlimited;
	m_minVelocityForAids = 1.1754944e-37f;
	m_camberAngle = 0.0f;
	m_frictionScale = 1.0f;
	m_forwardFriction = 1.0f;
	m_sideFriction = 1.0f;
	m_forwardGripMul = 1.0f;
	m_sideGripMul = 1.0f;
	m_gripScale = 1.0f;
	m_lowSpeedSlip = 0.0f;
	m_unknown90 = 0.0f;
	m_maxSideForce = 0.0f;
	m_maxForwardForce = 0.0f;
	m_slideSkid = 0.0f;
	m_spinSkid = 0.0f;
	m_slideGrip = 0.0f;
	m_steerAngle = 0.0f;
	m_angle = 0.0f;
	m_handbrake = 0.0f;
	m_brake = 0.0f;
	m_driveTorque = 0.0f;
	m_driveInertia = 0.0f;
	m_peakInertiaMix = 0.0f;
	m_peakInertia = 0.0f;
	m_brakeTorque = 0.0f;
	m_handbrakeTorque = 0.0f;
	m_surfacePhase = 0.0f;
	m_surfaceHeight = 0.0f;
	SlVec(g_SlVector4_Zero).Store(m_contactPoint);
	SlVec(g_SlVector4_Zero).Store(m_sideForcePosition);
	SlVec(g_SlVector4_Zero).Store(m_forwardForcePosition);
	SlVec(g_SlVector4_Zero).Store(m_up);
	SlVec(g_SlVector4_Zero).Store(m_groundVelocity);
	SlVec(g_SlVector4_Zero).Store(m_groundAngularVelocity);
	SlVec(g_SlVector4_Zero).Store(m_pointVelocity);
	m_minAntiRoll = 0.0f;
	m_pContactBody = 0;
	m_minAntiPitch = 0.0f;
	CalcTyreDirection();
}

float CarWheel::SetContact(const SlSimdMath::SlVector4& normal, const SlSimdMath::SlVector4& point, SlBody* body, unsigned int surface, unsigned int surfaceType, float dt)
{
	m_contactPoint = point;
	m_up = normal;
	m_pContactBody = body;
	m_surface = surface;
	m_surfaceType = surfaceType;
	if (m_pSurfaceFunction != 0)
	{
		WheelSurfaceInput input;
		input.m_phase = m_surfacePhase;
		input.m_phaseRate = m_pSetup->m_surfacePhaseRate;
		input.m_dt = dt;
		const SlVec velocity(m_pBody->m_velocity.m_linear);
		input.m_speed = Sqrt(Dot3(velocity, velocity)).X();
		input.m_surface = surface;
		input.m_surfaceType = surfaceType;
		WheelSurfaceResult result;
		m_pSurfaceFunction(input, result);
		m_surfacePhase = result.m_phase;
		m_frictionScale = result.m_friction;
		m_surfaceHeight = result.m_height;
		(SlVec::Splat(m_surfaceHeight) * SlVec(m_up) + SlVec(m_contactPoint)).Store(m_contactPoint);
	}
	else
	{
		m_frictionScale = 1.0f;
		m_surfaceHeight = 0.0f;
	}
	if (body == 0)
	{
		SlVec(g_SlVector4_Zero).Store(m_groundVelocity);
		SlVec(g_SlVector4_Zero).Store(m_groundAngularVelocity);
	}
	else
	{
		const SlVec spin = Cross3(SlVec(body->m_velocity.m_angular), SlVec(m_contactPoint) - SlVec(body->m_shapeTransform.row[3]));
		spin.Store(m_groundVelocity);
		(spin + SlVec(body->m_velocity.m_linear)).Store(m_groundVelocity);
		m_groundAngularVelocity = body->m_velocity.m_angular;
	}
	CalcTyreVelocity();
	CalcZeroSlipAngle();
	return m_surfaceHeight;
}

// the contact's velocity against the ground, kept in the ground plane: its direction and speed
void CarWheel::CalcTyreVelocity()
{
	const SlBody* const body = m_pBody;
	const SlVec spin = Cross3(SlVec(body->m_velocity.m_angular), SlVec(m_contactPoint) - SlVec(body->m_shapeTransform.row[3]));
	spin.Store(m_pointVelocity);
	(spin + SlVec(body->m_velocity.m_linear)).Store(m_pointVelocity);
	if (m_pContactBody != 0)
	{
		(SlVec(m_pointVelocity) - SlVec(m_groundVelocity)).Store(m_slideDirection);
	}
	else
	{
		m_slideDirection = m_pointVelocity;
	}
	const SlVec up(m_up);
	const SlVec along = Dot3Splat(up, SlVec(m_slideDirection)) * up;
	(SlVec(m_slideDirection) - along).Store(m_slideDirection);
	m_contactSpeed = 0.0f;
	if (kMinSlideSpeedSq < LengthSq3(SlVec(m_slideDirection)).X())
	{
		const SlVec slide(m_slideDirection);
		const SlVec lengthSq = LengthSq3(slide);
		const SlVec scale = SplatX(InvLength(lengthSq));
		m_contactSpeed = (lengthSq * scale).X();
		(slide * scale).Store(m_slideDirection);
		return;
	}
	m_slideDirection = m_pBody->m_shapeTransform.row[2];
}

void CarWheel::CalcAndApplyForces(float dt, float)
{
	if (m_pBody == 0)
	{
		return;
	}
	if (m_active == 0)
	{
		m_surface = 0;
		return;
	}
	UpdateEffectiveInertia();
	CalcTyreDirection();
	CalcTyreVelContributions();
	CalcInputTorques(dt);
	m_slipAngle = m_surface != 0 ? SignedAngle(m_rollAxis, m_slideDirection, m_sideSpeed) : 0.0f;
	CalcSlipRatio(dt);
	CalcTyreFriction();
	CalcTyreCurveAndForces();
	// not in the original, which stopped the slip in one step (1 / dt): in 1/60 s at any rate, the same force for the same
	// slip. A limit of one tick allowed up to 4 times the force at small slips: more grip, quicker starts and a sharper
	// turn-in than the original
	const float kSlipRate = 60.0f;
	CalcForceStability(kSlipRate);
	ApplyForces(dt);
}

// the axle from the steering and the camber in the body's frame, the camber against the ground
void CarWheel::CalcTyreDirection()
{
	const float s = sinf(m_angle);
	const float c = cosf(m_angle);
	const SlVec local = Normalise3(SlVec(c * m_cosCamber, m_sinCamber, -s, 0.0f));
	const SlVector4 axis = (SplatY(local) * SlVec(m_pBody->m_shapeTransform.row[1]) + SplatX(local) * SlVec(m_pBody->m_shapeTransform.row[0])) +
		SplatZ(local) * SlVec(m_pBody->m_shapeTransform.row[2]);
	float camber;
	if (m_surface == 0)
	{
		camber = -m_camber;
	}
	else
	{
		m_camberAngle = 0.0f;
		float sine = Dot3(SlVec(m_up), SlVec(axis)).X();
		if (sine < -1.0f)
		{
			sine = -1.0f;
		}
		else if (sine > 1.0f)
		{
			sine = 1.0f;
		}
		camber = asinf(sine);
	}
	m_camberAngle = camber;
	InternalCalcTyreDirection(axis, m_up, m_rollAxis, m_contactSide);
}

void CarWheel::CalcTyreVelContributions()
{
	m_previousForwardSpeed = m_forwardSpeed;
	const SlVec slide(m_slideDirection);
	m_forwardSpeed = Dot3(SlVec(m_rollAxis), slide).X() * m_contactSpeed;
	m_sideSpeed = Dot3(SlVec(m_contactSide), slide).X() * m_contactSpeed;
}

// the brakes, the handbrake, the rolling resistance and the drive torque on the wheel's speed; the
// wheel locks when the brakes stop it (the ABS limits the brake to the aids' least speed)
void CarWheel::CalcInputTorques(float dt)
{
	const float velocity = m_velocity;
	const CarWheelSetup* const setup = m_pSetup;
	const float step = m_inverseEffectiveInertia * dt;
	const float brakeTorque = m_brake * setup->m_mFBrakeTorque;
	m_brakeTorque = brakeTorque;
	float brake = step * brakeTorque;
	const float handbrake = m_handbrake * setup->m_mFHandbrakeTorque;
	m_contactFlags &= ~kContact_BrakeLocked;
	m_handbrakeTorque = handbrake;
	const float handbrakeChange = handbrake * step;
	const float driveChange = m_driveTorque * step;
	if (m_forwardSpeed >= 4.0f || m_forwardSpeed <= -4.0f)
	{
		const bool reversing = m_forwardSpeed < 0.0f;
		if ((m_contactFlags & kContact_OnGround) != 0)
		{
			float room;
			if (reversing)
			{
				room = m_minVelocityForAids - velocity;
			}
			else
			{
				room = velocity - m_minVelocityForAids;
			}
			room = room > 0.0f ? room : 0.0f;
			if (room < brake)
			{
				m_contactFlags |= kContact_BrakeLocked;
				brake = room;
			}
		}
	}
	const float rolling = (velocity < 0.0f ? 0.0f : (velocity > 1.0f ? 1.0f : velocity));
	const float resistance = setup->m_mFRollingResistanceForce;
	const float radius = setup->m_mFWheelRadiusLogic;
	m_locked = 0;
	float torque = handbrakeChange + brake + resistance * rolling * radius * step;
	if (velocity > 0.0f)
	{
		torque = torque * -1.0f;
	}
	else if (velocity == 0.0f)
	{
		// (the original's 0.05 a step, as a change of speed a second)
		const float kLockAcceleration = 3.0f;
		if (fabsf(torque) > kLockAcceleration * dt)
		{
			m_locked = 1;
		}
		torque = 0.0f;
	}
	float next = torque + driveChange + velocity;
	if ((next < 0.0f && velocity > 0.0f) || (next > 0.0f && velocity < 0.0f))
	{
		m_locked = 1;
		next = 0.0f;
	}
	m_velocity = next;
	if (next < m_minRotations)
	{
		m_velocity = m_minRotations;
		return;
	}
	if (m_maxRotations < next)
	{
		next = m_maxRotations;
	}
	m_velocity = next;
}

// the wheel speeds that keep the slip ratio within the curve's peak (the aids' limits)
void CarWheel::CalculateMinAndMaxVelsForAids()
{
	const float peak = m_pTyreModel->m_pCurve->m_peakSlipRatio;
	const float below = 1.0f - peak;
	if (below > 0.0f)
	{
		m_maxVelocityForAids = m_forwardSpeed / below;
	}
	const float above = peak + 1.0f;
	if (above > 0.0f)
	{
		m_minVelocityForAids = m_forwardSpeed / above;
	}
	m_maxVelocityForAids = m_inverseRadius * m_maxVelocityForAids;
	m_minVelocityForAids = m_inverseRadius * m_minVelocityForAids;
}

// the slip angle the body's own heading gives (its x axis as the axle)
void CarWheel::CalcZeroSlipAngle()
{
	if (m_surface != 0)
	{
		SlVector4 side;
		SlVector4 forward;
		InternalCalcTyreDirection(m_pBody->m_shapeTransform.row[0], m_up, forward, side);
		const float across = m_contactSpeed * Dot3(SlVec(m_slideDirection), SlVec(side)).X();
		m_zeroSlipAngle = SignedAngle(forward, m_slideDirection, -across);
		return;
	}
	m_zeroSlipAngle = 0.0f;
}

void CarWheel::CalcSlipRatio(float dt)
{
	const float wheelSpeed = m_pSetup->m_mFWheelRadiusLogic * m_velocity;
	float ratio;
	if (m_surface == 0)
	{
		ratio = 0.0f;
		m_lowSpeedSlip = 0.0f;
	}
	else if (!(fabsf(m_forwardSpeed) <= 5.0f) && fabsf(wheelSpeed) > 5.0f)
	{
		m_lowSpeedSlip = 0.0f;
		ratio = wheelSpeed - m_forwardSpeed;
		if (wheelSpeed > m_forwardSpeed)
		{
			ratio = ratio / wheelSpeed;
		}
		else
		{
			ratio = ratio / m_forwardSpeed;
		}
	}
	else
	{
		if ((m_previousForwardSpeed < 0.0f && !(m_forwardSpeed <= 0.0f)) || (!(m_previousForwardSpeed <= 0.0f) && m_forwardSpeed < 0.0f))
		{
			m_lowSpeedSlip = m_lowSpeedSlip * -0.2f;
		}
		// (the original's "slip += (gap * kRelaxation - slip * settling) * dt")
		const float kRelaxation = 10.989011f;
		const float gap = m_forwardSpeed < 0.0f ? wheelSpeed - m_forwardSpeed : m_forwardSpeed - wheelSpeed;
		const float settling = fabsf(m_forwardSpeed) * kRelaxation;
		const float time = settling > 0.001f ? SeTickRate::FractionOfRate(settling, dt) / settling : dt;
		const float slip = (gap * kRelaxation - m_lowSpeedSlip * settling) * time + m_lowSpeedSlip;
		m_lowSpeedSlip = slip;
		m_lowSpeedSlip = (slip < -1.0f ? -1.0f : (slip > 1.0f ? 1.0f : slip));
		ratio = -m_lowSpeedSlip;
	}
	ratio = fabsf(ratio);
	if (!(m_forwardSpeed < wheelSpeed))
	{
		ratio = -ratio;
	}
	ratio = (ratio < -1.0f ? -1.0f : (ratio > 1.0f ? 1.0f : ratio));
	if (m_slipRatio * ratio < 0.0f)
	{
		m_slipRatio = 0.0f;
		return;
	}
	m_slipRatio = ratio;
}

void CarWheel::CalcTyreFriction()
{
	const CarWheelSetup* const setup = m_pSetup;
	const float forwardMul = setup->m_mFFwdFrictionMulBrake * m_brake + (1.0f - m_brake) * setup->m_mFFwdFrictionMul;
	m_forwardFriction = forwardMul * m_frictionScale;
	const float forwards = static_cast<float>(m_velocity > 0.0f);
	float sideMul;
	if (forwards * m_frictionScale != 0.0f)
	{
		sideMul = setup->m_mFSideFrictionMul;
	}
	else
	{
		sideMul = setup->m_mFSideFrictionMulReverse;
	}
	m_sideFriction = sideMul;
}

// the tyre model's forces for the slip (a locked wheel's against the sliding), scaled by the
// frictions and the grip multipliers
void CarWheel::CalcTyreCurveAndForces()
{
	if (m_surface == 0 || m_load <= 0.0f)
	{
		m_sideForce = 0.0f;
		m_forwardForce = 0.0f;
		m_maxForwardForce = 0.0f;
		m_maxSideForce = 0.0f;
	}
	else
	{
		const float radius = m_pSetup->m_mFWheelRadiusLogic;
		const float velocity = m_velocity;
		m_pTyreModel->m_input.m_camber = m_camberAngle;
		m_pTyreModel->m_input.m_load = m_load;
		m_pTyreModel->m_input.m_slipAngle = m_slipAngle;
		m_pTyreModel->m_input.m_slipRatio = m_slipRatio;
		CarTyreModel* model = m_pTyreModel;
		model->m_input.m_forwardSpeed = m_forwardSpeed;
		model->m_input.m_wheelSpeed = radius * velocity;
		model->Calculate();
		model = m_pTyreModel;
		m_sideForce = model->m_sideForce;
		m_forwardForce = model->m_forwardForce;
		if (m_locked != 0)
		{
			const float side = -m_sideSpeed;
			const float forward = -m_forwardSpeed;
			const float speed = sqrtf(side * side + forward * forward);
			if (speed != 0.0f)
			{
				const float scale = sqrtf(m_sideForce * m_sideForce + m_forwardForce * m_forwardForce) / speed;
				m_sideForce = scale * side;
				m_forwardForce = scale * forward;
			}
		}
		m_maxForwardForce = model->m_peakForwardForce * m_sideFriction;
		m_maxSideForce = model->m_peakSideForce * m_forwardFriction;
		m_maxForwardForce = m_maxForwardForce * m_forwardGripMul;
		m_forwardForce = m_forwardForce * m_forwardGripMul;
		m_maxSideForce = m_sideGripMul * m_maxSideForce;
		m_sideForce = m_sideGripMul * m_sideForce;
	}
	if (fabsf(m_sideSpeed) < 1.0f)
	{
		m_sideForce = fabsf(m_sideSpeed) * m_sideForce;
	}
	m_forwardForce = m_forwardFriction * m_forwardForce;
	const float side = m_sideFriction * m_sideForce;
	m_sideForce = side;
	m_unlimitedSideForce = side;
	m_unlimitedForwardForce = m_forwardForce;
}

// the forces kept within what stops the contact's slip at a rate a second (scaled by the roll scale)
void CarWheel::CalcForceStability(float slipRate)
{
	if (m_rollScale != 0.0f)
	{
		const float gain = m_forwardFriction * m_stabilityInertia * slipRate;
		const float curveSlip = fabsf(m_pTyreModel->m_pCurve->m_inversePeakSlipRatio * m_slipRatio);
		const float wheelSlip = fabsf(m_pSetup->m_mFWheelRadiusLogic * m_velocity - m_forwardSpeed) * m_stabilityInertia;
		const float slip = wheelSlip > curveSlip ? wheelSlip : curveSlip;
		m_forwardForceLimit = fabsf(slip * gain) * m_rollScale;
		m_sideForceLimit = fabsf(m_sideSpeed) * m_impulseDenominator * slipRate * m_rollScale;
	}
	else
	{
		m_sideForceLimit = fabsf(m_sideForce);
		m_forwardForceLimit = fabsf(m_forwardForce);
	}
	const float sideSign = m_sideForce > 0.0f ? 1.0f : -1.0f;
	float side = fabsf(m_sideForce);
	if (!(side < m_sideForceLimit))
	{
		side = m_sideForceLimit;
	}
	m_sideForce = side * sideSign;
	float forwardSign = 1.0f;
	if (m_forwardForce < 0.0f)
	{
		forwardSign = -1.0f;
	}
	float forward = fabsf(m_forwardForce);
	if (!(forward < m_forwardForceLimit))
	{
		forward = m_forwardForceLimit;
	}
	m_forwardForce = forward * forwardSign;
}

// the skid amounts (the effects): sliding past the setup's skid angle, spinning past the peak slip
void CarWheel::CalcSkidRatio()
{
	const CarTyreCurveBase* const curve = m_pTyreModel->m_pCurve;
	m_spinSkid = (fabsf(m_slipRatio * 0.5f) - curve->m_peakSlipRatio) * curve->m_inversePeakSlipRatio;
	m_slideSkid = 0.0f;
	if (m_inverseSkidAngleRange > 0.0f)
	{
		m_slideSkid = (fabsf(m_slipAngle) * kRadiansToDegrees - m_pSetup->m_skidAngleStart) * m_inverseSkidAngleRange * m_gripScale;
	}
	m_spinSkid = (m_spinSkid < m_slideGrip ? m_slideGrip : (m_spinSkid > 1.0f ? 1.0f : m_spinSkid));
	m_slideSkid = (m_slideSkid < m_slideGrip ? m_slideGrip : (m_slideSkid > 1.0f ? 1.0f : m_slideSkid));
	if (fabsf(m_sideSpeed) < 1.0f)
	{
		m_slideSkid = 0.0f;
	}
	if (fabsf(m_forwardSpeed) < 1.0f && fabsf(m_velocity) < 1.0f)
	{
		m_spinSkid = 0.0f;
	}
}

// the forces on the body at the contact, lifted towards the centre by the anti roll / anti pitch;
// the forward force's torque on the wheel's speed unless it is locked
void CarWheel::ApplyForces(float dt)
{
	const CarWheelSetup* const setup = m_pSetup;
	const float antiPitch = m_minAntiPitch > setup->m_suspension.m_mFAntiPitch ? m_minAntiPitch : setup->m_suspension.m_mFAntiPitch;
	const float antiRoll = m_minAntiRoll > setup->m_suspension.m_mFAntiRoll ? m_minAntiRoll : setup->m_suspension.m_mFAntiRoll;
	const SlVec arm = SlVec(m_contactPoint) - SlVec(m_pBody->m_shapeTransform.row[3]);
	arm.Store(m_sideForcePosition);
	arm.Store(m_forwardForcePosition);
	const SlVec up(m_up);
	const SlVec height = Dot3Splat(SlVec(m_sideForcePosition), up);
	(SlVec(m_sideForcePosition) - SlVec::Splat(antiRoll) * height * up).Store(m_sideForcePosition);
	(SlVec(m_forwardForcePosition) - SlVec::Splat(antiPitch) * height * SlVec(m_up)).Store(m_forwardForcePosition);
	if (m_upright != 0 && m_surface != 0 && (m_forwardForce != 0.0f || m_sideForce != 0.0f))
	{
		m_pBody->AddWorldForce(SlVector4(SlVec::Splat(m_forwardForce) * SlVec(m_rollAxis)), m_forwardForcePosition);
		m_pBody->AddWorldForce(SlVector4(SlVec::Splat(m_sideForce) * SlVec(m_contactSide)), m_sideForcePosition);
	}
	if (m_locked == 0)
	{
		const float torque = m_forwardForce * m_pSetup->m_mFWheelRadiusLogic;
		m_acceleration = -torque * m_inverseEffectiveInertia;
		Integrate(dt);
	}
	CalcSkidRatio();
}

void CarWheel::UpdateGfxRotation(float dt)
{
	const float angle = m_velocity * dt + m_rollAngle;
	m_rollAngle = angle;
	if (angle != angle)
	{
		m_rollAngle = g_SlSharedFloat_0_3;
	}
	if (m_rollAngle <= -kTwoPi || kTwoPi <= m_rollAngle)
	{
		m_rollAngle = static_cast<float>(fmod(static_cast<double>(m_rollAngle), static_cast<double>(kTwoPi)));
	}
	if (!(m_rollAngle < 0.0f))
	{
		return;
	}
	m_rollAngle = m_rollAngle + kTwoPi;
}

// the surface callback the CarPhysics constructor gives every wheel: the phase advanced by the
// speed, full friction, no height
void DefaultSurfaceFunction(const WheelSurfaceInput& input, WheelSurfaceResult& result)
{
	result.m_height = 0.0f;
	result.m_phase = input.m_phaseRate * input.m_speed * input.m_dt + input.m_phase;
	result.m_friction = 1.0f;
	result.m_reserved = 0.0f;
}
