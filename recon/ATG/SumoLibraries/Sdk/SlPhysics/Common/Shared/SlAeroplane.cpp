#include "SlAeroplane.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include <string.h>
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "SlBarrelRoll.h"
#include "SlStuntDirection.h"
#include "SlCollisionWorldClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "SlPhysicsArray.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SlPhysics/Common/Boat/SlBoatWaterTest.h"
#include "SlCore/Common/SlColour.h"
#include "SlPhysics/Common/Shared/ePlatformControlType.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "SlBodyTimeStepClass.h"
#include "SlPhysTransformRateClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SlPhysics/Common/Shared/SlAeroplaneUpAxisListener.h"
#include "SlPhysics/Common/Shared/SlAeroplaneUserCollisionListener.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"

void SlAeroplane::SetTopSpeedMul(float multiplier)
{
	m_multiplier = multiplier;
}

void SlAeroplane::UpdateSetup()
{
	SetupCollisionShape();
	float* const setup = &m_setup.m_general.m_inertia.X();
	if (setup != 0)
	{
		SlSimdMath::SlVec(setup).Store(&m_localInertia.X());
	}
	m_hasLocalInertia = setup != 0;
	SetMass(m_mass);
	SetMass(m_setup.m_general.m_mass);
	m_angularDamping = 0.0f;
	m_linearDamping = 0.0f;
	SlSimdMath::SlVec(m_setup.m_general.m_centerOfMass).Store(&m_shapeOffset.X());
	m_barrelRoll.m_stuntDistanceUp = m_setup.m_main.m_barrelRollStrafeDistUp;
	m_barrelRoll.m_stuntDistanceRoll = m_setup.m_main.m_barrelRollStrafeDist;
	// the other corners of the body's box mix the two setup rows lane by lane
	using namespace SlSimdMath;
	{
		const SlVec a(&m_setup.m_general.m_collisionBodyMin.X());
		const SlVec b(&m_setup.m_general.m_collisionBodyMax.X());
		Make4(a, SplatY(a), SplatZ(b), SplatW(a)).Store(&m_bodyCorners[0].X());
	}
	{
		const SlVec a(&m_setup.m_general.m_collisionBodyMin.X());
		const SlVec b(&m_setup.m_general.m_collisionBodyMax.X());
		Make4(b, SplatY(a), SplatZ(b), SplatW(a)).Store(&m_bodyCorners[1].X());
	}
	{
		const SlVec a(&m_setup.m_general.m_collisionBodyMin.X());
		const SlVec b(&m_setup.m_general.m_collisionBodyMax.X());
		Make4(b, SplatY(a), SplatZ(a), SplatW(a)).Store(&m_bodyCorners[2].X());
	}
}

SlSimdMath::SlMatrix4 g_SlMatrix4_Identity = { {
	SlSimdMath::SlVec(1.0f, 0.0f, 0.0f, 0.0f), SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f),
	SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f), SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f)
} };                                     // 0x00BC13B0
extern const SlSimdMath::SlVector4 g_SlVector4_YAxis(0.0f, 1.0f, 0.0f, 0.0f); // 0x00AA27A0

void SlAeroplane::Reset()
{
	SlBody::Reset();
	m_controls.Reset();
	m_slowDown.Reset();
	SlAeroplaneDrift* const drift = &m_drift;
	drift->Reset();
	m_barrelRoll.Reset();
	m_bulletCollision.Reset();
	m_worldUp = g_SlVector4_YAxis;
	m_unknown860 = 0.0f;
	m_multiplier = 1.0f;
	m_speed = 0.0f;
	m_climbPush = g_SlVector4_Zero;
	SlSimdMath::SlMat(g_SlMatrix4_Identity).Store(m_trackFrame);
	UpdateTrackUp(0.0f);
	m_climbLimit = m_setup.m_main.m_maxSpeed;
	m_controlType = ::ePlatformControlType_Default;
	m_trackRoll = 0.0f;
	m_trackPitch = 0.0f;
	m_speedFraction = 0.0f;
	m_rudder = 0.0f;
	m_elevator = 0.0f;
	m_stickX = 0.0f;
	m_stickY = 0.0f;
	memcpy(m_ray.m_name, "AeroplaneRay", 13);
}

void SlAeroplane::InitFromPhysicsBody(SlBody* body)
{
	Reset();
	SlBody::InitFromPhysicsBody(body);
	m_barrelRoll.Reset();
}

void SlAeroplane::OnAddToWorld()
{
	m_pWorld->Add(&m_ray);
	m_bulletCollision.m_pBody->m_pWorld->Add(&m_bulletCollision.m_ray);
}

void SlAeroplane::OnRemoveFromWorld()
{
	m_pWorld->Remove(&m_ray);
	m_bulletCollision.m_ray.m_pWorld->Remove(&m_bulletCollision.m_ray);
}

namespace
{
	const float kDampingTime = 60.0f;

	const double kAeroplaneDragMph = static_cast<double>(2.2367573f);

	const float kTrackUpEpsilon = 0.0001f;
}

void SlAeroplane::UpdateVelocity(float time)
{
	SlBody::UpdateVelocity(time);
	SlBody* const body = static_cast<SlBody*>(this);
	float damping = 1.0f - m_setup.m_main.m_angularDrag / kDampingTime;
	if (damping < 0.0f)
	{
		damping = 0.0f;
	}
	else if (1.0f < damping)
	{
		damping = 1.0f;
	}
	body->SetAngularVelocity(SlSimdMath::SlVector4(SlSimdMath::SlVec::Splat(damping) * SlSimdMath::SlVec(m_velocity.m_angular)));
}

