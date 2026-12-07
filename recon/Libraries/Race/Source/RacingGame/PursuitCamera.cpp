// The camera that follows a racer after the end of a pursuit: it sits 40 units behind the racer on the line
// from the point of the racing line below the racer (smoothed, 10% per update) to the racer, 8 units ahead
// along the racer's heading, and looks at a point 3 units ahead of it. CheckCamerPos pulls the camera in
// front of anything the ray from the target to it hits.
// Identifiers that are not from the matched symbols are descriptive guesses: the member names (the
// first-update flag, the collision world, the smoothed offset, the subject object, the racing line tracker,
// the racer), kRayCast*, kSubject_*, kCamera*, the g_SlVector4_Zero, g_RacingLineSearchDistance (read as
// 10.0) and the local names. The "subject object" holds a velocity-like vector and the position.
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "PursuitEndCamera.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "SlPhysics/Common/Shared/SlCameraComponentCollisionInstance.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <string.h>
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class Racer;

namespace
{
	const float kRacingLineSearchDistance = 10.0f;
	const float kRacingLineAcross = 0.5f;               // NavRacingLineLocation::m_across
	const double kOffsetSmoothing = 0.1f;
	const float kBackDistance = 40.0f;
	const float kAheadDistance = 8.0f;
	const float kLookAheadDistance = 3.0f;
	const float kWallClearance = 2.0f;
}

PursuitEndCamera::PursuitEndCamera(Racer* racer)
	: SlCameraBase("Pursuit_Camera")
{
	m_pRacer = racer;
}

PursuitEndCamera::~PursuitEndCamera()
{
}

// The point the camera looks at: the racing line's surface point below the racer, smoothed.
// Without a tracker it is the zero vector.
void PursuitEndCamera::GetTargetPos(SlSimdMath::SlVector4& result)
{
	using namespace SlSimdMath;
	SlVec target(0.0f, 0.0f, 0.0f, 0.0f);

	if (m_pTracker != 0)
	{
		NavRacingLineLocation location;
		float distance;
		m_pTracker->GetPointDownRacingLine(kRacingLineSearchDistance, &location, &distance, 0, 0);
		location.m_across = kRacingLineAcross;

		const SlVec surface(location.LocalToWorldSurface()->m_position);
		const SlVec subjectPosition(m_pSubjectObject->m_worldTransform.row[3]);
		const SlVector4 relative = surface - subjectPosition;
		if (static_cast<int>(m_subjectChanged) != 0)
		{
			m_offset = relative;
		}

		SlSimdMath::SlVector4& offset = m_offset;
		offset.X() = static_cast<float>(offset.X() + (relative.X() - offset.X()) * kOffsetSmoothing);
		offset.Y() = static_cast<float>((relative.Y() - offset.Y()) * kOffsetSmoothing + offset.Y());
		offset.Z() = static_cast<float>((relative.Z() - offset.Z()) * kOffsetSmoothing + offset.Z());

		target = SlVec(m_offset) + subjectPosition;
	}
	target.Store(result);
}

// Moves cameraPosition to just in front of whatever lies between the target and it.
void PursuitEndCamera::CheckCamerPos(SlSimdMath::SlVector4& cameraPosition, SlSimdMath::SlVector4& targetPosition)
{
	using namespace SlSimdMath;
	SlCameraComponentCollisionInstance* const world = m_pCollision;
	if (world == 0)
	{
		return;
	}

	const SlVector4 direction = SlVec(cameraPosition) - targetPosition;
	SlCollisionRay* const ray = &world->m_ray;

	if (ray->RayCast(targetPosition, direction, 0xFFFFFFFF, 0, 0, 0.0f, 0xFFFFFFFF) != 0)
	{
		const SlVec hit(m_pCollision->m_ray.m_pResults->m_point);
		const SlVec toHit = Normalise3(hit - targetPosition);
		SetW(hit - toHit * SlVec::Splat(kWallClearance), SlVec(cOne)).Store(cameraPosition);
	}
}

void PursuitEndCamera::OnUpdate(float deltaTime)
{
	using namespace SlSimdMath;
	SlBody* const subject = m_pSubjectObject;
	const SlVector4 heading = subject->m_worldTransform.row[1];
	const SlVector4 position = subject->m_worldTransform.row[3];

	SlVector4 target;
	GetTargetPos(target);

	SlVector4 cameraPosition = Normalise3(SlVec(position) - SlVec(target)) * SlVec::Splat(kBackDistance) + SlVec(position) +
		SlVec::Splat(kAheadDistance) * SlVec(heading);
	SlVector4 lookAt = SlVec::Splat(kLookAheadDistance) * SlVec(heading) + SlVec(position);

	CheckCamerPos(cameraPosition, lookAt);

	m_info.m_up = heading;
	m_info.m_position = cameraPosition;
	m_info.m_lookAt = lookAt;
}
