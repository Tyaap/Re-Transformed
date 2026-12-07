// The boat's outboard motor. Its water test (at the setup's force position) gives the water frame
// there: the normal, forward across the boat's right axis and right. The steer turns the thrust
// direction about the boat's up axis, limited above walking pace so that the angle between the
// velocity and the water's forward stays within the controls' turn angle; the rudder keeps the
// unreduced angle. The engine's torque (between the engine brake and the setup's torque, by the
// throttle above idle) drives the engine speed, the clutch (slipping below the auto clutch revs)
// couples it through the gear to the propeller, and the propeller's slip against the water gives its
// force (the setup's slip curve, by the water density), which drags the propeller back. The thrust
// is applied split along the boat's axes: across at the anti roll point and along at the anti pitch
// point (the force position lowered towards the boat's centre by those amounts). The brake pushes
// back along the water (and reverses, steering, when slow with no throttle); the rudder drags
// against the water across it.
//
// Calling conventions: whole-program optimisation passes the motor in a register and drops the unused
// time steps; written as ordinary members (differs by design).
#include "SlMemory/Common/SlMemory.h"
#include "BoatControlsSetup.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Boat/SlBoatOutboardMotor.h"
#include "SlPhysics/Common/Boat/SlBoatSetup.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuaternionSimd.h"
#include "BoatDrag.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimdFloat.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlMathsConstants.h"

class BoatPhysicsWaterTest;

using namespace SlSimdMath;

namespace
{
	const float kRpmToRadiansPerSecond = 0.10471971f;         // 2 pi / 60
	const float kRadiansPerSecondToRpm = 9.549296f;
}

void BoatOutboardMotor::Reset()
{
	const SlVec zero = SlVec::Zero();
	zero.Store(m_forceOffset);
	zero.Store(m_forcePosition);
	zero.Store(m_velocity);
	zero.Store(m_thrustDirection);
	zero.Store(m_rudderSide);
	zero.Store(m_rudderForce);
	zero.Store(m_thrustForce);
	zero.Store(m_brakeForce);
	SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(m_waterNormal);
	SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(m_waterUp);
	SlVec(1.0f, 0.0f, 0.0f, 0.0f).Store(m_waterRight);
	m_steer = 0.0f;
	m_depth = 0.0f;
	m_throttle = 0.0f;
	SlVec(0.0f, 0.0f, 1.0f, 0.0f).Store(m_waterForward);
	m_brake = 0.0f;
	m_noRudder = 0;
	m_steerReduction = 0.0f;
	m_applyForces = 0;
	m_tilt = 0.0f;
	m_fullAntiRoll = 0;
	m_propWaterSpeed = 0.0f;
	m_fullAntiPitch = 0;
	m_waterSpeed = 0.0f;
	m_propSlip = 0.0f;
	m_propSlipRatio = 0.0f;
	m_propForce = 0.0f;
	m_propSpeed = 0.0f;
	m_steerAngle = 0.0f;
	m_rudderAngle = 0.0f;
	m_thrustMul = 1.0f;
	m_torqueMul = 1.0f;
	m_boostTorqueMul = 1.0f;
	m_minAntiPitch = 0.0f;
	m_minAntiRoll = 0.0f;
	m_topSpeedMul = 1.0f;
	m_clutchSlip = 0.0f;
	m_engineSpeed = m_pSetup != 0 ? m_pSetup->m_mFEngineIdleRPM * kRpmToRadiansPerSecond : 0.0f;
	static_cast<WaterSurfacePropertiesBase&>(m_water).Reset();
}

// The distance one propeller turn moves the boat for a speed (mph) at the most revs.
float BoatOutboardMotor::CalculatePitchFromSpeed(float speed) const
{
	const float pitchPerMinute = speed * kMphToMetresPerSecond * m_pSetup->m_mFEngineGearRatio * 60.0f;
	return pitchPerMinute / m_pSetup->m_mFEngineMaxRPM;
}

