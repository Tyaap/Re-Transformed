#include "SeCore/Common/SeTickRate.h"
#include "Libraries/Race/Source/BehaviourAIPlaneBase.h"
#include "Libraries/Race/Source/BehaviourAITrackZone.h"
#include "BehaviourAIPlaneTrack.h"
#include "Libraries/Race/Source/BehaviourBase.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeCore/Common/SeClockManager.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "SlPhysics/Common/Aeroplane/SlAeroplaneDrift.h"
#include "NavTrackMarker.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "Libraries/Navigation/Game/Source/NavObjectCluster.h"
#include "Libraries/Navigation/Game/Source/NavObjectInfo.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/BehaviourAIBase.h"
#include "Message.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <math.h>
#include <float.h>

// The AI's "follow the track" behaviour while the vehicle is a plane. Members used here: the
// racer, its racing line tracker, the behaviour flags, throttle,
// the stick, the wanted sideways / vertical offsets from the racing line,
// the time until they change and the drift state.

// whether the plane may drift
void BehaviourAIPlaneTrack::SetDriftAllowed(int allowed)
{
	m_driftAllowed = allowed;
}

BehaviourAIPlaneTrack::BehaviourAIPlaneTrack()
{
	BehaviourBase::Reset();
}

BehaviourAIPlaneTrack::~BehaviourAIPlaneTrack()
{
	BehaviourBase::Reset();
}

void BehaviourAIPlaneTrack::UpdateDrift()
{
	const SlAeroplane* const plane = static_cast<const SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody);
	const float lean = plane->m_drift.m_driftDirection;
	const bool drifting = plane->m_drift.m_state != AeroplaneDriftState_None;
	const bool mustEnd = m_pRacer->GetVehicleSpeedMps() < 15.0f
		|| m_pRacer->GetAllStarDriveMode() != m_allStarDriveMode;
	if (m_driftState >= AIDriftState_Drifting && m_driftState != AIDriftState_Release && !drifting)
	{
		m_driftState = AIDriftState_None;
	}
	switch (m_driftState)
	{
	case AIDriftState_None:
	{
		m_pRacer->HandleInputDrift(0.0f);
		NavRacingLineTracker* const tracker = m_pTracker;
		if (tracker == 0 || tracker->IsOnTrack(0.0f, FLT_MAX, FLT_MAX) == 0 || m_driftAllowed == 0)
		{
			return;
		}
		const Siff::NavData::NavTrackMarker* const marker = CheckForTrackMarker(Siff::NavData::NavTrackMarker::eType_Drift, 1);
		if (marker == 0)
		{
			return;
		}
		Siff::NavData::TurnType side = marker->m_driftSide;
		if (side == Siff::NavData::kTurn_Straight)
		{
			side = m_pTracker->GetCurrentSeg()->m_turnType;
			for (unsigned int i = 0; i < 5 && side == Siff::NavData::kTurn_Straight;)
			{
				++i;
				side = m_pTracker->GetOffsetSegFromCurrent(i)->m_turnType;
			}
		}
		if (side == Siff::NavData::kTurn_Straight)
		{
			m_driftState = AIDriftState_None;
			return;
		}
		m_driftSide = side;
		m_driftState = AIDriftState_TurnIn;
		return;
	}
	case AIDriftState_TurnIn:
	{
		const Siff::NavData::TurnType side = m_driftSide;
		m_stickX = side == Siff::NavData::kTurn_Left ? 0.4f : -0.4f;
		if ((m_stickX > 0.3f && side == Siff::NavData::kTurn_Left) || (m_stickX < -0.3f && side == Siff::NavData::kTurn_Right))
		{
			m_driftState = AIDriftState_Start;
			return;
		}
		break;
	}
	case AIDriftState_Start:
	{
		m_pRacer->HandleInputAccel(1.0f);
		m_pRacer->HandleInputDrift(1.0f);
		const Siff::NavData::TurnType side = m_driftSide;
		m_stickX = side == Siff::NavData::kTurn_Left ? 0.4f : -0.4f;
		if ((side == Siff::NavData::kTurn_Left && lean > 0.0f) || (side == Siff::NavData::kTurn_Right && lean < 0.0f))
		{
			m_driftState = AIDriftState_Drifting;
		}
		break;
	}
	case AIDriftState_Drifting:
	{
		const Siff::NavData::NavTrackMarker* const marker = CheckForTrackMarker(Siff::NavData::NavTrackMarker::eType_Drift, 1);
		if (marker != 0)
		{
			Siff::NavData::TurnType side = marker->m_driftSide;
			if (side == Siff::NavData::kTurn_Straight)
			{
				side = m_pTracker->GetCurrentSeg()->m_turnType;
				for (unsigned int i = 0; i < 5 && side == Siff::NavData::kTurn_Straight;)
				{
					++i;
					side = m_pTracker->GetOffsetSegFromCurrent(i)->m_turnType;
				}
			}
			if (m_driftSide == side)
			{
				return;
			}
			m_driftSide = side;
			m_pRacer->HandleInputDrift(0.0f);
			m_driftState = AIDriftState_TurnIn;
			return;
		}
		m_pRacer->HandleInputAccel(1.0f);
		m_pRacer->HandleInputDrift(1.0f);
		break;
	}
	case AIDriftState_Hold:
		m_pRacer->HandleInputAccel(1.0f);
		m_pRacer->HandleInputDrift(1.0f);
		break;
	case AIDriftState_Release:
		m_pRacer->HandleInputDrift(0.0f);
		if (!drifting)
		{
			m_driftState = AIDriftState_None;
		}
		return;
	default:
		return;
	}
	if (CheckForTrackMarker(Siff::NavData::NavTrackMarker::eType_DriftEnd, 1) != 0 || mustEnd)
	{
		m_driftState = AIDriftState_Release;
	}
}

