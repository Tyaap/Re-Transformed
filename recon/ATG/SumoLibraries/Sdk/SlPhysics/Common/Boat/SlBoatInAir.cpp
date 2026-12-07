// The boat's state against the water: submerged (more than 99% of the buoyancy box under water), on
// the water, in the air (less than 5%), or a tenth of a second after a collision. Each state's time
// is counted while in it and kept as its last time on leaving it. In the air (or after a collision)
// the player steers the boat's spin about the water's frame: yaw by the steering, pitch towards an
// angle set by the pitch input, roll back upright.
//
// Calling conventions: whole-program optimisation passes the part (or the vectors) in registers;
// written as ordinary members (differs by design).
#include "SlPhysics/Common/Boat/SlBoatBuoyancy.h"
#include "SlPhysics/Common/Boat/SlBoatWaterTest.h"
#include "SlPhysics/Common/Shared/BoatDrift.h"
#include "SlPhysics/Common/Boat/SlBoatInAir.h"
#include "SlPhysics/Common/Boat/SlBoatSetup.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "BoatDrag.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include "SlMaths/Common/SlMathsConstants.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"

using namespace SlSimdMath;

namespace
{
	const float kAirDensity = 1.2f;
}

void BoatInAir::Reset()
{
	StoreIdentity(m_orient);
	m_collisionTimer = 0.0f;
	m_onWaterTime = 10.0f;
	m_previousState = kState_OnWater;
	m_state = kState_OnWater;
	m_airborneTime = 0.0f;
	m_collisionTime = 0.0f;
	m_submergedTime = 0.0f;
	m_lastAirborneTime = 0.0f;
	m_lastOnWaterTime = 0.0f;
	m_lastSubmergedTime = 0.0f;
	m_lastCollisionTime = 0.0f;
}

// a change of state: the old state's time kept as its last, every state's time restarted
void BoatInAir::SetState(int state)
{
	const int old = m_state;
	if (old == state)
	{
		return;
	}
	switch (old)
	{
	case kState_Submerged:
		m_lastSubmergedTime = m_submergedTime;
		break;
	case kState_OnWater:
		m_lastOnWaterTime = m_onWaterTime;
		break;
	case kState_Airborne:
		m_lastAirborneTime = m_airborneTime;
		break;
	case kState_Collision:
		m_lastCollisionTime = m_collisionTime;
		break;
	}
	m_previousState = old;
	m_airborneTime = 0.0f;
	m_state = state;
	m_submergedTime = 0.0f;
	m_onWaterTime = 0.0f;
	m_collisionTime = 0.0f;
}

// the state from how much of the boat is under water (held in the collision state while its timer
// runs), and the time in it
void BoatInAir::UpdateTimers(float dt)
{
	if (m_collisionTimer > 0.0f)
	{
		SetState(kState_Collision);
		const float timer = m_collisionTimer - dt;
		m_collisionTimer = timer;
		if (timer < 0.0f)
		{
			m_collisionTimer = 0.0f;
		}
	}
	else
	{
		const float submerged = m_pBoat->m_pBuoyancy->m_submergedRatio;
		if (submerged > 0.99f)
		{
			SetState(kState_Submerged);
		}
		else if (!(submerged < 0.05f))
		{
			SetState(kState_OnWater);
		}
		else
		{
			SetState(kState_Airborne);
		}
	}
	switch (m_state)
	{
	case kState_Submerged:
		m_submergedTime = dt + m_submergedTime;
		return;
	case kState_OnWater:
		m_onWaterTime = dt + m_onWaterTime;
		return;
	case kState_Airborne:
		m_airborneTime = dt + m_airborneTime;
		return;
	case kState_Collision:
		m_collisionTime = dt + m_collisionTime;
		return;
	}
}

