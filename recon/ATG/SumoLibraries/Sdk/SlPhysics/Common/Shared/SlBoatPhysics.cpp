#include "SlPhysics/Common/Boat/SlBoatBuoyancy.h"
#include "BoatDrift.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "SlPhysics/Common/Boat/BoatSetup.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "SlPhysicsArray.h"
#include "SlBarrelRoll.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Boat/SlBoatOutboardMotor.h"
// SlMaths helpers whose code lies at the start of this object (see SlMaths/SlMathUtils.h).
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include <new>
#include "BoatPhysicsParts.h"

#include "SlPhysics/Common/Boat/SlBoatNitro.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlSlowDown.h"
#include "SlPhysics/Common/Boat/SlBoatInAir.h"
#include "SlPhysics/Common/Boat/SlBoatControls.h"
#include "SlPhysics/Common/Boat/BoatControlsSetup.h"
#include "SlBulletCollision.h"
#include "SlBodyTimeStepClass.h"
#include "SlPhysics/Common/Boat/SlBoatWaterTest.h"
#include "SlPhysics/Common/Boat/SlBoatSetup.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionObjectClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlAeroplane.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"

void BoatPhysics::SetTopSpeedMul(float multiplier)
{
	const float scaled = m_pMotor->CalculatePitchFromSpeed(m_pSetup->m_outboardMotor.m_mFTopSpeed * multiplier);
	const float base = m_pMotor->CalculatePitchFromSpeed(m_pSetup->m_outboardMotor.m_mFTopSpeed);
	if (base > 0.0f)
	{
		m_pMotor->m_topSpeedMul = scaled / base;
	}
	else
	{
		m_pMotor->m_topSpeedMul = 1.0f;
	}
}

// The boat collides as one box between the two corners, held in a group at the box's centre;
// collision filters, material and the centre of mass come from the setup.
void BoatPhysics::SetupCollisionBox(const SlSimdMath::SlVector4& minimum, const SlSimdMath::SlVector4& maximum)
{
	using namespace SlSimdMath;
	const SlVec centre = (SlVec(minimum) + SlVec(maximum)) * SlVec(0.5f, 0.5f, 0.5f, 0.5f);
	SlVector4 halfExtents;
	(SlVec(maximum) - centre).Store(halfExtents);
	m_pShapeGroup = SlPhysicsAllocator::Construct<SlCollShapeGroup >();
	SlCollShapeBox* const box = SlCollShapeBox::CreateBox(halfExtents);
	box->m_collisionType = m_pSetup->m_general.m_rayCollisionFlags;
	box->m_collisionFlags = m_pSetup->m_general.m_shapeCollisionFlags;
	StoreIdentity(m_boxTransform);
	SetW(centre, SlVec(m_boxTransform.row[3])).Store(m_boxTransform.row[3]);
	m_pShapeGroup->AddShape(m_boxTransform, box);
	m_pShapeGroup->m_collisionType = m_pSetup->m_general.m_rayCollisionFlags;
	m_pShapeGroup->m_collisionFlags = m_pSetup->m_general.m_shapeCollisionFlags;
	m_shapeOffset = m_pSetup->m_general.m_mVCenterOfMass;
	m_pShapeGroup->SetAllShapesMaterialProperties(m_pSetup->m_general.m_mFRestitution, m_pSetup->m_general.m_mFFriction);
	SetShape(m_pShapeGroup);
}

void BoatPhysics::SetLowLod(unsigned int lowLod)
{
	if (lowLod != 0 && m_lowLod == 0)
	{
		const SlSimdMath::SlVector4 linear(SlSimdMath::SlVec(m_velocity.m_linear));
		const SlSimdMath::SlVector4 angular(SlSimdMath::SlVec(m_velocity.m_angular));
		Reset();
		SetLinearVelocity(linear);
		SetAngularVelocity(angular);
	}
	m_lowLod = lowLod;
}

// the boat reset, the body's state copied, and its barrel roll reset.
void BoatPhysics::InitFromPhysicsBody(SlBody* body)
{
	Reset();
	SlBody::InitFromPhysicsBody(body);
	m_barrelRoll.Reset();
}