void BoatOutboardMotor::UpdateSetup(BoatPhysicsWaterTest* waterTest, SlSimdMath::SlSimdFloat* radius, WaterSurfaceProperties** properties)
{
	m_pWaterTest = waterTest;
	const BoatOutboardMotorSetup* setup = m_pSetup;
	m_propPitch = CalculatePitchFromSpeed(setup->m_mFTopSpeed);
	CalculateIdleThrottle();
	setup = m_pSetup;
	const float inverseGear = setup->m_mFEngineGearRatio > 0.0f ? 1.0f / setup->m_mFEngineGearRatio : 0.0f;
	m_inverseGearRatio = inverseGear;
	// the boat speed at the most revs: the pitch scaled per revolution, per minute, then per second
	const float perRevolution = m_topSpeedMul * m_propPitch;
	const float perMinute = perRevolution * setup->m_mFEngineMaxRPM;
	const float perSecond = perMinute * kPerMinute;
	m_topSpeed = inverseGear * perSecond;
	m_engineInertia = setup->m_mFEngineInertia;
	m_maxEngineSpeed = setup->m_mFEngineMaxRPM * kRpmToRadiansPerSecond;
	SlVec(SimdFloat(0.0f)).Store(*radius);
	*properties = &m_water;
}

void BoatOutboardMotor::CalcForces(float dt, const WaterSurfaceProperties& water)
{
	if (m_water.m_found == 0)
	{
		m_water = water;
	}
	UpdateTransform(dt);
	UpdateEngine(dt);
	UpdateProp(dt);
	ApplyForces(dt);
	m_steerReduction = 0.0f;
	m_applyForces = 1;
	m_fullAntiRoll = 0;
	m_fullAntiPitch = 0;
}

void BoatOutboardMotor::ApplyForces(float)
{
	const BoatOutboardMotorSetup* setup = m_pSetup;
	SlBody* body = m_pBody;
	const SlVec offset(m_forceOffset);
	const SlVec up(body->m_shapeTransform.row[1]);
	const SlVec height = Dot3Splat(offset, up);

	// the points the thrust's across and along parts act at: lowered towards the centre
	float antiRoll = 1.0f;
	if (m_fullAntiRoll == 0)
	{
		antiRoll = m_tilt <= setup->m_mFAntiRoll ? setup->m_mFAntiRoll : m_tilt;
		antiRoll = m_minAntiRoll <= antiRoll ? antiRoll : m_minAntiRoll;
	}
	float antiPitch = 1.0f;
	if (m_fullAntiPitch == 0)
	{
		antiPitch = m_tilt <= setup->m_mFAntiPitch ? setup->m_mFAntiPitch : m_tilt;
		antiPitch = m_minAntiPitch <= antiPitch ? antiPitch : m_minAntiPitch;
	}
	SlVector4 rollPoint;
	rollPoint = offset;
	SlVector4 pitchPoint;
	pitchPoint = offset;
	if (antiRoll != 0.0f)
	{
		rollPoint = offset - SlVec::Splat(antiRoll) * height * up;
	}
	if (antiPitch != 0.0f)
	{
		pitchPoint = offset - SlVec::Splat(antiPitch) * height * up;
	}

	// the brake: back along the water; slow and without throttle it reverses and steers
	m_braking = 0;
	if (0.0f < m_depth && 0.0f < m_brake)
	{
		const SlVec velocity(m_velocity);
		const SlVec normal(m_waterNormal);
		const SlVec along = velocity - Dot3Splat(velocity, normal) * normal;
		const SlVec zero = _mm_set_ss(0.0f);
		SlVec speed = Sqrt(Dot3(along, along));
		if (Dot3(along, SlVec(m_waterForward)).X() < zero.X())
		{
			speed = -speed;
		}
		if (speed.X() <= zero.X())
		{
			if (m_throttle < 0.1f)
			{
				if ((-(SlVec(_mm_set_ss(setup->m_mFReverseMaxSpeedMPH)) * SlVec(_mm_set_ss(kMphToMetresPerSecond)))).X() < speed.X())
				{
					(SlVec::Splat((0.0f - m_brake) * setup->m_mFBrakeForce) * SlVec(m_waterForward)).Store(m_brakeForce);
					if (m_applyForces != 0)
					{
						body->AddWorldForce(m_brakeForce);
					}
				}
				SlVector4 steer;
				steer = SlVec::Splat(setup->m_mFReverseSteerForce * m_steer) * SlVec(m_waterRight);
				m_pBody->AddWorldForce(steer, rollPoint);
				m_braking = 1;
			}
		}
		else if (SlVec(_mm_set_ss(2.0f)).X() <= speed.X() || m_throttle < 0.1f)
		{
			(SlVec::Splat((0.0f - m_brake) * setup->m_mFBrakeForce) * SlVec(m_waterForward)).Store(m_brakeForce);
			if (m_applyForces != 0)
			{
				body->AddWorldForce(m_brakeForce);
			}
		}
	}

	// the thrust, split along the boat's axes
	const SlVec thrust = SlVec::Splat(m_propForce) * SlVec(m_thrustDirection);
	thrust.Store(m_thrustForce);
	if (m_applyForces != 0)
	{
		body = m_pBody;
		const SlVec right(body->m_shapeTransform.row[0]);
		const SlVec bodyUp(body->m_shapeTransform.row[1]);
		const SlVec forward(body->m_shapeTransform.row[2]);
		SlVector4 across;
		across = Dot3Splat(thrust, right) * right;
		SlVector4 lift;
		lift = Dot3Splat(thrust, bodyUp) * bodyUp;
		SlVector4 push;
		push = Dot3Splat(thrust, forward) * forward * SlVec::Splat(m_thrustMul);
		body->AddWorldForce(across, rollPoint);
		m_pBody->AddWorldForce(lift, m_forceOffset);
		m_pBody->AddWorldForce(push, pitchPoint);
	}

	// the rudder's drag across it
	if (m_noRudder == 0)
	{
		setup = m_pSetup;
		const float maxSide = setup->m_mFRudderDragMaxSideSpeed;
		float side = Dot3(SlVec(m_velocity), SlVec(m_rudderSide)).X();
		side = side < -maxSide ? -maxSide : (maxSide < side ? maxSide : side);
		const SlVec drag = SlVec::Splat(-GetDragForceV(side, m_density, setup->m_mFRudderDragConstant)) * SlVec(m_rudderSide);
		drag.Store(m_rudderForce);
		if (m_applyForces != 0)
		{
			const SlVec right(m_waterRight);
			const SlVec normal(m_waterNormal);
			const SlVec forward(m_waterForward);
			SlVector4 across;
			across = Dot3Splat(drag, right) * right;
			SlVector4 lift;
			lift = Dot3Splat(drag, normal) * normal;
			SlVector4 push;
			push = Dot3Splat(drag, forward) * forward;
			m_pBody->AddWorldForce(across, rollPoint);
			m_pBody->AddWorldForce(lift, m_forceOffset);
			m_pBody->AddWorldForce(push, pitchPoint);
		}
	}
}