// in the air: a downforce along the water's up axis growing with the square of the speed across it
// (limited), plus while rising a pull back down growing with the height over the water; in the air
// or after a collision, the air's drag
void BoatInAir::ApplyDragAndDownforce()
{
	if (m_state == kState_Airborne)
	{
		BoatPhysics* const boat = m_pBoat;
		const SlVec up = ConstantAt(boat->m_waterSurface.m_found != 0 ? static_cast<const void*>(&boat->m_waterSurface.m_usedNormal) : &SlSimdMath::cYAxis);
		const SlVec velocity(boat->m_velocity.m_linear);
		const float rising = Dot3(velocity, up).X();
		const BoatInAirSetup* const setup = m_pSetup;
		const SlVec across = SlVec::Splat(-rising) * up + velocity;
		const SlVec lengthSq = Dot3(across, across);
		float speed = (lengthSq * InvLength(lengthSq)).X();
		speed = -setup->m_mFAirDownForceMaxSpeed * kMphToMetresPerSecond > speed ? -setup->m_mFAirDownForceMaxSpeed * kMphToMetresPerSecond : (setup->m_mFAirDownForceMaxSpeed * kMphToMetresPerSecond < speed ? setup->m_mFAirDownForceMaxSpeed * kMphToMetresPerSecond : speed);
		const float coefficient = setup->m_mFAirDownForceCoeffDown;
		float pullDown = 0.0f;
		if (rising > 0.0f)
		{
			const float height = boat->m_waterSurface.m_found != 0 ? -boat->m_waterSurface.m_depth : 0.0f;
			const float ratio = SlUnitRatio(height, setup->m_mFHeightForUpwardsMin, setup->m_mFHeightForUpwardsMax);
			pullDown = ((1.0f - ratio) * 0.0f + ratio * setup->m_mFAirDownForceCoeffUpwards) * boat->m_mass;
		}
		SlVector4 force;
		force = SlVec::Splat(-(pullDown + GetDragForceVSquared(speed, kAirDensity, coefficient))) * up;
		boat->AddWorldForce(force);
	}
	if (m_state == kState_Airborne || m_state == kState_Collision)
	{
		BoatPhysics* const boat = m_pBoat;
		const SlVec velocity(boat->m_velocity.m_linear);
		const SlVec lengthSq = Dot3(velocity, velocity);
		const SlVec inverse = InvLength(lengthSq);
		const float speed = (lengthSq * inverse).X();
		SlVector4 force;
		force = SlVec::Splat(-(speed * speed * m_pSetup->m_mFDragCoeff)) * (SplatX(inverse) * velocity);
		boat->AddWorldForce(force);
	}
}

// in the air, unless drifting: the speed across the boat (along the water) taken off and as much
// put along it
void BoatInAir::ApplyForwardForcePreserve()
{
	if (m_state != kState_Airborne)
	{
		return;
	}
	BoatPhysics* const boat = m_pBoat;
	const BoatDriftState drift = boat->m_pDrift->m_state;
	if (drift != BoatDriftState_None && drift != BoatDriftState_WaitingForWater)
	{
		return;
	}
	const SlVec up = ConstantAt(boat->m_waterSurface.m_found != 0 ? static_cast<const void*>(&boat->m_waterSurface.m_usedNormal) : &SlSimdMath::cYAxis);
	const SlVec velocity(boat->m_velocity.m_linear);
	const SlVec flat = velocity - Dot3Splat(velocity, up) * up;
	const SlVec side(boat->m_shapeTransform.row[0]);
	const SlVec right = Normalise3(side - Dot3Splat(side, up) * up);
	const SlVec ahead(boat->m_shapeTransform.row[2]);
	const SlVec forward = Normalise3(ahead - Dot3Splat(ahead, up) * up);
	const float push = m_pSetup->m_mFAfterTouchVelMul * Dot3(flat, right).X() * boat->m_mass;
	SlVector4 force;
	force = SlVec::Splat(-push) * right;
	boat->AddWorldForce(force);
	force = SlVec::Splat(fabsf(push)) * forward;
	boat->AddWorldForce(force);
}

