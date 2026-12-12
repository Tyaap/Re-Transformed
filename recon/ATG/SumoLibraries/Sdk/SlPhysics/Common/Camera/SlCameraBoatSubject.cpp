#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "SeCore/Common/SeTickRate.h"
#include "SlCameraBoatSubject.h"
#include "SlCameraSubject.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlPhysics/Common/Shared/BoatDrift.h"
#include "SlPhysics/Common/Boat/SlBoatInAir.h"
#include "SlPhysics/Common/Boat/SlBoatWaterTest.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include <math.h>

SlCameraBoatSubject::SlCameraBoatSubject(BoatPhysics& physics)
{
	m_pPhysics = &physics;
	m_justReset = 1;
}

void SlCameraBoatSubject::Reset()
{
	ClearState();
	const SlSimdMath::SlMatrix4& matrix = m_pPhysics->m_worldTransform;
	m_transform = matrix;
	m_justReset = 1;
}

// Destroying the subject lets go of the vehicle.
SlCameraBoatSubject::~SlCameraBoatSubject()
{
	m_pPhysics = 0;
}

// The subject follows the boat: its velocity, the water's used normal as the up axis (the Y axis
// off the water), the slip angle in degrees as the "no acceleration" amount and against 50 degrees
// as the (negated) steering, the throttle as the revs, braking only while going backwards, the air
// time. The up axis the matrix is built around eases towards the water's normal (2.5% a frame at
// 60 Hz; set at once just after a reset or without a time step) and the boat's matrix is squared
// to it. The boost is the throttle less the brake (none while drifting); the slope is the angle
// between the water's normal and the up axis across the boat's sideways axis, signed by the
// forward axis.
void SlCameraBoatSubject::Update(float dt)
{
	using namespace SlSimdMath;
	BoatPhysics* const boat = m_pPhysics;
	if (boat == 0)
	{
		return;
	}
	m_pCollisionObject = boat;
	m_velocity = boat->m_velocity.m_linear;
	m_up = boat->m_waterSurface.m_found != 0 ? boat->m_waterSurface.m_usedNormal : g_SlVector4_YAxis;
	m_slipAngle = boat->m_slipAngle * kRadiansToDegrees;
	const float slip = boat->m_slipAngle / 0.87266463f;
	m_steer = -(slip < -1.0f ? -1.0f : (slip > 1.0f ? 1.0f : slip));
	const float throttle = boat->m_pControls->m_throttleAxis > boat->m_pControls->m_throttleAssist ? boat->m_pControls->m_throttleAxis : boat->m_pControls->m_throttleAssist;
	m_revFraction = throttle;
	m_sideHit = 0.0f;
	m_boostShake = boat->m_pControls->m_boost;
	const int reversing = boat->m_speed < 0.0f;
	const float braking = boat->m_pControls->m_brakeAxis * reversing != 0.0f ? 1.0f : 0.0f;
	m_brake = braking;
	m_airTime = boat->m_pInAir->m_airborneTime;
	if (m_justReset == 0 && !(dt <= 0.0f))
	{
		const SlVector4& target = boat->m_waterSurface.m_found != 0 ? boat->m_waterSurface.m_normal : m_smoothedUp;
		// a 60 Hz step's share for a step dt long (SeTickRate; at 60 Hz the original dt * 60 * 0.025)
		const float frames = SeTickRate::NForDt(dt);
		const float blend = frames == 1.0f ? dt * 60.0f * 0.025f : SeTickRate::Fraction(0.025f, frames);
		const SlVec current(m_smoothedUp);
		(SlVec::Splat(blend) * (SlVec(target) - current) + current).Store(m_smoothedUp);
	}
	else
	{
		m_smoothedUp = boat->m_waterSurface.m_found != 0 ? boat->m_waterSurface.m_normal : g_SlVector4_YAxis;
	}
	const SlVec up(m_smoothedUp);
	const SlVec nose(boat->m_worldTransform.row[2]);
	const SlVec forward = nose - SplatX(Dot3(nose, up)) * up;
	CopyMatrix(m_transform, boat->m_worldTransform);
	Cross3(up, forward).Store(m_transform.row[0]);
	Cross3(forward, SlVec(m_transform.row[0])).Store(m_transform.row[1]);
	Cross3(SlVec(m_transform.row[0]), SlVec(m_transform.row[1])).Store(m_transform.row[2]);
	Normalise3(SlVec(m_transform.row[0])).Store(m_transform.row[0]);
	Normalise3(SlVec(m_transform.row[1])).Store(m_transform.row[1]);
	Cross3(SlVec(m_transform.row[0]), SlVec(m_transform.row[1])).Store(m_transform.row[2]);
	Cross3(SlVec(m_transform.row[2]), SlVec(m_transform.row[0])).Store(m_transform.row[1]);
	float boost = 0.0f;
	if (m_brake == 0.0f)
	{
		const float most = boat->m_pControls->m_throttleAxis > boat->m_pControls->m_throttleAssist ? boat->m_pControls->m_throttleAxis : boat->m_pControls->m_throttleAssist;
		m_boostAmount = most;
		float brake = boat->m_pControls->m_brakeAxis;
		const BoatDriftState drift = boat->m_pDrift->m_state;
		if (drift == BoatDriftState_Entering || drift == BoatDriftState_Sliding)
		{
			brake = 0.0f;
		}
		boost = most - brake;
	}
	m_boostAmount = boost;
	m_justReset = 0;

	const BoatPhysics* const body = m_pPhysics;
	const SlVector4& normal = body->m_waterSurface.m_found != 0 ? body->m_waterSurface.m_normal : g_SlVector4_YAxis;
	const SlVec axisUp(m_up);
	const SlVec side(body->m_shapeTransform.row[0]);
	const SlVec across = Normalise3(side - SplatX(Dot3(axisUp, side)) * axisUp);
	const SlVec water(normal);
	const SlVec tilt = Normalise3(water - SplatX(Dot3(across, water)) * across);
	const SlVec ahead(body->m_shapeTransform.row[2]);
	const SlVec facing = Normalise3(ahead - SplatX(Dot3(ahead, axisUp)) * axisUp);
	const float cosine = Dot3(axisUp, tilt).X();
	const float angle = acosf(cosine < -1.0f ? -1.0f : (cosine > 1.0f ? 1.0f : cosine));
	m_slopeAngle = angle * kRadiansToDegrees;
	const float lean = Dot3(facing, tilt).X();
	const float sign = lean < 0.0f ? -1.0f : 1.0f;
	m_slopeAngle = -sign * m_slopeAngle;
	const BoatDriftState state = body->m_pDrift->m_state;
	m_drifting = state != BoatDriftState_None && state != BoatDriftState_WaitingForWater;
}