void BoatOutboardMotor::UpdateTransform(float)
{
	const BoatOutboardMotorSetup* const setup = m_pSetup;
	const SlBody* body = m_pBody;
	const SlVec point(setup->m_mVForcePosition);
	const SlVec offset = SplatY(point) * SlVec(body->m_shapeTransform.row[1]) + SplatX(point) * SlVec(body->m_shapeTransform.row[0]) +
		SplatZ(point) * SlVec(body->m_shapeTransform.row[2]);
	offset.Store(m_forceOffset);
	(SlVec(body->m_shapeTransform.row[3]) + offset).Store(m_forcePosition);

	// the water's frame at the motor
	m_waterNormal = ConstantAt(m_water.m_found != 0 ? static_cast<const void*>(&m_water.m_surfaceNormal) : &SlSimdMath::cYAxis);
	m_waterUp = ConstantAt(m_water.m_found != 0 ? static_cast<const void*>(&m_water.m_normal) : &SlSimdMath::cYAxis);
	const SlVec normal(m_waterNormal);
	Normalise3(Cross3(SlVec(body->m_shapeTransform.row[0]), normal)).Store(m_waterForward);
	Normalise3(Cross3(normal, SlVec(m_waterForward))).Store(m_waterRight);
	Normalise3(Cross3(SlVec(m_waterRight), normal)).Store(m_waterForward);
	m_depth = m_water.m_found != 0 ? m_water.m_depth : 0.0f;
	m_density = 0.0f < m_depth ? m_water.m_density : 1.2f;

	// the velocity at the motor through the water
	body = m_pBody;
	const SlVec spin = Cross3(SlVec(body->m_velocity.m_angular), SlVec(m_forceOffset));
	spin.Store(m_velocity);
	(spin + SlVec(body->m_velocity.m_linear)).Store(m_velocity);
	const SlVec flow = ConstantAt(m_water.m_found != 0 ? static_cast<const void*>(&m_water.m_flowAcross) : &g_SlVector4_Zero);
	flow.Store(m_flow);
	(SlVec(m_velocity) - flow).Store(m_velocity);

	// the steer angle, kept within the controls' turn angle of the velocity above walking pace
	const float maxSteer = m_pSetup->m_mFMaxSteerAngleDegs * kDegreesToRadians;
	if (m_noRudder == 0)
	{
		const float steer = -maxSteer * m_steer;
		m_steerAngle = steer;
		const float clamped = steer < -maxSteer ? -maxSteer : (maxSteer < steer ? maxSteer : steer);
		m_steerAngle = clamped;
		const SlVec velocity(m_velocity);
		const SlVec lengthSq = Dot3(velocity, velocity);
		const SlVec inverse = InvLength(lengthSq);
		const SlVec direction = SplatX(inverse) * velocity;
		const float speedMph = lengthSq.X() * inverse.X() * kMetresPerSecondToMph;
		if (speedMph > 2.0f)
		{
			const BoatControlsSetup* const controls = m_pSetup->m_pControls;
			const float turn = static_cast<float>(controls->m_maxTurnAngle.GetValue(speedMph) * static_cast<double>(kDegreesToRadians)) *
				((1.0f - m_throttle) * controls->m_mFMaxTurnAngleNoThrottleMul + m_throttle);
			float maxTurn = controls->m_maxTurnAngle.GetValue(0.0f) * kDegreesToRadians;
			if (turn < maxTurn)
			{
				maxTurn = turn;
			}
			const float cosine = Dot3(direction, SlVec(m_waterForward)).X();
			const float along = cosine < -1.0f ? -1.0f : (cosine > 1.0f ? 1.0f : cosine);
			const float across = Dot3(SlVec(m_waterRight), direction).X();
			const float slip = acosf(along) * across;
			if (maxTurn < slip + clamped)
			{
				const float limited = maxTurn - slip;
				m_steerAngle = limited;
				if (clamped < 0.0f && limited < 0.0f)
				{
					m_steerAngle = clamped < limited ? limited : clamped;
				}
			}
			else if (slip + clamped < -maxTurn)
			{
				const float limited = -maxTurn - slip;
				m_steerAngle = limited;
				if (0.0f < clamped && 0.0f < limited)
				{
					m_steerAngle = limited > clamped ? clamped : limited;
				}
			}
			const float angle = m_steerAngle;
			m_steerAngle = angle < -maxSteer ? -maxSteer : (maxSteer < angle ? maxSteer : angle);
		}
	}
	else
	{
		m_steerAngle = 0.0f;
	}
	m_rudderAngle = m_steerAngle;
	m_steerAngle = (1.0f - m_steerReduction) * m_steerAngle;

	// the thrust direction and the rudder turned about the boat's up axis
	body = m_pBody;
	if (m_steerAngle == 0.0f)
	{
		m_thrustDirection = body->m_shapeTransform.row[2];
	}
	else
	{
		SlVector4 rotation;
		rotation = QuaternionAxisAngle(SlVec(body->m_shapeTransform.row[1]), m_steerAngle * 0.5f);
		SlVec r0, r1, r2;
		QuaternionRows(rotation, r0, r1, r2);
		const SlVec v(body->m_shapeTransform.row[2]);
		(SplatY(v) * r1 + SplatX(v) * r0 + SplatZ(v) * r2).Store(m_thrustDirection);
	}
	if (m_rudderAngle == 0.0f)
	{
		m_rudderSide = body->m_shapeTransform.row[0];
	}
	else
	{
		SlVector4 rotation;
		rotation = QuaternionAxisAngle(SlVec(body->m_shapeTransform.row[1]), m_rudderAngle * 0.5f);
		SlVec r0, r1, r2;
		QuaternionRows(rotation, r0, r1, r2);
		const SlVec v(body->m_shapeTransform.row[0]);
		(SplatY(v) * r1 + SplatX(v) * r0 + SplatZ(v) * r2).Store(m_rudderSide);
	}

	// tilted out of the water: from 10 degrees, fully at 30
	float tilt = Dot3(SlVec(m_thrustDirection), SlVec(m_waterNormal)).X();
	const float rudderTilt = Dot3(SlVec(m_rudderSide), SlVec(m_waterNormal)).X();
	if (tilt < rudderTilt)
	{
		tilt = rudderTilt;
	}
	const float sine = tilt < -1.0f ? -1.0f : (tilt > 1.0f ? 1.0f : tilt);
	const float amount = (asinf(sine) - 0.17453292f) * 2.8647888f;
	m_tilt = amount < 0.0f ? 0.0f : (amount > 1.0f ? 1.0f : amount);
}