void BehaviourAIPlaneTrack::UpdateControls()
{
	if (m_pRacer->m_models[eVehicleType_Plane].m_pBody == 0)
	{
		return;
	}
	BehaviourAIBase::UpdateControls();
	UpdateSteeringTarget();
	UpdateSteering(m_stickX, m_stickY);
	UpdateSpeed();
	UpdateDrift();
	m_pRacer->HandleInputFlightStick(m_stickX, m_stickY);
	m_pRacer->HandleInputAccel(m_throttle);
}

float BehaviourAIPlaneTrack::UpdateSteeringDrift(Racer* racer, const SlSimdMath::SlVector4& target, float* angleOut, float* offsetOut,
	unsigned int* insideOut)
{
	using namespace SlSimdMath;
	const SlVector4 position = SlVec(racer->m_models[eVehicleType_Plane].m_pBody->m_worldTransform.row[3]);
	SlVector4 velocity = racer->GetLinVelocity();
	velocity = Normalise3(SlVec(velocity));
	SlVector4 up;
	racer->m_lineTracker.m_location.GetTrackUp(&up);
	const SlVec c = Cross3(SlVec(up), SlVec(target) - SlVec(position));
	const SlVec e = SlVec::Zero() - Cross3(SlVec(up), c);
	const float angle = -Dot3(Cross3(SlVec(velocity), SlVec(up)), Normalise3(e)).X();
	unsigned int inside = 0;
	float offset = racer->GetDriftDirection();
	float lockAngle;
	if ((angle < -0.25f && offset < 0.0f) || (angle > 0.25f && offset > 0.0f))
	{
		lockAngle = kHalfPi;
		offset = -offset;
	}
	else
	{
		if ((angle < 0.0f && offset < 0.0f) || (angle > 0.0f && offset > 0.0f))
		{
			lockAngle = -0.17453292f;
		}
		else
		{
			lockAngle = kDegreesToRadians;
		}
		inside = 1;
		offset = offset + offset;
	}
	const float ratio = angle / lockAngle;
	float steering = -1.0f;
	if (!(ratio < -1.0f))
	{
		steering = ratio;
		if (ratio > 1.0f)
		{
			steering = 1.0f;
		}
	}
	if (offsetOut != 0)
	{
		*offsetOut = offset;
	}
	if (angleOut != 0)
	{
		*angleOut = angle;
	}
	if (insideOut != 0)
	{
		*insideOut = inside;
	}
	return steering;
}