void SlAeroplane::UpdatePosition(float time)
{
	using namespace SlSimdMath;
	SlVec push(&m_barrelRoll.m_positionOffset.X());
	push.Store(&m_climbPush.X());
	const SlVec up(&m_trackFrame.row[2].X());
	const float climb = Dot3(SlVec(m_velocity.m_linear), up).X();
	const float pushed = Dot3(up, push).X();
	const float total = pushed + climb;
	const float limit = m_climbLimit * kMphToMetresPerSecond;
	if (total >= limit)
	{
		push = push - SlVec::Splat(pushed) * up;
		const float over = pushed - (total - limit);
		const float left = over < 0.0f ? 0.0f : over;
		if (left > 0.0f)
		{
			push = push + SlVec::Splat(left) * up;
		}
		push.Store(&m_climbPush.X());
	}
	(SlVec(m_climbPush) + SlVec(m_correction.m_linear)).Store(&m_correction.m_linear.X());
	SlBody::UpdatePosition(time);
}

// The plane's body, then its collision ray and track ray, enter or leave the
// broadphase together.
void SlAeroplane::UpdateSAPVisibility(unsigned int visible)
{
	SlCollisionObject::UpdateSAPVisibility(visible);
	m_ray.UpdateSAPVisibility(visible);
	m_bulletCollision.m_ray.UpdateSAPVisibility(visible);
}

void SlMoveAxisTowards(float* value, float target, float speed, float restoreSpeed, float dt)
{
	float rate = speed;
	if (0.0f < *value && *value > target)
	{
		if (target < 0.0f)
		{
			const float past = -target;
			rate = past * restoreSpeed + (1.0f - past) * speed;
		}
		else
		{
			rate = restoreSpeed;
		}
	}
	else if (*value < 0.0f && target > *value)
	{
		if (target > 0.0f)
		{
			rate = target * restoreSpeed + (1.0f - target) * speed;
		}
		else
		{
			rate = restoreSpeed;
		}
	}
	SlMoveTowards(value, target, fabsf(rate) * dt);
}

// The plane's controls for this step: the pedals and the boost move towards their inputs. The
// stick (on the controllers with an octagonal gate, scaled out to fill it) is mapped from its
// circle to the square, shaped by the controller's power (or the tilt power) unless it is
// taken raw, and the rudder and elevator axes eased towards the result.
void PlaneControls::Update(float dt, ::ePlatformControlType controlType)
{
	m_throttleAxis = m_throttle;
	SlMoveTowards(&m_brakeAxis, m_brake, m_pSetup->m_brakeSpeed * dt);
	SlMoveTowards(&m_brakeScaleAxis, m_brakeScale, m_pSetup->m_brakeSpeed * dt);
	const float boostSpeed = m_boostAxis < m_boostActive ? m_pSetup->m_nitroSpeedIn : m_pSetup->m_nitroSpeedRestore;
	SlMoveTowards(&m_boostAxis, m_boostActive, boostSpeed * dt);

	float rudder = m_roll;
	float elevator = m_pitch;
	if (controlType == ::ePlatformControlType_WiiNunchuk || controlType == ::ePlatformControlType_WiiClassic)
	{
		if (fabsf(rudder) < 1.0f)
		{
			rudder *= m_pSetup->m_octagonCircleScale;
			if (rudder < -1.0f)
			{
				rudder = -1.0f;
			}
			else if (rudder > 1.0f)
			{
				rudder = 1.0f;
			}
		}
		if (fabsf(elevator) < 1.0f)
		{
			elevator *= m_pSetup->m_octagonCircleScale;
			if (elevator < -1.0f)
			{
				elevator = -1.0f;
			}
			else if (elevator > 1.0f)
			{
				elevator = 1.0f;
			}
		}
	}

	const float length = sqrtf(elevator * elevator + rudder * rudder);
	float angle = 0.0f;
	if (length > 0.0f)
	{
		const float cosine = rudder / length;
		angle = acosf(cosine < -1.0f ? -1.0f : (cosine > 1.0f ? 1.0f : cosine));
	}
	const float scaledX = fabsf(length * tanf(angle));
	angle = 0.0f;
	if (length > 0.0f)
	{
		const float cosine = elevator / length;
		angle = acosf(cosine < -1.0f ? -1.0f : (cosine > 1.0f ? 1.0f : cosine));
	}
	const float scaledY = fabsf(length * tanf(angle));

	float targetRudder;
	float targetElevator;
	if (scaledY < scaledX)
	{
		targetRudder = (rudder < 0.0f ? -1.0f : 1.0f) * scaledY;
		targetElevator = (elevator < 0.0f ? -1.0f : 1.0f) * length;
	}
	else
	{
		targetRudder = (rudder < 0.0f ? -1.0f : 1.0f) * length;
		targetElevator = (elevator < 0.0f ? -1.0f : 1.0f) * scaledX;
	}

	if (m_rawStick == 0)
	{
		float rudderPower = m_pSetup->m_rudderControlPowers[controlType];
		float elevatorPower = m_pSetup->m_elevatorControlPowers[controlType];
		if (m_steerMode != 0)
		{
			rudderPower = m_pSetup->m_tiltRudderPower;
			elevatorPower = m_pSetup->m_tiltElevatorPower;
		}
		const float rudderSign = targetRudder < 0.0f ? -1.0f : 1.0f;
		targetRudder = powf(fabsf(targetRudder), rudderPower) * rudderSign;
		const float elevatorSign = targetElevator < 0.0f ? -1.0f : 1.0f;
		targetElevator = powf(fabsf(targetElevator), elevatorPower) * elevatorSign;
	}

	SlMoveAxisTowards(&m_rudderAxis, targetRudder, m_pSetup->m_rudderSpeed, m_pSetup->m_rudderRestoreSpeed, dt);
	SlMoveAxisTowards(&m_elevatorAxis, targetElevator, m_pSetup->m_elevatorSpeed, m_pSetup->m_rudderRestoreSpeed, dt);
}