// ValidateResetPosition: the water within ten units of the boat is looked up (without the
// flow); on water the boat floats at the depth its weight sinks it
// to, below its rows' up from the surface. Then the boat is reset.
void BoatPhysics::ValidateResetPosition(unsigned int, unsigned int)
{
	using namespace SlSimdMath;
	m_waterSurface.m_noFlow = 1;
	static const SlVector4 s_range = SimdFloat(10.0f);
	m_waterTest.m_pSetup->m_pGetWaterProperties(m_shapeTransform.row[3], SimdFloatArg(s_range), m_waterSurface);
	m_waterSurface.m_noFlow = 0;
	if (m_waterSurface.m_found != 0)
	{
		const float gravityScale = m_pManager != 0 ? m_pManager->m_gravityScale : 1.0f;
		const float weight = static_cast<float>(m_inverseMassScale * -static_cast<double>(9.81f) * gravityScale) * m_mass;
		const float depth = m_pBuoyancy->GetBoatDepthAtForce(weight, m_waterSurface.m_density);
		const float height = -m_shapeOffset.Y() - depth;
		SlMatrix4 transform;
		transform.row[0] = m_shapeTransform.row[0];
		transform.row[1] = m_shapeTransform.row[1];
		transform.row[2] = m_shapeTransform.row[2];
		const SlVec offset(0.0f, height, 0.0f, 0.0f);
		(SplatY(offset) * SlVec(transform.row[1]) + SplatX(offset) * SlVec(transform.row[0]) + SplatZ(offset) * SlVec(transform.row[2]) + SlVec(m_waterSurface.m_surface)).Store(transform.row[3]);
		SetWorldTransform(transform);
	}
	Reset();
	UpdateBaseClassTransform(1);
}

// Moving the boat adds its barrel roll's velocity to the body's first;
// a contact with any impulse holds the boat's water state
// for a tenth of a second.
void BoatPhysics::UpdatePosition(float dt)
{
	(SlSimdMath::SlVec(m_barrelRoll.m_positionOffset) + m_correction.m_linear).Store(m_correction.m_linear);
	SlBody::UpdatePosition(dt);
}

void BoatPhysics::OnContact(const SlCollisionPoint& point)
{
	if (!point.HasNoImpulse())
	{
		m_pInAir->m_collisionTimer = 0.1f;
	}
}

void BoatPhysics::UserCollisionDetect()
{
	m_bulletCollision.UserCollisionDetect(m_pSetup->m_general.m_bulletCollisionFilter);
}

// The slip keeps some of the boat's speed: the setup's curve of the slip angle in degrees, less
// below the setup's speed, none while drifting. The greatest since the last force is kept.
void BoatPhysics::UpdateForwardPreserve()
{
	float preserve = 0.0f;
	if (preserve < m_speed)
	{
		const BoatSetup* const setup = m_pSetup;
		const float angle = fabs(m_slipAngle);
		const float degrees = angle * kRadiansToDegrees;
		preserve = setup->m_controls.m_forwardPreseve.GetSplineValue(degrees);
		if (m_speed < setup->m_controls.m_mFMaxSpeedPreserveMPH && setup->m_controls.m_mFMaxSpeedPreserveMPH > 0.0f)
		{
			const float ratio = m_speed / setup->m_controls.m_mFMaxSpeedPreserveMPH;
			preserve = ratio * preserve;
		}
		const int state = m_pDrift->m_state;
		if (state != BoatDriftState_None && state != BoatDriftState_WaitingForWater)
		{
			preserve = 0.0f;
		}
	}
	m_forwardPreserve = preserve > m_forwardPreserve ? preserve : m_forwardPreserve;
}

// the boat's velocity relative to the water's flow, in the water's plane; the plain velocity away
// from water
void BoatPhysics::UpdateVelocityOnWater()
{
	using namespace SlSimdMath;
	if (m_waterSurface.m_found != 0)
	{
		const SlVec normal(m_waterSurface.m_surfaceNormal);
		(SlVec(m_velocity.m_linear) - m_waterSurface.m_flow).Store(m_velocityOnWater);
		const float along = Dot3(normal, SlVec(m_velocityOnWater)).X();
		(SlVec(m_velocityOnWater) - normal * along).Store(m_velocityOnWater);
	}
	else
	{
		m_velocityOnWater = m_velocity.m_linear;
	}
}

// the force against the boat's way over the water pushes it forward instead, by the preserved share
void BoatPhysics::ApplyForwardPreserve()
{
	using namespace SlSimdMath;
	float least = 0.0f;
	if (least >= m_pBuoyancy->m_submergedRatio)
	{
		return;
	}
	UpdateVelocityOnWater();
	const float along = Dot3(Normalise3(SlVec(m_velocityOnWater)), SlVec(m_force)).X();
	float against = -along;
	if (least > against)
	{
		against = least;
	}
	const float push = m_forwardPreserve * against;
	if (IsDynamic())
	{
		(SlVec(m_shapeTransform.row[2]) * push + m_force).Store(m_force);
	}
}