void BehaviourAIPlaneTrack::UpdateSteeringTarget()
{
	using namespace SlSimdMath;
	if (m_pTracker == 0 || m_pRacer == 0)
	{
		return;
	}
	float sideOffset = m_sideOffset;
	const float speed = Sqrt(LengthSq3(SlVec(m_pRacer->m_models[eVehicleType_Plane].m_pBody->m_velocity.m_linear))).X();
	// (needs a slower tick, 60 Hz: the search is costly, so the racers take turns, one a 60 Hz tick as the original's, and
	// see the track afresh as often as then)
	if (m_lineOffsetDirty != 0
		|| (m_pRacer->m_index == SeClockManager::ms_pSE_RTTI_SINGLETON->m_updateTicks % RaceHandler::m_iNumActiveRacers &&
			SeTickRate::IsBaseTick() != 0))
	{
		m_navCluster.OnUpdate(m_pTracker, speed, &sideOffset);
		m_lineOffsetDirty = 0;
	}
	const double lookAhead = speed + speed;
	m_lookAhead = static_cast<float>(15.0f > lookAhead ? 15.0f : (70.0f < lookAhead ? 70.0f : lookAhead));
	const NavRacingLineTracker* const tracker = m_pTracker;
	const SlVector4 smooth = tracker->m_location.GetSmoothPointOnRacingLine(tracker->m_location.m_segment, tracker->m_location.m_along);
	if (m_lineChanged != 0)
	{
		m_lookAhead = m_lookAhead + 0.0f;
	}
	Racer* const racer = m_pRacer;
	const SlVector4& position = racer->m_models[eVehicleType_Plane].m_pBody->m_shapeTransform.row[3];
	float rise = smooth.Y() - position.Y();
	rise = fabsf(rise);
	m_lookAhead = rise + m_lookAhead;
	if ((racer->m_statusController.m_activeStatusMask & status_AllStar) != 0 &&
		racer->GetAllStarDriveMode() != eDriveMode_Plane)
	{
		m_lookAhead = 35.0f;
	}
	if (0.0f < m_rejoinTimer)
	{
		if (m_pRacer->IsDrifting() != 0)
		{
			m_rejoinTimer = 0.0f;
		}
		NavRacingLineLocation location;
		float distance = 0.0f;
		m_pTracker->GetPointDownRacingLine(10.0f, &location, &distance, 0, 0);
		location.m_across = m_rejoinAcross;
		location.LocalToWorldSurface();
		m_rejoinTracker.m_location = location;
		m_rejoinTracker.m_navObjectInfo.Setup(eNavObjectType_Rejoin, 2.0f, 0.0f, 200.0f, NavObjectInfo::kFlag_InstanceSurface | NavObjectInfo::kKind_Static | NavObjectInfo::kClass_High | NavObjectInfo::kFlag_Level4, -200.0f);
		m_rejoinTracker.UpdatePosition(m_rejoinTracker.GetWorldPos(), 1);
		const Racer* const owner = m_pRacer;
		m_rejoinTracker.m_navObjectInfo.m_objectMask = 1 << owner->m_index;
		m_navCluster.m_typeMasks[eNavObjectType_Rejoin] = 1 << owner->m_index;
		m_rejoinTimer -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	}
	else
	{
		m_rejoinTracker.m_navObjectInfo.Setup(eNavObjectType_None, 2.0f, 10.0f, 200.0f, NavObjectInfo::kKind_Static | NavObjectInfo::kFlag_Inactive, 0.0f);
		m_navCluster.m_typeMasks[eNavObjectType_Rejoin] = 0xFFFFFFFF;
	}
	bool straight = true;
	if ((m_pRacer->m_statusController.m_activeStatusMask & status_AllStar) != 0 &&
		m_pRacer->GetAllStarDriveMode() != eDriveMode_Plane)
	{
		straight = false;
	}
	Siff::NavData::Navigation* const navigation = Siff::NavData::Navigation::s_pNavigation;
	if (navigation == 0)
	{
		return;
	}
	SlVector4 direction;
	SlVector4 steering;
	for (;;)
	{
		SlVector4 target;
		m_navCluster.m_route.GetSteeringTargetUsingMeters(target, position, m_lookAhead, &direction, 0);
		m_steeringTarget = target;
		if (m_lineChanged == 0)
		{
			float height = 0.0f;
			if ((m_pRacer->m_statusController.m_activeStatusMask & status_AllStar) == 0 ||
				m_pRacer->GetAllStarDriveMode() == eDriveMode_Plane)
			{
				const Siff::NavData::NavWaypoint* const from = m_pTracker->m_location.m_pLink->m_pFrom;
				if (m_heightOffset < from->m_heightBelow)
				{
					height = from->m_heightBelow;
				}
				else if (m_heightOffset > from->m_heightAbove)
				{
					height = from->m_heightAbove;
				}
				else
				{
					height = m_heightOffset;
				}
			}
			m_steeringTarget.Y() += height;
		}
		steering = m_steeringTarget;
		if (straight)
		{
			break;
		}
		const SlVec velocity(m_pRacer->m_models[eVehicleType_Plane].m_pBody->m_velocity.m_linear);
		const float forward = Dot3(Normalise3(velocity), SlVec(steering) - SlVec(position)).X();
		if (forward > 30.0)
		{
			break;
		}
		const float further = m_lookAhead + 25.0f;
		m_lookAhead = further;
		if (further > 100.0)
		{
			break;
		}
		const float trackDist = m_pTracker->GetTrackDist();
		navigation->AddTrackDist(trackDist, further);
		SlVector4 next;
		steering = m_navCluster.m_route.GetSteeringTargetUsingMeters(next, position, m_lookAhead, &direction, 0);
	}
	SlVector4 result;
	if (m_mode != 0)
	{
		result = GetMatchingPointAcrossTrack(m_pTracker, position, steering);
	}
	else
	{
		SlVector4 nearest;
		SlVector4 nearestDirection;
		m_navCluster.m_route.GetSteeringTargetUsingMeters(nearest, position, 0.0f, &nearestDirection, 0);
		const SlVec across = SplatX(Dot3(SlVec(m_pTracker->m_location.m_position) - SlVec(nearest), SlVec(nearestDirection)));
		result = across * SlVec(direction) * SlVec::Splat(0.0f) + SlVec(steering);
	}
	m_steeringTarget = result;
	if (m_lineChanged != 0)
	{
		m_steeringTarget.Y() = m_steeringTarget.Y() + 10.0f;
	}
}