// The yaw force about the plane's yaw axis: the yaw rate (revolutions a minute, in radians per frame
// at 60 frames) by the speed (while drifting blended towards the speed the drift holds) and the turn
// curve at the speed ratio.
SlSimdMath::SlVector4 SlAeroplane::UpdateYaw(float dt)
{
	using SlSimdMath::SlVec;
	float speed = m_stickX + m_rudder;
	if (m_drift.m_state != AeroplaneDriftState_None)
	{
		speed = (1.0f - m_drift.m_speedBlend) * m_drift.m_driftSpeed + (m_stickX + m_rudder) * m_drift.m_speedBlend;
	}
	const float turn = m_setup.m_main.m_maxSpeedTurnMod.GetValue(m_speedFraction);
	const float rate = static_cast<float>(m_setup.m_main.m_yawRate * static_cast<double>(0.10471971f) * 60.0 * dt * speed);
	SlSimdMath::SlVector4 result;
	(SlVec::Splat(turn * rate) * SlVec(m_yawAxis)).Store(result);
	return result;
}

// The plane's pitch and roll against the track frame (radians): the pitch from the forward axis
// against the track's up, the roll from the plane's up seen along the track.
void SlAeroplane::UpdateTrackAngles()
{
	using namespace SlSimdMath;
	const SlVec trackUp(&m_trackFrame.row[1].X());
	const float sinePitch = static_cast<float>(Dot3(SlVec(m_bodyTransform.row[2]), trackUp).X() * -1.0);
	const float clampedPitch = sinePitch < -1.0f ? -1.0f : (sinePitch > 1.0f ? 1.0f : sinePitch);
	m_trackPitch = static_cast<float>(asin(clampedPitch));
	const SlVec trackForward(&m_trackFrame.row[2].X());
	const SlVec up(&m_bodyTransform.row[1].X());
	const SlVec seen = Normalise3(up - SlVec::Splat(Dot3(up, trackForward).X()) * trackForward);
	const float cosineRoll = Dot3(trackUp, seen).X();
	const float side = Dot3(SlVec(m_trackFrame.row[0]), seen).X();
	const float clampedRoll = !(cosineRoll < -1.0f) ? (cosineRoll > 1.0f ? 1.0f : cosineRoll) : -1.0f;
	const float roll = static_cast<float>(acos(clampedRoll));
	m_trackRoll = roll;
	const float sign = side < 0.0f ? -1.0f : 1.0f;
	m_trackRoll = -sign * roll;
}

// The thrust along the forward axis: the throttle (at least the assist) and the boost, cut back to
// what holds the speed at the climb limit (or the slow down's speed) and raised to what holds the
// minimum speed; well under the minimum the throttle is full.
void SlAeroplane::ApplyThrust()
{
	using SlSimdMath::SlVec;
	float limit = m_climbLimit;
	if (m_slowDown.m_duration > 0.0f)
	{
		limit = limit < m_slowDown.m_minSpeed ? limit : m_slowDown.m_minSpeed;
	}
	const float thrust = m_setup.m_main.m_thrust;
	float boost = (1.0f - m_controls.m_boostAxis) + m_controls.m_boostAxis * m_setup.m_main.m_boostMultiplier;
	float throttle = m_controls.m_throttleAxis > m_controls.m_throttleAssist ? m_controls.m_throttleAxis : m_controls.m_throttleAssist;
	if (m_speed > limit)
	{
		const float needed = static_cast<float>(pow(limit, m_setup.m_main.m_accelerationRate)) * m_thrustSpeedScale;
		const float ratio = thrust != 0.0f ? needed / thrust : 0.0f;
		if (ratio < throttle)
		{
			throttle = thrust != 0.0f ? needed / thrust : 0.0f;
		}
		boost = 0.0f;
	}
	else if (m_speed < m_setup.m_main.m_minSpeed)
	{
		const float needed = static_cast<float>(pow(m_setup.m_main.m_minSpeed, m_setup.m_main.m_accelerationRate)) * m_thrustSpeedScale;
		const float ratio = thrust != 0.0f ? needed / thrust : 0.0f;
		if (throttle < ratio)
		{
			throttle = thrust != 0.0f ? needed / thrust : 0.0f;
		}
		if (m_speed < m_setup.m_main.m_minSpeed * 0.75f)
		{
			throttle = 1.0f;
		}
	}
	const float force = m_setup.m_main.m_thrust * throttle * boost;
	if (IsDynamic())
	{
		(SlVec(m_force) + SlVec::Splat(force) * SlVec(m_shapeTransform.row[2])).Store(m_force);
	}
}

// The roll force about the plane's roll axis: the stick (its size to the power 1.5, kept to a quarter
// turn) gives the target roll, kept to the roll limit. While drifting the target blends towards the
// drift's roll where that rolls further the way of the drift, and the drift sets the rate; otherwise
// the rate is the roll rate (revolutions a minute, in radians per frame at 60 frames) by the turn
// curve at the speed fraction.
SlSimdMath::SlVector4 SlAeroplane::UpdateRoll(float dt)
{
	using SlSimdMath::SlVec;
	const float limit = static_cast<float>(m_setup.m_main.m_rollLimitDegs * static_cast<double>(kDegreesToRadians));
	const float stick = m_stickX + m_rudder;
	const float sign = stick < 0.0f ? -1.0f : 1.0f;
	float shaped = static_cast<float>(pow(fabs(stick), 1.5f)) * sign;
	if (shaped < -kHalfPi)
	{
		shaped = -kHalfPi;
	}
	else if (shaped > kHalfPi)
	{
		shaped = kHalfPi;
	}
	const float wanted = static_cast<float>(shaped * kHalfPi * -1.0);
	float target = wanted < -limit ? -limit : (limit < wanted ? limit : wanted);
	float rate;
	if (m_drift.m_state == AeroplaneDriftState_Entering || m_drift.m_state == AeroplaneDriftState_Drifting)
	{
		const float blended = m_drift.m_driftRoll * m_drift.m_rollBlend + target * (1.0f - m_drift.m_rollBlend);
		rate = static_cast<float>(m_drift.m_driftRollRate * 60.0 * dt);
		if (m_drift.m_driftDirection > 0.0f)
		{
			if (!(blended > target))
			{
				target = blended;
			}
		}
		else if (m_drift.m_driftDirection < 0.0f && !(target > blended))
		{
			target = blended;
		}
	}
	else
	{
		rate = m_setup.m_main.m_maxSpeedTurnMod.GetValue(m_speedFraction) * static_cast<float>(m_setup.m_main.m_rollRate * static_cast<double>(0.10471971f) * 60.0 * dt);
	}
	float delta = target - m_trackRoll;
	delta = delta < -limit ? -limit : (limit < delta ? limit : delta);
	SlSimdMath::SlVector4 result;
	(SlVec::Splat(delta * rate) * SlVec(m_rollAxis)).Store(result);
	return result;
}

