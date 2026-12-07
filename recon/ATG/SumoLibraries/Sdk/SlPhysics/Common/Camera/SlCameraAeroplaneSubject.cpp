// A game camera's subject on an aeroplane: a camera subject watching the aeroplane's physics.
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "SlCameraAeroplaneSubject.h"
#include "SlPhysics/Common/Camera/SlCameraSubject.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlMathsConstants.h"

SlCameraAeroplaneSubject::SlCameraAeroplaneSubject(SlAeroplane& physics)
{
	m_pPhysics = &physics;
}

// Destroying the subject lets go of the vehicle.
SlCameraAeroplaneSubject::~SlCameraAeroplaneSubject()
{
	m_pPhysics = 0;
}

// The subject follows the aeroplane: its matrix, the extent of its collision box, its velocity,
// the up axis of its track frame; no air time, acceleration flags or steering; the boost is the
// larger of throttle and assist less the brake (none while drifting), the shake the boost axis,
// the slope the negated track pitch in degrees, drifting while the drift runs.
void SlCameraAeroplaneSubject::Update(float)
{
	if (m_pPhysics == 0)
	{
		return;
	}
	using namespace SlSimdMath;
	CopyMatrix(m_transform, m_pPhysics->m_worldTransform);
	const SlAeroplane* const plane = m_pPhysics;
	(SlVec(plane->m_setup.m_general.m_collisionBodyMax) - SlVec(plane->m_setup.m_general.m_collisionBodyMin)).Store(m_size);
	m_velocity = plane->m_velocity.m_linear;
	m_airTime = 0.0f;
	m_slipAngle = 0.0f;
	m_up = plane->m_trackFrame.row[1];
	m_revFraction = 0.0f;
	m_steer = 0.0f;
	const float throttle = plane->m_controls.m_throttleAxis > plane->m_controls.m_throttleAssist ? plane->m_controls.m_throttleAxis : plane->m_controls.m_throttleAssist;
	m_boostAmount = throttle;
	float brake = plane->m_controls.m_brakeAxis;
	if (plane->m_drift.m_state != AeroplaneDriftState_None)
	{
		brake = 0.0f;
	}
	m_pCollisionObject = const_cast<SlAeroplane*>(plane);
	m_boostAmount = throttle - brake;
	m_sideHit = 0.0f;
	m_boostShake = plane->m_controls.m_boostAxis;
	m_slopeAngle = -(plane->m_trackPitch * kRadiansToDegrees);
	m_drifting = plane->m_drift.m_state != AeroplaneDriftState_None;
}