// the aftertouch on the boat's spin, in the water's frame: yaw, and (unless after a collision) pitch
// and roll; a sleeping body that moves is woken
void BoatInAir::UpdateVelocity(float dt)
{
	const int state = m_state;
	if (state != kState_Airborne && state != kState_Submerged && state != kState_Collision)
	{
		return;
	}
	CalculateOrientMatrices();
	SlVector4 spin;
	spin = InverseRotate(SlVec(m_pBoat->m_velocity.m_angular), m_orient);
	UpdateAftertouchYaw(dt, m_orient, spin);
	if (m_state != kState_Collision)
	{
		UpdateAftertouchPitch(dt, m_orient, spin);
		UpdateAftertouchRoll(dt, m_orient, spin);
	}
	BoatPhysics* const boat = m_pBoat;
	const SlVec local = SlVec(spin);
	boat->SetAngularVelocity(SlSimdMath::SlVector4((SplatY(local) * SlVec(m_orient.row[1]) + SplatX(local) * SlVec(m_orient.row[0]) + SplatZ(local) * SlVec(m_orient.row[2]))));
}

// the frame the aftertouch works in: up along the water's normal, forward the boat's forward along
// the water; after a collision the boat's own frame
void BoatInAir::CalculateOrientMatrices()
{
	const BoatPhysics* const boat = m_pBoat;
	if (m_state == kState_Collision)
	{
		CopyMatrix(m_orient, boat->m_shapeTransform);
		return;
	}
	const SlVec up = ConstantAt(boat->m_waterSurface.m_found != 0 ? static_cast<const void*>(&boat->m_waterSurface.m_normal) : &SlSimdMath::cYAxis);
	up.Store(m_orient.row[1]);
	const SlVec ahead(m_pBoat->m_shapeTransform.row[2]);
	(ahead - Dot3Splat(ahead, up) * up).Store(m_orient.row[2]);
	Cross3(SlVec(m_orient.row[1]), SlVec(m_orient.row[2])).Store(m_orient.row[0]);
	Normalise3(SlVec(m_orient.row[0])).Store(m_orient.row[0]);
	Normalise3(SlVec(m_orient.row[1])).Store(m_orient.row[1]);
	Cross3(SlVec(m_orient.row[0]), SlVec(m_orient.row[1])).Store(m_orient.row[2]);
	Cross3(SlVec(m_orient.row[2]), SlVec(m_orient.row[0])).Store(m_orient.row[1]);
	m_orient.row[3] = m_pBoat->m_shapeTransform.row[3];
}

// the spin about the frame's x axis towards the pitch the input asks for (between the setup's
// angles either side of its default); beyond the maximum rate, damped back to it
void BoatInAir::UpdateAftertouchPitch(float dt, const SlSimdMath::SlMatrix4& orient, SlSimdMath::SlVector4& angularVelocity)
{
	const float current = angularVelocity.X();
	const BoatInAirSetup* const setup = m_pSetup;
	float rate = fabsf(current);
	float target;
	if (setup->m_mFPitchMaxAngVel < rate)
	{
		target = setup->m_mFPitchMaxAngVel * (current < 0.0f ? -1.0f : 1.0f);
		rate = setup->m_mFDampAccelRate;
	}
	else
	{
		rate = rate + rate;
		rate = rate > setup->m_mFDampAccelRate ? rate : setup->m_mFDampAccelRate;
		float input = m_pBoat->m_pControls->m_pitchAxis;
		const SlVec side(orient.row[0]);
		const SlVec boatUp(m_pBoat->m_shapeTransform.row[1]);
		const SlVec up = Normalise3(boatUp - Dot3Splat(side, boatUp) * side);
		const float tilt = Dot3(up, SlVec(orient.row[2])).X();
		const float base = sinf(static_cast<float>(setup->m_pitchDefaultDegs * static_cast<double>(kDegreesToRadians)));
		float angle = base;
		if (input > 0.0f)
		{
			angle = (1.0f - input) * base + input * sinf(static_cast<float>(setup->m_pitchMinAngleDegs * static_cast<double>(kDegreesToRadians)));
		}
		else if (input < 0.0f)
		{
			input = -input;
			angle = (1.0f - input) * base + input * sinf(static_cast<float>(setup->m_pitchMaxAngleDegs * static_cast<double>(kDegreesToRadians)));
		}
		target = -(tilt + angle) * setup->m_mFPitchMaxAngVel;
	}
	SlMoveTowards(&angularVelocity.X(), target, rate * dt);
}