// Where the speed lies between the minimum and the maximum speed (0 to 1; the speed in the setup's
// units, metres a second to miles an hour).
void SlAeroplane::UpdateSpeedFraction()
{
	using namespace SlSimdMath;
	m_speedFraction = 0.0f;
	const float speed = static_cast<float>(Sqrt(LengthSq3(SlVec(m_velocity.m_linear))).X() * static_cast<double>(2.2367573f));
	const float maxSpeed = m_setup.m_main.m_maxSpeed;
	const float range = maxSpeed - m_setup.m_main.m_minSpeed;
	if (range > 0.0f)
	{
		// 1 - the clamped quotient (double bounds: the quotient stays unrounded)
		m_speedFraction = static_cast<float>(1.0f - ((maxSpeed - speed) / range < 0.0 ? 0.0
			: ((maxSpeed - speed) / range > 1.0f ? 1.0f : (maxSpeed - speed) / range)));
	}
}

// The plane collides as a group of two boxes, the body and the wing, each at its own centre.
void SlAeroplane::SetupCollisionShape()
{
	using namespace SlSimdMath;
	m_pShapeGroup = SlPhysicsAllocator::Construct<SlCollShapeGroup >();
	SlVector4 centre;
	SlVec::Zero().Store(centre);
	SlCollShapeBox* box = SlCollShapeBox::CreateBox(m_setup.m_general.m_collisionBodyMax, m_setup.m_general.m_collisionBodyMin, centre);
	box->m_collisionType = m_setup.m_general.m_collisionFilter74;
	box->m_collisionFlags = m_setup.m_general.m_collisionFilter70;
	SlMatrix4A identity;
	SetIdentityRows(m_shapeTransforms[0], identity);
	SetW(SlVec(centre), SlVec(m_shapeTransforms[0].row[3])).Store(m_shapeTransforms[0].row[3]);
	m_pShapeGroup->AddShape(m_shapeTransforms[0], box);
	box = SlCollShapeBox::CreateBox(m_setup.m_general.m_collisionWingMax, m_setup.m_general.m_collisionWingMin, centre);
	box->m_collisionType = m_setup.m_general.m_collisionFilter74;
	box->m_collisionFlags = m_setup.m_general.m_collisionFilter70;
	m_shapeTransforms[1].row[0] = identity.r0;
	m_shapeTransforms[1].row[1] = identity.r1;
	m_shapeTransforms[1].row[2] = identity.r2;
	m_shapeTransforms[1].row[3] = identity.r3;
	SetW(SlVec(centre), SlVec(m_shapeTransforms[1].row[3])).Store(m_shapeTransforms[1].row[3]);
	m_pShapeGroup->AddShape(m_shapeTransforms[1], box);
	m_pShapeGroup->m_collisionType = m_setup.m_general.m_collisionFilter74;
	m_pShapeGroup->m_collisionFlags = m_setup.m_general.m_collisionFilter70;
	m_pShapeGroup->SetAllShapesMaterialProperties(m_setup.m_general.m_restitution, m_setup.m_general.m_friction);
	m_shapeOffset = m_setup.m_general.m_centerOfMass;
	SetShape(m_pShapeGroup);
}

// ApplyDrag: along the forward axis the air brake (above the minimum speed) and the drag that
// balances full thrust at the climb limit; across it the lateral drag; and a pull back while the
// stick is turning. The speeds are in miles per hour (metres per second times 2.236757278442383).

void SlAeroplane::ApplyDrag()
{
	using SlSimdMath::SlVec;
	float brake = (m_drift.m_state != AeroplaneDriftState_None ? 0.0f : m_controls.m_brakeAxis) + m_controls.m_brakeScaleAxis;
	if (brake < 0.0f)
	{
		brake = 0.0f;
	}
	else if (brake > 1.0f)
	{
		brake = 1.0f;
	}
	float airBrake = (1.0f - brake) * 0.0f + m_setup.m_main.m_airBrake * brake;
	if (m_speed < m_setup.m_main.m_minSpeed)
	{
		airBrake = 0.0f;
	}

	const SlVec forward(&m_shapeTransform.row[2].X());
	const SlVec velocity(m_velocity.m_linear);
	const SlVec along = SlSimdMath::SplatX(SlSimdMath::Dot3(forward, velocity)) * forward;
	const SlVec across = velocity - along;

	if (SlSimdMath::Dot3(along, along).X() > 1e-06f)
	{
		const SlVec inverse = SlSimdMath::SplatX(SlSimdMath::InvLength(SlSimdMath::Dot3(along, along)));
		const float mph = static_cast<float>((SlSimdMath::Dot3(along, along) * inverse).X() * kAeroplaneDragMph);
		const float limited = mph < m_climbLimit ? mph : m_climbLimit;
		const float balance = static_cast<float>(pow(limited, m_setup.m_main.m_accelerationRate)) * m_thrustSpeedScale;
		if (IsDynamic())
		{
			(SlVec(m_force) + SlVec::Splat(-(balance + mph * airBrake)) * (inverse * along)).Store(m_force);
		}
	}

	if (SlSimdMath::Dot3(across, across).X() > 1e-06f)
	{
		const SlVec inverse = SlSimdMath::SplatX(SlSimdMath::InvLength(SlSimdMath::Dot3(across, across)));
		const float mph = static_cast<float>((SlSimdMath::Dot3(across, across) * inverse).X() * kAeroplaneDragMph);
		const float drag = static_cast<float>(pow(mph, 2.0f)) * m_setup.m_main.m_dragLateral;
		if (IsDynamic())
		{
			(SlVec(m_force) + SlVec::Splat(-drag) * (inverse * across)).Store(m_force);
		}
	}

	float stick = fabsf(m_controls.m_elevatorAxis);
	if (fabsf(m_controls.m_rudderAxis) > stick)
	{
		stick = fabsf(m_controls.m_rudderAxis);
	}
	if (IsDynamic())
	{
		(SlVec(m_force) + SlVec::Splat(-(m_speedFraction * stick) * m_setup.m_main.m_turnSlowdownForce * m_mass) * forward).Store(m_force);
	}
}