// The slip angle: between the direction over the water and the water's forward, its sign from the side
// the boat moves to, no more than a quarter turn; none away from water. The water test gets it in
// degrees.
void BoatPhysics::UpdateSlipAngle()
{
	using namespace SlSimdMath;
	m_previousSlipAngle = m_slipAngle;
	if (m_waterSurface.m_found != 0)
	{
		UpdateVelocityOnWater();
		const SlVec velocity(m_velocityOnWater);
		const float along = Dot3(Normalise3(velocity), SlVec(m_waterForward)).X();
		m_slipAngle = along;
		const float angle = acosf(along < -1.0f ? -1.0f : (along > 1.0f ? 1.0f : along));
		m_slipAngle = angle;
		const float side = Dot3(SlVec(m_waterSide), velocity).X();
		if (side < 0.0f)
		{
			m_slipAngle = -angle;
		}
	}
	else
	{
		m_slipAngle = 0.0f;
	}
	const float slip = m_slipAngle < -static_cast<double>(kHalfPi) ? -kHalfPi : (m_slipAngle > static_cast<double>(kHalfPi) ? kHalfPi : m_slipAngle);
	m_slipAngle = slip;
	m_waterTest.m_slideAngle = static_cast<float>(slip * static_cast<double>(kRadiansToDegrees));
}

void SlVector4_Lerp(SlSimdMath::SlVector4* out, const SlSimdMath::SlVector4* from, const SlSimdMath::SlVector4* to, float t)
{
	(t * (SlSimdMath::SlVec(*to) - *from) + *from).Store(*out);
}

float SlUnitRatio(float value, float low, float high)
{
	float ratio = 0.0f;
	if (value > high)
	{
		ratio = 1.0f;
	}
	else if (value > low && high > low)
	{
		ratio = (value - low) / (high - low);
	}
	return ratio;
}

// The boat's parts: one block from the physics allocator, each part knowing the boat.
BoatPhysicsParts::BoatPhysicsParts(BoatPhysics* boat)
	: m_buoyancy(boat),
	m_motor(boat),
	m_inAir(boat),
	m_nitro(boat),
	m_drift(boat),
	m_slowDown(boat)
{
}

BoatPhysicsParts* BoatPhysicsParts_Create(void* memory, BoatPhysics* boat)
{
	return new (memory) BoatPhysicsParts(boat);
}

void BoatPhysicsParts_Destroy(BoatPhysicsParts* parts)
{
	parts->~BoatPhysicsParts();
}

// The speed over the water plane (signed by the boat's heading) and the controls of this frame for the
// motor: braking only counts while drifting or when asked for this frame.
void BoatPhysics::UpdateControls(float dt)
{
	using namespace SlSimdMath;
	const SlSimdMath::SlVector4* up = &m_waterSurface.m_surfaceNormal;
	if (m_waterSurface.m_found == 0)
	{
		up = &g_SlVector4_YAxis;
	}
	const SlVec velocity(m_velocity.m_linear);
	const SlVec flat = velocity - SlVec(*up) * Dot3(velocity, SlVec(*up)).X();
	const float size = Sqrt(Dot3(flat, flat)).X();
	m_speed = size;
	if (0.0f > Dot3(SlVec(m_shapeTransform.row[2]), flat).X())
	{
		m_speed = -size;
	}
	const float wanted = m_pControls->m_throttleAxis > m_pControls->m_throttleAssist ? m_pControls->m_throttleAxis : m_pControls->m_throttleAssist;
	const float throttle = m_pMotor->m_propSlipRatio > wanted ? (m_pControls->m_throttleAxis > m_pControls->m_throttleAssist ? m_pControls->m_throttleAxis : m_pControls->m_throttleAssist) : m_pMotor->m_propSlipRatio;
	// the speed clamped at zero before it rounds
	const float mph = m_speed * kMetresPerSecondToMph < 0.0f ? 0.0f : m_speed * kMetresPerSecondToMph;
	m_pControls->Update(dt, mph, throttle, m_controlType);
	float brake = m_pControls->m_brakeAxis;
	float steer = m_pControls->m_stickSensitivity + m_pControls->m_steerAxis;
	if (steer < -1.0f)
	{
		steer = -1.0f;
	}
	else if (steer > 1.0f)
	{
		steer = 1.0f;
	}
	if (m_pDrift->m_driftReleased == 0 && m_brakeThisFrame == 0)
	{
		brake = 0.0f;
	}
	m_brakeThisFrame = 0;
	m_pMotor->m_brake = brake;
	m_pMotor->m_throttle = m_pControls->m_throttleAxis > m_pControls->m_throttleAssist ? m_pControls->m_throttleAxis : m_pControls->m_throttleAssist;
	m_pMotor->m_steer = steer;
}