void BoatOutboardMotor::UpdateEngine(float dt)
{
	const BoatOutboardMotorSetup* const setup = m_pSetup;
	const float rpm = m_engineSpeed * kRadiansPerSecondToRpm;
	const float brakeTorque = rpm * kPerMinute * -fabsf(setup->m_mFEngineBrakeCoeff);
	const float maxTorque = setup->m_mFEngineTorque;

	// the clutch slips below the auto clutch revs (fully below the middle of the band above the minimum)
	m_clutchSlip = 0.0f;
	if (rpm < setup->m_mFEngineAutoClutchRPM)
	{
		m_clutchSlip = 1.0f;
		const float band = setup->m_mFEngineAutoClutchRPM - setup->m_mFEngineMinRPM;
		if (band > 0.0f)
		{
			const float half = band * 0.5f;
			const float over = (rpm - (setup->m_mFEngineMinRPM + half)) / half;
			m_clutchSlip = 1.0f - (over < 0.0f ? 0.0f : (over > 1.0f ? 1.0f : over));
		}
	}

	// the throttle above idle between the engine brake and the full torque
	const float pedal = m_throttle < 0.0f ? 0.0f : (m_throttle > 1.0f ? 1.0f : m_throttle);
	const float open = (1.0f - m_idleThrottle) * pedal + m_idleThrottle;
	const float throttle = open < 0.0f ? 0.0f : (open > 1.0f ? 1.0f : open);
	float torque = (maxTorque * m_torqueMul * m_boostTorqueMul - brakeTorque) * throttle + brakeTorque;
	const float inertia = setup->m_mFEngineInertia;
	m_engineInertia = inertia;
	const float invInertia = 1.0f / inertia;
	const float invDt = 1.0f / dt;
	const float maxSpeed = setup->m_mFEngineMaxRPM * kRpmToRadiansPerSecond;
	const float step = torque * dt * invInertia;
	const float next = step + m_engineSpeed;
	if (next > maxSpeed)
	{
		const float gap = maxSpeed - m_engineSpeed;
		torque = gap * inertia * invDt;
	}
	else if (next < 0.0f)
	{
		const float gap = 0.0f - m_engineSpeed;
		torque = gap * inertia * invDt;
	}
	const float speed = m_engineSpeed + torque * dt * invInertia;
	m_engineSpeed = speed;
	m_engineSpeed = speed > 0.0f ? speed : 0.0f;
	UpdateClutch(torque, 0.0f, dt);
}