// Gravity along the nose. How much is the pitch through the dead zone up to the pitch limit, which
// also sets the top speed: diving, it runs from the top speed to the downhill one. Climbing it
// counts by the speed fraction; diving by what the brake leaves (a drifting plane ignores the
// brake), and only while the speed along the nose is under that top speed. Past the auto pitch
// band against the track's up, the elevator is eased back the other way by the stick's size.
void SlAeroplane::ApplyGravity()
{
	using namespace SlSimdMath;
	const SlAeroplaneMainSetup& setup = m_setup.m_main;
	const SlVec forward = Normalise3(SlVec(m_shapeTransform.row[2]));
	const float sinePitch = Dot3(SlVec(m_worldUp), forward).X();
	const float pitch = static_cast<float>(asin(sinePitch < -1.0f ? -1.0f : (sinePitch > 1.0f ? 1.0f : sinePitch)));
	const bool diving = pitch < 0.0f;
	const float deadZone = diving ? setup.m_downDeadzoneDegs : setup.m_upDeadzoneDegs;
	float steepness = 0.0f;
	if (setup.m_pitchLimitDegs != 0.0f)
	{
		const float ratio = (pitch * kRadiansToDegrees - deadZone * (diving ? -1.0f : 1.0f)) / (setup.m_pitchLimitDegs - deadZone);
		const float lowest = diving ? -1.0f : 0.0f;
		const float highest = diving ? 0.0f : 1.0f;
		steepness = ratio < lowest ? lowest : (ratio > highest ? highest : ratio);
	}
	m_climbLimit = diving ? (1.0f - fabs(steepness)) * setup.m_maxSpeed + setup.m_maxSpeedDownHill * fabs(steepness) : setup.m_maxSpeed;
	m_climbLimit = m_multiplier * m_climbLimit;
	const float scale = diving ? 1.0f - (m_drift.m_state == AeroplaneDriftState_None ? m_controls.m_brakeAxis : 0.0f) : m_speedFraction;
	const SlVec along = SlVec::Splat(Dot3(SlVec(m_velocity.m_linear), forward).X()) * forward;
	const SlVec lengthSq = LengthSq3(along);
	if (!diving || (lengthSq * InvLength(lengthSq)).X() * 2.2367573f < m_climbLimit)
	{
		const float gravity = m_pManager != 0 ? m_pManager->m_gravityScale : 1.0f;
		const float force = m_inverseMassScale * -9.81f * gravity * m_mass * setup.m_gravityMul * scale * steepness;
		if (IsDynamic())
		{
			(SlVec(m_force) + SlVec::Splat(force) * forward).Store(m_force);
		}
	}
	const float limit = setup.m_pitchLimitDegs * kDegreesToRadians;
	const float band = setup.m_autoPitchElevatorMul * limit;
	const float sineTrack = Dot3(SlVec(m_trackFrame.row[1]), forward).X();
	const float trackPitch = static_cast<float>(asin(sineTrack < -1.0f ? -1.0f : (sineTrack > 1.0f ? 1.0f : sineTrack)));
	const float size = fabs(trackPitch);
	if (size <= band)
	{
		return;
	}
	const float ease = SlUnitRatio(size, band, limit) * fabs(m_stickX + m_rudder);
	m_elevator = (1.0f - ease) * m_elevator + -(trackPitch >= 0.0f ? 1.0f : -1.0f) * ease;
}

// A stunt around the track's up; time 0 is the plane's default. While the plane drifts, the stunt's
// type is turned to suit the drift's direction, with the way it spins to match.
void SlAeroplane::StartStunt(int type, float duration, float amount)
{
	if (duration == 0.0f)
	{
		duration = m_setup.m_main.m_barrelRollTime;
	}
	float direction = 0.0f;
	if (m_drift.m_state != AeroplaneDriftState_None)
	{
		if (m_drift.m_driftDirection > 0.0f)
		{
			switch (type)
			{
			case ::eStuntDirection_Left:
				direction = 1.0f;
				type = ::eStuntDirection_Forward;
				break;
			case ::eStuntDirection_Right:
				direction = 1.0f;
				type = ::eStuntDirection_Back;
				break;
			case ::eStuntDirection_Forward:
				direction = 1.0f;
				type = ::eStuntDirection_Right;
				break;
			case ::eStuntDirection_Back:
				direction = -1.0f;
				type = ::eStuntDirection_Left;
				break;
			}
		}
		else
		{
			switch (type)
			{
			case ::eStuntDirection_Left:
				direction = 1.0f;
				type = ::eStuntDirection_Back;
				break;
			case ::eStuntDirection_Right:
				direction = 1.0f;
				type = ::eStuntDirection_Forward;
				break;
			case ::eStuntDirection_Forward:
				direction = 1.0f;
				type = ::eStuntDirection_Left;
				break;
			case ::eStuntDirection_Back:
				direction = -1.0f;
				type = ::eStuntDirection_Right;
				break;
			}
		}
	}
	m_barrelRoll.StartStunt(type, duration, amount, &m_trackFrame.row[1], direction);
}