// A stunt about the water's normal, or straight up away from water; time 0 is the boat's default.

void BoatPhysics::StartStunt(int type, float duration, float amount)
{
	if (duration == 0.0f)
	{
		duration = m_pSetup->m_general.m_barrelRollTime;
	}
	m_barrelRoll.StartStunt(type, duration, amount, m_waterSurface.m_found != 0 ? &m_waterSurface.m_usedNormal : &g_SlVector4_YAxis, 0.0f);
}

// Upside down and not in the air's last state: the spin around the boat's forward over the water is
// driven to half a turn a second, whichever way it already goes, so the boat rolls back upright.
void BoatPhysics::UpdateUpsideDownRoll(float dt)
{
	using namespace SlSimdMath;
	if (m_upsideDown == 0 || m_pInAir->m_state == BoatInAir::kState_Airborne)
	{
		return;
	}
	const SlVec normal(m_waterSurface.m_found != 0 ? m_waterSurface.m_surfaceNormal : g_SlVector4_YAxis);
	const SlVec heading(m_shapeTransform.row[2]);
	const SlVec flat = heading - normal * Dot3(heading, normal).X();
	const SlVec right = Normalise3(Cross3(normal, flat));
	const SlVec forward = Cross3(right, Normalise3(normal));
	const SlVec up = Cross3(forward, right);
	// the spin in the frame of the right / up / forward rows (row 3 unused)
	SlMatrix4 basis;
	right.Store(basis.row[0]);
	up.Store(basis.row[1]);
	forward.Store(basis.row[2]);
	SlVector4 local = InverseRotate(SlVec(m_velocity.m_angular), basis);
	float around = local.Z();
	const float direction = around < 0.0f ? -1.0f : 1.0f;
	float target = static_cast<float>(direction * static_cast<double>(kPi));
	if (target == 0.0f)
	{
		target = kPi;
	}
	const float rate = static_cast<float>(fabs(target) * 8.0);
	SlMoveTowards(&around, target, rate * dt);
	local.Z() = around;
	SetAngularVelocity(SlSimdMath::SlVector4(TransformNormal(SlSimdMath::SlVec(local), basis)));
}

// Out of the water the surface data resets to air at the body's position. The forward and side
// axes then lie in the surface; the roll is the angle of the body's z axis to the side axis.
void BoatPhysics::UpdateWaterFrame()
{
	using namespace SlSimdMath;
	if (m_waterSurface.m_found == 0)
	{
		WaterSurfacePropertiesBase& surface = m_waterSurface;
		surface.Reset();
		m_waterSurface.m_density = 1.2f;
		SlSimdMath::SlVec(SlVec(m_shapeTransform.row[3]).m).Store(m_waterSurface.m_surface);
	}
	SlSimdMath::SlVec(Cross3(SlVec(m_shapeTransform.row[0]), SlVec(m_waterSurface.m_surfaceNormal)).m).Store(m_waterForward);
	SlSimdMath::SlVec(Normalise3(SlVec(m_waterForward)).m).Store(m_waterForward);
	SlSimdMath::SlVec(Cross3(SlVec(m_waterSurface.m_surfaceNormal), SlVec(m_waterForward)).m).Store(m_waterSide);
	SlSimdMath::SlVec(Normalise3(SlVec(m_waterSide)).m).Store(m_waterSide);
	SlSimdMath::SlVec(Cross3(SlVec(m_waterSide), SlVec(m_waterSurface.m_surfaceNormal)).m).Store(m_waterForward);
	SlSimdMath::SlVec(Normalise3(SlVec(m_waterForward)).m).Store(m_waterForward);

	const SlVec forward(m_waterForward);
	const SlVec bodyZ(m_shapeTransform.row[2]);
	const SlVec flattened = bodyZ - SplatX(Dot3(bodyZ, forward)) * forward;
	const float sine = Dot3(Normalise3(flattened), SlVec(m_waterSide)).X();
	m_waterRoll = asinf(sine < -1.0f ? -1.0f : (sine > 1.0f ? 1.0f : sine));
	m_upsideDown = Dot3(SlVec(m_waterSurface.m_usedNormal), SlVec(m_shapeTransform.row[1])).X() < 0.0f;
}

// The body's prediction (not when it is frozen), then what the boat adds to it.
void BoatPhysics::UpdateVelocity(float dt)
{
	SlBody::UpdateVelocity(dt);
	m_pInAir->UpdateVelocity(dt);
	m_pDrift->UpdateVelocity(dt);
	UpdateUpsideDownRoll(dt);
	UpdateSlipAngle();
}