// the spin about the frame's up axis towards the steering's rate (none while drifting), none
// against a slide already beyond the turn angle allowed at the speed; beyond the maximum rate,
// damped back to it
void BoatInAir::UpdateAftertouchYaw(float dt, const SlSimdMath::SlMatrix4&, SlSimdMath::SlVector4& angularVelocity)
{
	const float current = angularVelocity.Y();
	const BoatInAirSetup* const setup = m_pSetup;
	float target;
	float rate;
	if (fabsf(current) > setup->m_mFYawMaxAngVel)
	{
		target = setup->m_mFYawMaxAngVel * (current < 0.0f ? -1.0f : 1.0f);
		rate = setup->m_mFDampAccelRate;
	}
	else
	{
		float steer = m_pBoat->m_pControls->m_easedSteer;
		const BoatDriftState drift = m_pBoat->m_pDrift->m_state;
		if (drift != BoatDriftState_None && drift != BoatDriftState_WaitingForWater)
		{
			steer = 0.0f;
		}
		target = setup->m_mFYawMaxAngVel * steer;
		rate = setup->m_mFYawAngAccelRate;
	}
	const BoatPhysics* const boat = m_pBoat;
	const SlVec up = ConstantAt(boat->m_waterSurface.m_found != 0 ? static_cast<const void*>(&boat->m_waterSurface.m_usedNormal) : &SlSimdMath::cYAxis);
	const SlVec velocity(boat->m_velocity.m_linear);
	const SlVec flat = velocity - Dot3Splat(velocity, up) * up;
	const float speed = Sqrt(Dot3(flat, flat)).X();
	const float maxAngle = static_cast<float>(setup->m_pControls->m_maxTurnAngle.GetValue(static_cast<float>(speed * static_cast<double>(kMetresPerSecondToMph))) * static_cast<double>(kDegreesToRadians));
	const float slip = boat->m_slipAngle;
	if (maxAngle < slip || slip < -maxAngle)
	{
		if (slip > 0.0f && target < 0.0f)
		{
			target = 0.0f;
		}
		else if (slip < 0.0f && target > 0.0f)
		{
			target = 0.0f;
		}
	}
	SlMoveTowards(&angularVelocity.Y(), target, rate * dt);
}

// the spin about the frame's forward axis back towards the water's up (when the setup asks for
// it); beyond the maximum rate, damped back to it
void BoatInAir::UpdateAftertouchRoll(float dt, const SlSimdMath::SlMatrix4& orient, SlSimdMath::SlVector4& angularVelocity)
{
	const float current = angularVelocity.Z();
	const BoatInAirSetup* const setup = m_pSetup;
	float rate = fabsf(current);
	float target;
	if (setup->m_mFRollMaxAngVel < rate)
	{
		target = setup->m_mFRollMaxAngVel * (current < 0.0f ? -1.0f : 1.0f);
		rate = setup->m_mFDampAccelRate;
	}
	else
	{
		rate = rate + rate;
		rate = rate > setup->m_mFDampAccelRate ? rate : setup->m_mFDampAccelRate;
		if (setup->m_mBRightRollToUp == 0)
		{
			target = 0.0f;
		}
		else
		{
			const SlVec ahead(orient.row[2]);
			const SlVec boatUp(m_pBoat->m_shapeTransform.row[1]);
			const SlVec up = Normalise3(boatUp - Dot3Splat(ahead, boatUp) * ahead);
			target = Dot3(up, SlVec(orient.row[0])).X() * setup->m_mFRollMaxAngVel;
		}
	}
	SlMoveTowards(&angularVelocity.Z(), target, rate * dt);
}
