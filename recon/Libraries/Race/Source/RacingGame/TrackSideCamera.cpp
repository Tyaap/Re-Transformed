#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/RacingGame/CameraApprovalViewerSubject.h"
#include "TrackSideCamera.h"
#include "TrackSideCameraCollisionListener.h"
#include "WeaponObject.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include <math.h>
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// A camera that stands beside the track and shows the race from there. Its parameters: the range of the random offset from the
// line, the distance within which a racer makes the position invalid, and the distance after which it is too far.
// Identifiers that are not from the matched symbols are descriptive guesses: kCamera_* (raw members of the flattened class),
// kObject_Flags (a flags field of a collision object), kObjectFlag_Camera and the locals.

class SlCameraComponentCollisionInstance;

namespace
{
	// raw members of TrackSideCamera
	const float kTooFarFactor = 1.25f;

	const unsigned int kObjectFlag_Camera = 0x10;
}

float g_TrackSideCamera_ShakeOuter = 8.0f;                                  // 0x00B87C9C  (8)
float g_TrackSideCamera_ShakeInner = 5.0f;                                  // 0x00B87D5C  (5)
float g_TrackSideCamera_ShakeSpeedLow = 15.0f;                        // 0x00B87DD8  (15)
float g_TrackSideCamera_ShakeSpeedHigh = 30.0f;                       // 0x00B87DDC  (30)
float g_TrackSideCamera_ShakeThreshold = 0.25f;                              // 0x00B87DE0  (0.25)

int TrackSideCamera::OnDistanceToFar(float distance)
{
	return distance > m_tooFarDistance * kTooFarFactor;
}

// OnGetShakeIntensity: the subject (its position and velocity) shakes the camera when it passes within 8 m (fully within 5 m),
// scaled by its speed in mph between 15 and 30; above a quarter the camera takes the subject's shake id. Returns the intensity.
// A new position (with the chance percent): the racing line point the "too far" distance down the line from the target's tracker
// (the racer's tracker, or the other one when the flag is set), at a random side of the cross section, with the cross section's up
// as the second vector; the position is lifted along it by a random height between the range minimum and maximum. Returns whether
// the line gave a position.
float TrackSideCamera::OnGetShakeIntensity()
{
	using namespace SlSimdMath;
	float intensity = 0.0f;
	const SlCameraSubject* const subject = m_pSubject;
	const float squared = LengthSq3(SlVec(m_info.m_position) - SlVec(subject->m_transform.row[3])).X();
	if (squared < g_TrackSideCamera_ShakeOuter * g_TrackSideCamera_ShakeOuter)
	{
		const float range = g_TrackSideCamera_ShakeOuter - g_TrackSideCamera_ShakeInner;
		if (range > 0.0f)
		{
			float closeness = 1.0f - (sqrtf(squared) - g_TrackSideCamera_ShakeInner) / range;
			closeness = closeness < 0.0f ? 0.0f : (closeness > 1.0f ? 1.0f : closeness);
			const float speed = static_cast<float>(Sqrt(LengthSq3(SlVec(subject->m_velocity))).X() * static_cast<double>(kMetresPerSecondToMph));
			if (speed > g_TrackSideCamera_ShakeSpeedLow)
			{
				if (!(speed > g_TrackSideCamera_ShakeSpeedHigh))
				{
					float fast = (speed - g_TrackSideCamera_ShakeSpeedLow) / (g_TrackSideCamera_ShakeSpeedHigh - g_TrackSideCamera_ShakeSpeedLow);
					fast = fast < 0.0f ? 0.0f : (fast > 1.0f ? 1.0f : fast);
					closeness = fast * closeness;
				}
				intensity = closeness < 0.0 ? 0.0f : closeness;
			}
			else
			{
				intensity = 0.0f;
			}
		}
		else
		{
			intensity = 1.0f;
		}
	}
	if (g_TrackSideCamera_ShakeThreshold < intensity && m_shot != m_currentShake)
	{
		m_currentShake = m_shot;
	}
	return intensity;
}

// The camera is invalid if any racer is closer than the invalid distance.
int TrackSideCamera::OnGetIsCameraValid()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* racer = 0;
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace)
		{
			racer = RaceHandler::m_ppCar[i];
		}

		const SlSimdMath::SlVec offset = SlSimdMath::SlVec(m_info.m_position) - SlSimdMath::SlVec(racer->GetPhysPosition());
		const float invalid = m_invalidDistance;
		const float squared = SlSimdMath::LengthSq3(offset).X();
		if (invalid * invalid > squared)
		{
			return 0;
		}
	}
	return 1;
}

void TrackSideCamera::SetParameters(float randomRangeMax, float randomRangeMin, float invalidDistance, float tooFarDistance)
{
	m_randomRangeMax = randomRangeMax;
	m_randomRangeMin = randomRangeMin;
	m_invalidDistance = invalidDistance;
	m_tooFarDistance = tooFarDistance;
}

// The constructor: the track side camera base, the collision listener and its camera, the default parameters (5, 2, 2, 50) and the
// camera ray collision type 6 (its definition's field).
TrackSideCamera::TrackSideCamera()
{
	m_listener.m_pCamera = this;
	m_randomRangeMax = 5.0f;
	m_randomRangeMin = 2.0f;
	m_currentShake = 0;
	m_invalidDistance = 2.0f;
	m_useModelTracker = 0;
	m_def.m_rayCollisionFlags = 6;
	m_tooFarDistance = 50.0f;
}

// The destructor: the collision listener goes back to its base class vtable.
TrackSideCamera::~TrackSideCamera()
{
}

int TrackSideCameraCollisionListener::GetMovementDir(const SlCameraComponentCollisionInstance& instance,
	SlSimdMath::SlVector4& direction,
	SlCollisionObject* first,
	SlCollisionObject* second,
	SlCollisionPoint* point)
{
	if ((first->m_userFlags & kObjectFlag_Camera) == 0 &&
		(second->m_userFlags & kObjectFlag_Camera) == 0)
	{
		return 0;
	}
	return 1;
}

int TrackSideCamera::OnFindNewPosition(SlSimdMath::SlVector4& position, SlSimdMath::SlVector4& up, float)
{
	if (RandGame.genrand_u32() % 100 > m_def.m_uPercentageUsed)
	{
		return 0;
	}
	int found = 0;
	float side = 0.0f;
	NavRacingLineTracker* tracker;
	if (m_useModelTracker != 0)
	{
		// the subject is a weapon object following the racing line (nothing on PC sets the flag)
		tracker = &static_cast<WeaponObject*>(m_pSubject->m_pOwner)->m_tracker;
	}
	else
	{
		tracker = &static_cast<Racer*>(m_pSubject->m_pOwner)->m_lineTracker;
	}
	float adjust = 0.0f;
	NavRacingLineLocation location;
	tracker->GetPointDownRacingLine(m_tooFarDistance, &location, &adjust, 0, 0);
	if (location.m_pLine != 0)
	{
		found = 1;
		side = (RandGame.genrand_u32() & 1) != 0 ? 0.0f : 1.0f;
		position = location.GetPointOnCrossSection(side, 0);
		location.GetTrackUp(&up);
	}
	const float height = RandGame.genrand_f32(m_randomRangeMin, m_randomRangeMax);
	(SlSimdMath::SlVec::Splat(height) * SlSimdMath::SlVec(up) + SlSimdMath::SlVec(position)).Store(position);
	return found;
}