// The setups own nothing but the curves they hold.
BoatBuoyancySetup::~BoatBuoyancySetup()
{
}

BoatControlsSetup::~BoatControlsSetup()
{
}

BoatSetup::~BoatSetup()
{
}

// The roll the boat shows on top of the water's: from the steering, up to the set degrees at the set speed (the
// direction of a drift, fully, when drifting), less what the water already rolls it the same way. A spring takes it there.
void BoatPhysics::UpdateExtraRoll(float dt)
{
	const BoatControls* const controls = m_pControls;
	const float reduction = controls->m_steerReduction;
	const float slide = reduction != 0.0f ? controls->m_steerAxis / reduction : 0.0f;
	const BoatSetup* const setup = m_pSetup;
	float target = 0.0f;
	if (setup->m_general.m_extraRollMaxSpeedMph != 0.0f)
	{
		const float speedMph = m_speed * 2.2367573f;
		target = speedMph / setup->m_general.m_extraRollMaxSpeedMph;
	}
	if (target > 1.0f)
	{
		target = 1.0f;
	}
	target = target * slide;
	target = target * setup->m_general.m_extraRollFromSlideDegs;
	const BoatDrift* const drift = m_pDrift;
	if (drift->m_state == BoatDriftState_Entering || drift->m_state == BoatDriftState_Sliding)
	{
		const float direction = drift->m_driftDirection < 0.0f ? -1.0f : 1.0f;
		target = setup->m_general.m_extraRollFromSlideDegsDrifting * direction;
	}
	const float waterRoll = m_waterRoll * kRadiansToDegrees;
	if (waterRoll > 0.0f && target > 0.0f)
	{
		const float rest = target - waterRoll;
		target = rest < 0.0f ? 0.0f : rest;
	}
	else if (waterRoll < 0.0f && target < 0.0f)
	{
		const float rest = target - waterRoll;
		target = rest > 0.0f ? 0.0f : rest;
	}
	const float rollTarget = (1.0f - setup->m_buoyancy.m_mFAntiRoll) * target;
	m_extraRollVelocity += dt * ((rollTarget - m_extraRoll) * setup->m_general.m_mFExtraRollSpringStiffness -
		setup->m_general.m_mFExtraRollSpringDamping * m_extraRollVelocity);
	m_extraRoll += m_extraRollVelocity * dt;
}

BoatPhysics::~BoatPhysics()
{
	BoatPhysicsParts* const parts = m_pParts;
	if (parts != 0)
	{
		BoatPhysicsParts_Destroy(parts);
		SlPhysicsAllocator::ms_pFreeFunc(parts);
	}
	m_pShapeGroup = 0;
}

// The water properties' copy: every member (the base's and its own), not the padding.
WaterSurfaceProperties& WaterSurfaceProperties::operator=(const WaterSurfaceProperties& other)
{
	SlSimdMath::SlVec(other.m_surface).Store(&m_surface.X());
	SlSimdMath::SlVec(other.m_flow).Store(&m_flow.X());
	SlSimdMath::SlVec(other.m_surfaceNormal).Store(&m_surfaceNormal.X());
	SlSimdMath::SlVec(other.m_normal).Store(&m_normal.X());
	m_pSample = other.m_pSample;
	m_density = other.m_density;
	m_flags = other.m_flags;
	m_surfaceType = other.m_surfaceType;
	m_found = other.m_found;
	m_noFlow = other.m_noFlow;
	SlSimdMath::SlVec(other.m_usedNormal).Store(&m_usedNormal.X());
	SlSimdMath::SlVec(other.m_flowAcross).Store(&m_flowAcross.X());
	SlSimdMath::SlVec(other.m_flowAlong).Store(&m_flowAlong.X());
	m_depth = other.m_depth;
	m_pBoatModifiers = other.m_pBoatModifiers;
	return *this;
}

// Low detail: only the first sample point found its water. When it did, the other five take its
// properties (keeping their own sample) with the surface moved under each point along the first
// surface's normal (the depth the point's distance below that plane).
void BoatPhysics::UpdateWaterPropertiesForLowLod()
{
	if (m_pWaterSurfaces[0]->m_found == 0)
	{
		return;
	}
	for (int i = 1; i < 6; ++i)
	{
		WaterSurfaceProperties* const water = m_pWaterSurfaces[i];
		::WaterSurfaceSample* const sample = water->m_pSample;
		*water = *m_pWaterSurfaces[0];
		water->m_pSample = sample;
		const WaterSurfaceProperties* const first = m_pWaterSurfaces[0];
		water->m_depth = -SlSimdMath::Dot3(SlSimdMath::SlVec(m_waterSamplePoints[i]) - SlSimdMath::SlVec(first->m_surface),
			SlSimdMath::SlVec(first->m_surfaceNormal)).X();
		const WaterSurfaceProperties* const plane = m_pWaterSurfaces[0];
		(SlSimdMath::SlVec::Splat(water->m_depth) * SlSimdMath::SlVec(plane->m_surfaceNormal) + SlSimdMath::SlVec(water->m_surface)).Store(&water->m_surface.X());
	}
}