// The track's up (from the listener; without one straight up) and the frame on it. Forward in that frame is the
// plane's nose on the track's plane or, with the nose along the up, its velocity, or at the last a world axis.
// The plane's own axes follow: the roll axis is the nose, and the yaw axis is square to it towards the up, leaning
// to the plane's own up the further the nose is out of the track's plane (from half the pitch limit to all of it).
void SlAeroplane::UpdateTrackUp(float deltaTime)
{
	using namespace SlSimdMath;
	SlVec up(0.0f, 1.0f, 0.0f, 0.0f);
	if (m_pUpAxisListener != 0)
	{
		up = SlVec(*m_pUpAxisListener->Update(deltaTime, *this));
	}
	const SlVec nose(m_bodyTransform.row[2]);
	nose.Store(m_rollAxis);
	SlVec forward = nose - SplatX(Dot3(nose, up)) * up;
	if (LengthSq3(forward).X() < kTrackUpEpsilon)
	{
		forward = SlVec(m_velocity.m_linear) - SplatX(Dot3(SlVec(m_velocity.m_linear), up)) * up;
		if (LengthSq3(forward).X() < kTrackUpEpsilon)
		{
			forward = Cross3(SlVec(1.0f, 0.0f, 0.0f, 0.0f), up);
			if (LengthSq3(forward).X() < kTrackUpEpsilon)
			{
				forward = Cross3(SlVec(0.0f, 0.0f, 1.0f, 0.0f), up);
				if (LengthSq3(forward).X() < kTrackUpEpsilon)
				{
					forward = Cross3(SlVec(0.0f, 1.0f, 0.0f, 0.0f), up);
				}
			}
		}
	}
	forward = Normalise3(forward);
	const SlVec side = Normalise3(Cross3(up, forward));
	up.Store(m_trackUp);

	const SlVec level = Cross3(Cross3(SlVec(m_rollAxis), up), SlVec(m_rollAxis));
	const float along = (Dot3(forward, nose).X() < -1.0f ? -1.0f : (Dot3(forward, nose).X() > 1.0f ? 1.0f : Dot3(forward, nose).X()));
	const float angle = acosf(fabsf(along));
	const float half = m_setup.m_main.m_pitchLimitDegs * 0.5f;
	const float start = half * kDegreesToRadians;
	const float limit = m_setup.m_main.m_pitchLimitDegs * kDegreesToRadians;
	float lean = 0.0f;
	if (angle > limit)
	{
		lean = 1.0f;
	}
	else if (start < angle && start < limit)
	{
		lean = (angle - start) / (limit - start);
	}
	const SlVec yaw = (SlVec(m_shapeTransform.row[1]) - level) * lean + level;
	yaw.Store(m_yawAxis);
	Cross3(SlVec(m_yawAxis), SlVec(m_rollAxis)).Store(m_sideAxis);
	Normalise3(SlVec(m_yawAxis)).Store(m_yawAxis);
	Normalise3(SlVec(m_sideAxis)).Store(m_sideAxis);

	side.Store(m_trackFrame.row[0]);
	up.Store(m_trackFrame.row[1]);
	forward.Store(m_trackFrame.row[2]);
}

// Four points of the body's box, looked up five below where they are: over water, the nearer the point is to it, the
// harder the plane is pushed along the surface's normal, the more so when the point is moving into the water.
void SlAeroplane::UpdateWaterPushAway()
{
	using namespace SlSimdMath;
	// the four sample radii, built once on first use from 0.0f.
	static SlSimdFloat s_radii[4] = { SlSimdFloat(0.0f), SlSimdFloat(0.0f), SlSimdFloat(0.0f), SlSimdFloat(0.0f) };

	const SlVec below(0.0f, 5.0f, 0.0f, 0.0f);
	SlVector4 samples[4];
	(TransformPoint(SlVec(m_setup.m_general.m_collisionBodyMin), m_shapeTransform) - below).Store(samples[0]);
	for (int i = 0; i < 3; ++i)
	{
		(TransformPoint(SlVec(m_bodyCorners[i]), m_shapeTransform) - below).Store(samples[i + 1]);
	}

	WaterSurfaceProperties water0(0);
	WaterSurfaceProperties water1(0);
	WaterSurfaceProperties water2(0);
	WaterSurfaceProperties water3(0);
	WaterSurfaceProperties* results[4] = { &water0, &water1, &water2, &water3 };
	m_setup.m_pGetWaterPropertiesBatch(samples, s_radii, results, 4);

	for (unsigned int i = 0; i < 4; ++i)
	{
		const WaterSurfaceProperties* const water = results[i];
		if (water->m_found == 0)
		{
			continue;
		}
		const float height = 5.0f - water->m_depth;
		float away = 0.0f;
		if (height > 5.0f)
		{
			away = 1.0f;
		}
		else if (height > 2.0f)
		{
			away = static_cast<float>((height - 2.0f) / 3.0);
		}
		const SlVec offset = SlVec(samples[i]) - SlVec(m_shapeTransform.row[3]);
		const SlVec normal(water->m_normal);
		const SlVec velocity = SlVec(m_velocity.m_linear) + Cross3(SlVec(m_velocity.m_angular), offset);
		const float closing = Dot3(velocity, normal).X() - water->m_flow.Y();
		float push = 0.0f;
		if (closing < 0.0f)
		{
			push = static_cast<float>(-closing * 10.0) * (1.0f - away);
		}
		float lift = (1.0f - away) * 2.0f;
		if (lift >= 2.0f)
		{
			lift = 2.0f;
		}
		if (IsDynamic())
		{
			(SlVec(m_force) + SlVec::Splat((lift + push) * m_mass) * normal).Store(m_force);
		}
	}
}