// the engine and the propeller (through the gear) pulled towards each other's speed, unless the clutch
// slips; each moves by the share of the other's torque
void BoatOutboardMotor::UpdateClutch(float engineTorque, float propTorque, float dt)
{
	const BoatOutboardMotorSetup* const setup = m_pSetup;
	const float maxCoupling = setup->m_mFEngineTorque + setup->m_mFEngineTorque;
	const float step = dt / m_engineInertia;
	const float propEngineSpeed = setup->m_mFEngineGearRatio * m_propSpeed;
	float coupling = (1.0f - m_clutchSlip) * (propEngineSpeed - m_engineSpeed) * (1.0f / dt) * m_engineInertia;
	coupling = coupling < -maxCoupling ? -maxCoupling : (maxCoupling < coupling ? maxCoupling : coupling);
	float share = 0.5f;
	const float total = fabsf(propTorque) + fabsf(engineTorque);
	if (total > 0.0f)
	{
		share = fabsf(propTorque) / total;
	}
	m_engineSpeed = m_engineSpeed + share * coupling * step;
	const float propSpeed = propEngineSpeed - (1.0f - share) * coupling * step;
	m_propSpeed = propSpeed * m_inverseGearRatio;
}

void BoatOutboardMotor::CalculateIdleThrottle()
{
	const BoatOutboardMotorSetup* const setup = m_pSetup;
	const float torque = setup->m_mFEngineTorque * m_torqueMul * m_boostTorqueMul;
	const float brakeTorque = setup->m_mFEngineIdleRPM * kPerMinute * -fabsf(setup->m_mFEngineBrakeCoeff);
	m_idleThrottle = 0.0f;
	if (torque > brakeTorque)
	{
		m_idleThrottle = -brakeTorque / (torque - brakeTorque);
	}
}