// The constructor: the water test (the boat, no setup until InitFromPhysicsBody), the water surface
// (flow on), the barrel roll and the bullet collision; the parts from the physics allocator and the
// pointers into them; full LOD, no shape group, control type 0; awake, flag 0x20 and the track
// impulse on.
BoatPhysics::BoatPhysics()
	: m_waterTest(this),
	m_waterSurface(0),
	m_barrelRoll(this),
	m_bulletCollision(*this)
{
	void* const memory = SlPhysicsAllocator::ms_pAllocateFunc(0xCB0, 0x10);
	BoatPhysicsParts* const parts = memory != 0 ? BoatPhysicsParts_Create(memory, this) : 0;
	m_pBuoyancy = &parts->m_buoyancy;
	m_pSetup = &parts->m_setup;
	m_pMotor = &parts->m_motor;
	m_pInAir = &parts->m_inAir;
	m_pParts = parts;
	m_pControls = &parts->m_controls;
	m_pNitro = &parts->m_nitro;
	m_pSlowDown = &parts->m_slowDown;
	m_pDrift = &parts->m_drift;
	m_lowLod = 0;
	m_pShapeGroup = 0;
	m_controlType = ::ePlatformControlType_Default;
	SetSleepState(kSleep_Held);
	m_stateFlags |= 0x20;
	m_trackImpulse = 1;
}

// After the setup changes: the collision box, the inertia tensor and mass, the boat's own water
// sample (radius 10, its surface the boat's), then the controls, the buoyancy corners and the
// outboard motor with their samples, and the barrel roll distances.
void BoatPhysics::UpdateSetup()
{
	using namespace SlSimdMath;
	SetupCollisionBox(m_pSetup->m_general.m_mVCollisionMin, m_pSetup->m_general.m_mVCollisionMax);
	SetLocalInertia(&m_pSetup->m_general.m_mVInertiaTensor);
	SetMass(m_pSetup->m_general.m_mFMass);
	m_inverseMassScale = 1.0f;
	SlSimdFloat radius;
	SlVec(_mm_set_ss(10.0f)).Store(radius);
	m_waterTestRadii[0] = radius;
	m_pWaterSurfaces[0] = &m_waterSurface;
	m_pControls->UpdateSetup();
	m_pBuoyancy->UpdateSetup(&m_waterTest, &m_waterTestRadii[2], &m_pWaterSurfaces[2]);
	m_pMotor->UpdateSetup(&m_waterTest, &m_waterTestRadii[1], &m_pWaterSurfaces[1]);
	m_barrelRoll.m_stuntDistanceRoll = m_pSetup->m_general.m_barrelRollStrafeDist;
	m_barrelRoll.m_stuntDistanceUp = m_pSetup->m_general.m_barrelRollStrafeDistUp;
	UpdateBaseClassTransform(1);
}

// Once the vehicle is made: every part reads its block of the boat setup, and the boat is reset
// around the setup update.
void BoatPhysics::OnCreate()
{
	m_waterTest.m_pSetup = &m_pSetup->m_waterTest;
	m_pControls->m_pSetup = &m_pSetup->m_controls;
	m_pBuoyancy->m_pSetup = &m_pSetup->m_buoyancy;
	m_pNitro->m_pSetup = &m_pSetup->m_nitro;
	m_pDrift->m_pSetup = &m_pSetup->m_drift;
	m_pMotor->m_pSetup = &m_pSetup->m_outboardMotor;
	m_pInAir->m_pSetup = &m_pSetup->m_inAir;
	Reset();
	UpdateSetup();
	Reset();
}