// The plane's own collisions while it is in a world: four points of the body's box looked up on the water
// (ten around each); a point less than the water collision distance above the surface touches it, a
// contact pushing it out along the surface's normal joins the result for the plane and its ray (no
// bounce, no friction). Then the bullet collision, then the listener.
void SlAeroplane::UserCollisionDetect()
{
	using namespace SlSimdMath;
	if (m_pWorld == 0 || m_uniqueID == SlCollisionObjectBase::kNoUniqueID)
	{
		return;
	}
	if (m_setup.m_pGetWaterPropertiesBatch != 0)
	{
		static const __m128 s_radii[4] = { _mm_set_ss(10.0f), _mm_set_ss(10.0f), _mm_set_ss(10.0f), _mm_set_ss(10.0f) };

		SlVector4 samples[4];
		TransformPoint(SlVec(m_setup.m_general.m_collisionBodyMin), m_shapeTransform).Store(samples[0]);
		TransformPoint(SlVec(m_bodyCorners[0]), m_shapeTransform).Store(samples[1]);
		TransformPoint(SlVec(m_bodyCorners[1]), m_shapeTransform).Store(samples[2]);
		TransformPoint(SlVec(m_bodyCorners[2]), m_shapeTransform).Store(samples[3]);

		WaterSurfaceProperties water0(0);
		WaterSurfaceProperties water1(0);
		WaterSurfaceProperties water2(0);
		WaterSurfaceProperties water3(0);
		WaterSurfaceProperties* results[4] = { &water0, &water1, &water2, &water3 };
		m_setup.m_pGetWaterPropertiesBatch(samples, reinterpret_cast<const SlSimdFloat*>(s_radii), results, 4);

		for (unsigned int i = 0; i < 4; ++i)
		{
			const WaterSurfaceProperties* const water = results[i];
			if (water->m_found == 0 || !(water->m_depth > -m_setup.m_general.m_waterCollisionDistance))
			{
				continue;
			}
			SlCollisionResultInfo info;
			info.m_pObjectA = this;
			info.m_pObjectB = &m_ray;
			info.m_pShapeA = m_pShape;
			info.m_pShapeB = m_ray.m_pShape;
			SlCollisionResult* const result = m_pWorld->m_pResultPairManager->AddResult(info);

			SlCollisionPointContact contact;
			contact.m_depth = water->m_depth + m_setup.m_general.m_waterCollisionDistance;
			const SlVec sample(samples[i]);
			(SlVec::Splat(contact.m_depth) * SlVec(water->m_normal) + sample).Store(contact.m_pointB);
			contact.m_material[0] = m_setup.m_general.m_collisionFilter90;
			contact.m_material[1] = reinterpret_cast<unsigned int>(info.m_pObjectB);
			contact.m_material[2] = reinterpret_cast<unsigned int>(info.m_pShapeA);
			contact.m_material[3] = 0;
			contact.m_onTriangle = 0;
			sample.Store(contact.m_pointA);
			contact.m_normal = water->m_normal;
			SlCollisionPoint* const added = result->AddNewPoint(&m_ray, contact);
			if (added != 0)
			{
				added->m_restitution = 0.0f;
				added->m_debugColour = SlColourStatic<SlColourRGBA>::YELLOW.m_packed;
				added->m_friction = 0.0f;
			}
		}
	}
	m_bulletCollision.UserCollisionDetect(m_setup.m_general.m_collisionFilter78);
	if (m_pUserCollisionListener != 0)
	{
		m_pUserCollisionListener->OnUserCollision(this);
	}
}

// ~SlAeroplane: the listeners are forgotten (they belong to the aeroplane's owner); the members and the body go
// with their own destructors.
SlAeroplane::~SlAeroplane()
{
	m_pUpAxisListener = 0;
	m_pUserCollisionListener = 0;
}

// The plane controls: the pitch clamped to -1 .. 1, and the throttle the larger of the
// axis and the assist.

void PlaneControls::SetPitch(float value)
{
	if (value < -1.0f)
	{
		value = -1.0f;
	}
	else if (value > 1.0f)
	{
		value = 1.0f;
	}
	m_pitch = value;
}

float PlaneControls::GetThrottle() const
{
	return m_throttleAxis > m_throttleAssist ? m_throttleAxis : m_throttleAssist;
}

// The constructor: the setup's parts, cleared controls, the drift, slow-down and barrel roll on this
// body, no listeners, the rays and the bullet collision; the corners at the origin and the track
// frame the identity; awake, flag 0x20, no gravity, then Reset.

SlAeroplane::SlAeroplane()
	: m_drift(this),
	m_slowDown(this),
	m_barrelRoll(this),
	m_pUserCollisionListener(0),
	m_pUpAxisListener(0),
	m_bulletCollision(*this)
{
	for (int i = 0; i < 3; ++i)
	{
		m_bodyCorners[i] = g_SlVector4_Origin;
	}
	SlSimdMath::SlVec(SlSimdMath::cXAxis).Store(m_trackFrame.row[0]);
	SlSimdMath::SlVec(SlSimdMath::cYAxis).Store(m_trackFrame.row[1]);
	SlSimdMath::SlVec(SlSimdMath::cZAxis).Store(m_trackFrame.row[2]);
	SlSimdMath::SlVec(SlSimdMath::cWAxis).Store(m_trackFrame.row[3]);
	SetSleepState(kSleep_Held);
	m_stateFlags |= 0x20;
	m_useGravity = 0;
	Reset();
}

// OnCreate: the controls read the setup's control part, the drift the whole setup.
void SlAeroplane::OnCreate()
{
	m_controls.m_pSetup = &m_setup.m_control;
	m_drift.m_pSetup = &m_setup;
}