void BehaviourAIPlaneTrack::UpdateSpeed()
{
	using namespace SlSimdMath;
	const float speed = Sqrt(LengthSq3(SlVec(m_pRacer->m_models[eVehicleType_Plane].m_pBody->m_velocity.m_linear))).X();
	if (speed > m_targetSpeed)
	{
		m_throttle = 0.0f;
		return;
	}
	m_throttle = 1.0f;
}

void BehaviourAIPlaneTrack::UpdateSteering(float& steering, float& pitch)
{
	BehaviourAIPlaneBase::UpdateSteering(steering, pitch);
	const AIDriftState state = m_driftState;
	if (state != AIDriftState_Start && state != AIDriftState_TurnIn && m_pRacer->IsDrifting() != 0)
	{
		m_navCluster.m_searchMask |= NavObjectCluster::kSearch_SkipLevel1;
		const float drift = UpdateSteeringDrift(m_pRacer, m_steeringTarget, &m_driftAngle, &m_nextA, 0);
		m_stickX = drift;
		steering = drift;
	}
	float push = 0.0f;
	float throttle = 1.0f;
	if (m_pRacer->m_controlFlip <= -1)
	{
		m_drawn = 0.0f;
		m_wobbleTimer = -1.0f;
	}
	else
	{
		const AIProfile_Abilities* const setup = m_pAbilities;
		if (setup == 0)
		{
			m_throttle = throttle * m_throttle;
		}
		else
		{
			if (m_wobbleTimer > 0.0f)
			{
				m_wobbleTimer -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
			}
			else
			{
				m_wobbleTimer = RandGame.genrand_f32(setup->m_flippyErrorChangeTimeMin, setup->m_flippyErrorChangeTimeMax);
				const AIProfile_Abilities* const current = m_pAbilities;
				const float drawn = RandGame.genrand_f32(current->m_flippyMinSteeringError, current->m_flippyMaxSteeringError);
				m_drawn = drawn;
				const float across = m_pTracker->m_location.m_across;
				if (!(across < 0.2f))
				{
					if (across > 0.8f)
					{
						m_drawn = -drawn;
					}
					else
					{
						unsigned int random = RandGame.genrand_u32();
						m_drawn = ((random & 1) != 0 ? 1.0f : -1.0f) * m_drawn;
					}
				}
			}
			push = m_drawn;
			throttle = m_pAbilities->m_flippySpeedMul;
			m_throttle = throttle * m_throttle;
		}
	}
	m_throttle = throttle * m_throttle;
	const int flip = m_pRacer->m_controlFlip;
	if (flip == 0 || flip == 2)
	{
		steering = -steering;
		steering = steering + push < -1.0 ? -1.0f : (steering + push > 1.0f ? 1.0f : steering + push);
	}
	const int again = m_pRacer->m_controlFlip;
	if (again != 1 && again != 2)
	{
		return;
	}
	pitch = -pitch;
	pitch = pitch + push < -1.0 ? -1.0f : (pitch + push > 1.0f ? 1.0f : pitch + push);
}