void BoatOutboardMotor::UpdateProp(float dt)
{
	const SlVec velocity(m_velocity);
	m_waterSpeed = Sqrt(Dot3(velocity, velocity)).X();
	const BoatOutboardMotorSetup* setup = m_pSetup;
	const float pitch = m_propPitch * m_topSpeedMul;
	const float rpm = m_propSpeed * kRadiansPerSecondToRpm;
	const float waterPerMinute = pitch * rpm;
	m_propWaterSpeed = waterPerMinute * kPerMinute;
	const float inverseGear = setup->m_mFEngineGearRatio > 0.0f ? 1.0f / setup->m_mFEngineGearRatio : 0.0f;
	m_inverseGearRatio = inverseGear;
	const float perMinute = pitch * setup->m_mFEngineMaxRPM;
	const float perSecond = perMinute * kPerMinute;
	m_topSpeed = inverseGear * perSecond;
	CalcPropSlip();

	// the slip's force, and its drag on the propeller
	const float direction = m_propWaterSpeed < 0.0f ? -1.0f : 1.0f;
	const float sign = m_propSlip < 0.0f ? -1.0f : 1.0f;
	setup = m_pSetup;
	m_propForce = static_cast<float>(sign * direction * setup->m_mCPropSlipCurve.GetValue(fabsf(m_propSlip)) * m_density);
	const float drag = m_propForce * setup->m_mFPropDragMul;
	const float speed = m_propSpeed + dt * (-drag / m_engineInertia);
	m_propSpeed = speed;
	m_propSpeed = speed > 0.0f ? speed : 0.0f;
	UpdateClutch(0.0f, drag, dt);
}

void BoatOutboardMotor::CalcPropSlip()
{
	if (m_propWaterSpeed == 0.0f)
	{
		m_propSlip = 0.0f;
	}
	else if (m_waterSpeed < 0.0f)
	{
		m_propSlip = 1.0f;
	}
	else
	{
		m_propSlip = (m_propWaterSpeed - m_waterSpeed) / m_propWaterSpeed;
	}
	m_propSlip = m_propSlip < 0.0f ? 0.0f : (m_propSlip > 1.0f ? 1.0f : m_propSlip);

	// the slip within the curve's range, as a ratio of it
	const float range = m_pSetup->m_mCPropSlipCurve.m_fXMax;
	const float slip = m_propSlip < 0.0f ? 0.0f : (range < m_propSlip ? range : m_propSlip);
	m_propSlipRatio = slip;
	m_propSlipRatio = slip / range;
}

// the angle of the velocity at the motor (through the water when in it) across the boat, along the
// water: the steer that would not slip
float BoatOutboardMotor::GetAndCalcNoSlipSteerAngle() const
{
	const SlBody* const body = m_pBody;
	const SlVec point(m_pSetup->m_mVForcePosition);
	const SlVec offset = SplatY(point) * SlVec(body->m_shapeTransform.row[1]) + SplatX(point) * SlVec(body->m_shapeTransform.row[0]) +
		SplatZ(point) * SlVec(body->m_shapeTransform.row[2]);
	SlVec velocity = Cross3(SlVec(body->m_velocity.m_angular), offset) + SlVec(body->m_velocity.m_linear);
	if (m_depth > 0.0f)
	{
		velocity = velocity - SlVec(m_flow);
	}
	const SlVec up(body->m_shapeTransform.row[1]);
	const SlVec direction = Normalise3(velocity - Dot3Splat(velocity, up) * up);
	const float sine = Dot3(direction, SlVec(body->m_shapeTransform.row[0])).X();
	return static_cast<float>(asin(sine < -1.0f ? -1.0f : (sine > 1.0f ? 1.0f : sine)));
}