// The body reset, then the boat's own state: speed, slip, roll and controls zeroed, the barrel roll,
// buoyancy, nitro, slowdown, drift, motor, in-air part, water test and water surface reset, not
// upside down, no brake, the bullet probe restarted from the shape, the velocity on the water redone.
void BoatPhysics::Reset()
{
	SlBody::Reset();
	m_gravityForce = g_SlVector4_Zero;
	m_speed = 0.0f;
	m_slipAngle = 0.0f;
	m_previousSlipAngle = 0.0f;
	m_waterRoll = 0.0f;
	m_forwardPreserve = 0.0f;
	m_extraRoll = 0.0f;
	m_extraRollVelocity = 0.0f;

	BoatControls* const controls = m_pControls;
	controls->m_throttleAxis = 0.0f;
	controls->m_steerMode = 0;
	controls->m_pitchAxis = 0.0f;
	controls->m_brakeAxis = 0.0f;
	controls->m_steerAxis = 0.0f;
	controls->m_easedSteer = 0.0f;
	controls->m_boost = 0.0f;
	controls->m_drift = 0.0f;
	controls->m_throttle = 0.0f;
	controls->m_pitch = 0.0f;
	controls->m_brake = 0.0f;
	controls->m_steer = 0.0f;
	controls->m_boostActive = 0.0f;
	controls->m_steerReduction = 0.0f;
	controls->m_stickSensitivity = 0.0f;
	controls->m_throttleAssist = 0.0f;

	m_barrelRoll.Reset();
	m_pBuoyancy->Reset();
	m_pNitro->m_amount = 0.0f;
	SlowDown* const slowDown = m_pSlowDown;
	slowDown->m_duration = 0.0f;
	slowDown->m_decelRate = 0.0f;
	slowDown->m_surfaceActive = 0;
	slowDown->m_minSpeed = 100.0f;
	m_pDrift->Reset();
	m_pMotor->Reset();
	m_pInAir->Reset();
	m_waterTest.m_slideAngle = 0.0f;
	m_waterTest.m_waveScale = 0.0f;
	WaterSurfaceProperties* const surface = &m_waterSurface;
	surface->Reset();
	m_upsideDown = 0;
	m_brakeThisFrame = 0;
	m_bulletCollision.Reset();
	UpdateVelocityOnWater();
}