void BehaviourAIPlaneTrack::ChangeRacingLineOffsets()
{
	// again in 10 to 20 seconds; up to 5 m either side, 1 to 3 m above the line
	m_offsetChangeTimer = RandGame.genrand_f32(10.0f, 20.0f);
	m_sideOffset = RandGame.genrand_f32(-5.0f, 5.0f);
	const float random = RandGame.genrand_f32();
	m_heightOffset = random + random + 1.0f;
}

void BehaviourAIPlaneTrack::OnMsg(Message* message)
{
	BehaviourAIBase::OnMsg(message);
	Racer* const racer = m_pRacer;
	if (racer == 0)
	{
		return;
	}
	const SlSimdMath::SlVector4 position(racer->m_models[eVehicleType_Plane].m_pBody->m_shapeTransform.row[3]);
	float longest = 1.0f;
	switch (message->m_id)
	{
	case MSG_LANDPLANE:
	{
		FindRacingLineParams params;
		params.m_position = position;
		params.m_lineMaskPicked = Siff::NavData::NavRacingLine::eLineFlag_Car;
		params.m_lineMask = Siff::NavData::NavRacingLine::eLineFlag_Car;
		m_pTracker->PickRandomSafeRacingLine(params);
		m_lineChanged = 1;
		return;
	}
	case MSG_WEAPON_HIT:
		longest = 5.0f;
		break;
	case MSG_SET_AI_CATCHUP:
		m_targetSpeed = message->m_payloadFloat;
		m_aimFlag = message->m_payload[1] & AIZoneFlag_Boost;
		m_driftAllowed = 0;
		return;
	case MSG_SET_AI_WEAPONFIRED:
		break;
	case MSG_EXIT_GRID_BEHAVIOUR:
	{
		m_rejoinTimer = RandGame.genrand_f32(4.0f, 6.0f);
		const float offset = m_pTracker->GetRacingLineOffset();
		m_nextA = offset;
		m_nextB = offset;
		m_sideOffset = offset;
		m_offsetChangeTimer = RandGame.genrand_f32(10.0f, 20.0f);
		m_heightOffset = 0.0f;
		return;
	}
	default:
		return;
	}
	if (RandGame.genrand_f32(0.0f, 1.0f) < 0.8f)
	{
		m_hesitating = 1;
		m_hesitateTime = RandGame.genrand_f32(0.75f, longest);
	}
}

void BehaviourAIPlaneTrack::OnEnter()
{
	BehaviourAIPlaneBase::OnEnter();
	m_pRacer->PickRandomSafeRacingLineForDriveMode(0, 1, 0, 1);
	m_lineChanged = 0;
	m_aimFlag = 0;
	m_hesitating = 0;
	m_sideOffset = RandGame.genrand_f32(-5.0f, 5.0f);
	const float random = RandGame.genrand_f32();
	m_heightOffset = random + random + 1.0f;
	m_hesitateTime = 0.0f;
	m_rejoinTimer = -1.0f;
	m_pTracker->m_heightLimit = 100.0f;
	m_navCluster.m_searchMask |= NavObjectCluster::kSearch_SkipLevel1;
	ChangeRacingLineOffsets();
	m_navCluster.SetSearchFlags(NavObjectCluster::kSearch_SkipCarPods | NavObjectCluster::kSearch_SkipBoatPods | NavObjectCluster::kSearch_SkipCarOnly | NavObjectCluster::kSearch_SkipBoatOnly);
	m_navCluster.ClearSearchFlags(NavObjectCluster::kSearch_SkipPlanePods | NavObjectCluster::kSearch_SkipPlaneOnly);
	m_unknown1F4 = 0.0f;
	m_driftAllowed = 0;
	m_driftState = AIDriftState_None;
	if (m_pRacer->IsDrifting() != 0)
	{
		m_driftState = AIDriftState_Release;
	}
	m_rejoinAcross = m_pTracker->m_location.m_across;
	m_navCluster.m_searchMode = 1;
}

void BehaviourAIPlaneTrack::OnUpdate()
{
	BehaviourAIPlaneBase::OnUpdate();
	const float remaining = m_offsetChangeTimer - SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	m_offsetChangeTimer = remaining;
	if (remaining < 0.0f)
	{
		ChangeRacingLineOffsets();
	}
	m_allStarDriveMode = m_pRacer->GetAllStarDriveMode();
}