// One physics step of the plane: the track's up axis, the body's own forces, the forward speed
// (in miles per hour), the track angles and speed fraction. Pitching further past the setup's
// limit is refused (the stick's pitch and elevator cleared), then the controls are read and their
// axes kept; the slow-down, gravity and thrust forces (the thrust scaled by the climb limit to the
// acceleration power) are applied. The roll and yaw turns are added to the spin: the pitch they
// cause along the track's side (the change in the nose's climb between the spin with and
// without them) is taken out, and the elevator and stick pitch the plane about its side axis. A
// still body is woken, then the drag, the water push-away, the barrel roll and the drift run,
// and each collision shape is placed by the barrel roll's rotation; the bullet probe starts again
// from where the body is.
void SlAeroplane::ApplyAllExternalForces(const SlBodyTimeStep& step)
{
	using namespace SlSimdMath;
	UpdateTrackUp(step.m_timeStep);
	SlBody::ApplyAllExternalForces(step);
	m_speed = Dot3(SlVec(m_velocity.m_linear), SlVec(m_shapeTransform.row[2])).X() * 2.2367573f;
	UpdateTrackAngles();
	UpdateSpeedFraction();
	if (m_controls.m_pitch < 0.0f && m_setup.m_main.m_pitchLimitDegs * kDegreesToRadians < m_trackPitch)
	{
		m_controls.m_pitch = 0.0f;
		m_controls.m_elevatorAxis = 0.0f;
	}
	if (m_controls.m_pitch > 0.0f && m_trackPitch < -(m_setup.m_main.m_pitchLimitDegs * kDegreesToRadians))
	{
		m_controls.m_pitch = 0.0f;
		m_controls.m_elevatorAxis = 0.0f;
	}
	m_controls.Update(step.m_timeStep, m_controlType);
	m_rudder = m_controls.m_rudderAxis;
	m_elevator = m_controls.m_elevatorAxis;
	m_stickX = m_controls.m_stickSensitivityX;
	m_stickY = m_controls.m_stickSensitivityY;
	m_slowDown.CalcAndApplyForces(step.m_timeStep, m_shapeTransform.row[2]);
	ApplyGravity();
	const float climbLimit = m_climbLimit;
	m_thrustSpeedScale = climbLimit > 0.0f ? m_setup.m_main.m_thrust / pow(climbLimit, m_setup.m_main.m_accelerationRate) : 0.0f;
	ApplyThrust();
	const SlVector4 roll(UpdateRoll(step.m_timeStep));
	const SlVector4 turn(SlVec(UpdateYaw(step.m_timeStep)) + SlVec(roll));

	SlPhysTransformRate rate;
	rate.m_angular = m_velocity.m_angular;
	SlVec::Zero().Store(rate.m_linear);
	SlSimdMath::SlMatrix4 current;
	PredictTransform(current, rate, step.m_timeStep);
	(SlVec(turn) + SlVec(rate.m_angular)).Store(rate.m_angular);
	SlSimdMath::SlMatrix4 turned;
	PredictTransform(turned, rate, step.m_timeStep);
	const float climbBefore = -Dot3(SlVec(current.row[2]), SlVec(m_trackFrame.row[1])).X();
	const float climbAfter = -Dot3(SlVec(turned.row[2]), SlVec(m_trackFrame.row[1])).X();
	const float pitchBefore = static_cast<float>(asin(climbBefore < -1.0f ? -1.0f : (climbBefore > 1.0f ? 1.0f : climbBefore)));
	const float pitchAfter = static_cast<float>(asin(climbAfter < -1.0f ? -1.0f : (climbAfter > 1.0f ? 1.0f : climbAfter)));
	const float pitchChange = pitchAfter - pitchBefore;
	const float pitchRate = pitchChange * step.m_inverseTimeStep;
	const float pitchTurn = (m_elevator + m_stickY) * m_setup.m_main.m_pitchRate * -0.10471971f * 60.0f * step.m_timeStep;
	SetAngularVelocity(SlSimdMath::SlVector4((SlVec::Splat(pitchTurn * m_drift.m_pitchTurnScale) * SlVec(m_sideAxis) + SlVec::Splat(-pitchRate) * SlVec(m_trackFrame.row[0]) + SlVec(turn)
		+ SlVec(m_velocity.m_angular))));
	ApplyDrag();
	if (m_setup.m_pGetWaterPropertiesBatch != 0)
	{
		UpdateWaterPushAway();
	}
	m_barrelRoll.Update(step.m_timeStep, 1);
	m_drift.Update(step.m_timeStep);
	m_drift.UpdateTilt(step.m_timeStep);
	for (unsigned int i = 0; i < m_pShapeGroup->m_children.m_count; ++i)
	{
		SlSimdMath::SlMatrix4& transform = m_pShapeGroup->m_children.m_pData[i].m_transform;
		const SlMat source(m_shapeTransforms[i]);
		source.r[0].Store(transform.row[0]);
		source.r[1].Store(transform.row[1]);
		source.r[2].Store(transform.row[2]);
		source.r[3].Store(transform.row[3]);
		const SlMat child(SlVec(transform.row[0]), SlVec(transform.row[1]), SlVec(transform.row[2]), source.r[3]);
		const SlSimdMath::SlMatrix4& rotation = m_barrelRoll.m_rotation;
		const SlVec row1 = TransformStored(rotation.row[1], child);
		const SlVec row2 = TransformStored(rotation.row[2], child);
		const SlVec row3 = TransformStored(rotation.row[3], child);
		const SlVec row0 = TransformStored(rotation.row[0], child);
		row0.Store(transform.row[0]);
		row1.Store(transform.row[1]);
		row2.Store(transform.row[2]);
		row3.Store(transform.row[3]);
	}
	m_bulletCollision.StoreCurrPosition();
}