// ApplyAllExternalForces: the water is sampled under the shape's centre, the motor's force point
// and the buoyancy points (only the first in low LOD, which spreads it to the rest), then the boat's
// parts add their forces in turn: controls, buoyancy and drag, gravity along the water's normal,
// nitro, slow-down (against the water's normal when found, else up), air, drift (no drag and no
// rudder while drifting; the motor holds the boat level once nearly submerged), the motor and the
// forward preserve. The barrel roll then turns the collision boxes and the bullet probe restarts.
void BoatPhysics::ApplyAllExternalForces(const SlBodyTimeStep& step)
{
	using namespace SlSimdMath;
	m_waterSamplePoints[0] = m_shapeTransform.row[3];
	m_pWaterSurfaces[0]->Reset();
	BoatOutboardMotor* const motor = m_pMotor;
	motor->m_water.Reset();
	{
		const SlVec position(motor->m_pSetup->m_mVForcePosition);
		const SlMatrix4& transform = motor->m_pBody->m_shapeTransform;
		(((SplatY(position) * SlVec(transform.row[1]) + SplatX(position) * SlVec(transform.row[0])) + SplatZ(position) * SlVec(transform.row[2])) + SlVec(transform.row[3]))
			.Store(m_waterSamplePoints[1]);
	}
	m_pBuoyancy->CollectWaterTests(&m_waterSamplePoints[2]);
	if (m_lowLod != 0)
	{
		m_waterTest.GetWaterProperties(m_waterSamplePoints, m_waterTestRadii, m_pWaterSurfaces, 1);
		UpdateWaterPropertiesForLowLod();
	}
	else
	{
		m_waterTest.GetWaterProperties(m_waterSamplePoints, m_waterTestRadii, m_pWaterSurfaces, 6);
	}
	m_waterTest.Update(step.m_timeStep);
	m_forwardPreserve = 0.0f;
	UpdateWaterFrame();
	UpdateControls(step.m_timeStep);
	BoatBuoyancy* const buoyancy = m_pBuoyancy;
	buoyancy->FindWaterIntersections();
	buoyancy->FindSubmergedVolume();
	buoyancy->ApplyBuoyancyForces();
	buoyancy->ApplyLateralDragForces();
	buoyancy->ApplyLongDragForces();

	const float mass = m_mass;
	const float gravityScale = m_pManager != 0 ? m_pManager->m_gravityScale : 1.0f;
	const float gravity = static_cast<float>(m_inverseMassScale * -static_cast<double>(9.81f) * gravityScale);
	const float weight = gravity * mass;
	const SlVec force = SlVec::Splat(weight) * SlVec(m_waterSurface.m_usedNormal);
	force.Store(m_gravityForce);
	if (IsDynamic())
	{
		(force + SlVec(m_force)).Store(m_force);
	}
	if (m_upsideDown != 0)
	{
		m_pMotor->m_applyForces = 0;
	}
	m_pNitro->CalcForces(step.m_timeStep);
	m_pSlowDown->CalcAndApplyForces(step.m_timeStep, m_waterSurface.m_found != 0 ? m_waterSurface.m_normal : g_SlVector4_YAxis);
	m_pMotor->m_boostTorqueMul = 1.0f;
	if (m_pSlowDown->m_duration > 0.0f && m_speed > m_pSlowDown->m_minSpeed)
	{
		m_pMotor->m_boostTorqueMul = 0.0f;
	}
	BoatInAir* const inAir = m_pInAir;
	inAir->UpdateTimers(step.m_timeStep);
	inAir->ApplyDragAndDownforce();
	inAir->ApplyForwardForcePreserve();
	m_pDrift->CalcForces(step.m_timeStep);
	m_pBuoyancy->m_applyDrag = !(m_pDrift->m_state == BoatDriftState_None || m_pDrift->m_state == BoatDriftState_WaitingForWater ? false : true);
	m_pMotor->m_noRudder = m_pDrift->m_state == BoatDriftState_None || m_pDrift->m_state == BoatDriftState_WaitingForWater ? 0 : 1;
	if (m_pBuoyancy->m_submergedRatio >= static_cast<double>(0.999f))
	{
		m_pMotor->m_fullAntiRoll = 1;
		m_pMotor->m_fullAntiPitch = 1;
	}
	m_pMotor->CalcForces(step.m_timeStep, m_waterSurface);
	UpdateForwardPreserve();
	ApplyForwardPreserve();
	const bool onWater = m_pInAir->m_state == BoatInAir::kState_OnWater || m_pInAir->m_state == BoatInAir::kState_Submerged ? true : false;
	m_barrelRoll.Update(step.m_timeStep, !onWater);
	UpdateExtraRoll(step.m_timeStep);
	const SlMatrix4* const local = &m_boxTransform;
	for (unsigned int i = 0; i < m_pShapeGroup->m_children.m_count; ++i)
	{
		SlCollShapeGroupChild& child = m_pShapeGroup->m_children.m_pData[i];
		CopyMatrix(child.m_transform, local[i]);
		// the box turned by the barrel roll: each rotation row through the box rows, (x + z) + (y + w)
		const SlVec c0(child.m_transform.row[0]), c1(child.m_transform.row[1]), c2(child.m_transform.row[2]), c3(child.m_transform.row[3]);
		const SlMatrix4& rotation = m_barrelRoll.m_rotation;
		((SplatX(SlVec(rotation.row[0])) * c0 + SplatZ(SlVec(rotation.row[0])) * c2) + (SplatY(SlVec(rotation.row[0])) * c1 + SplatW(SlVec(rotation.row[0])) * c3)).Store(child.m_transform.row[0]);
		((SplatX(SlVec(rotation.row[1])) * c0 + SplatZ(SlVec(rotation.row[1])) * c2) + (SplatY(SlVec(rotation.row[1])) * c1 + SplatW(SlVec(rotation.row[1])) * c3)).Store(child.m_transform.row[1]);
		((SplatX(SlVec(rotation.row[2])) * c0 + SplatZ(SlVec(rotation.row[2])) * c2) + (SplatY(SlVec(rotation.row[2])) * c1 + SplatW(SlVec(rotation.row[2])) * c3)).Store(child.m_transform.row[2]);
		((SplatX(SlVec(rotation.row[3])) * c0 + SplatZ(SlVec(rotation.row[3])) * c2) + (SplatY(SlVec(rotation.row[3])) * c1 + SplatW(SlVec(rotation.row[3])) * c3)).Store(child.m_transform.row[3]);
	}
	m_bulletCollision.StoreCurrPosition();
}

void BoatPhysics::OnAddToWorld()
{
	// the bullet collision ray joins its body's world
	m_bulletCollision.m_pBody->m_pWorld->Add(&m_bulletCollision.m_ray);
}

void BoatPhysics::OnRemoveFromWorld()
{
	m_bulletCollision.m_ray.m_pWorld->Remove(&m_bulletCollision.m_ray);
}

void BoatPhysics::UpdateSAPVisibility(unsigned int visible)
{
	SlCollisionObject::UpdateSAPVisibility(visible);
	// the bullet collision ray follows (a virtual call)
	SlCollisionObjectBase& ray = m_bulletCollision.m_ray;
	ray.UpdateSAPVisibility(visible);
}

void BoatPhysics::SetDriveLineToMatchSpeed()
{
}
