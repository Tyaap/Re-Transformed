#include "SeCore/Common/SeTickRate.h"
#include "Libraries/Race/Source/AIProfileTypes.h"
#include "Libraries/Race/Source/BehaviourAITrackZone.h"
#include "BehaviourAIBoatBase.h"
#include "BehaviourAIBoatTrack.h"
#include "Libraries/Race/Source/BehaviourBase.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "Message.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeCore/Common/SeClockManager.h"
#include "NavTrackMarker.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "Libraries/Navigation/Game/Source/NavObjectCluster.h"
#include "Libraries/Navigation/Game/Source/NavObjectInfo.h"
#include "AIArmMessage.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "RaceHandler.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "SlPhysics/Common/Shared/SlStuntDirection.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <math.h>
#include <float.h>

// whether the boat may drift in the current speed zone
void BehaviourAIBoatTrack::SetDriftAllowed(int allowed)
{
	m_canDrift = allowed;
}

BehaviourAIBoatTrack::BehaviourAIBoatTrack()
{
	BehaviourBase::Reset();
}

BehaviourAIBoatTrack::~BehaviourAIBoatTrack()
{
	BehaviourBase::Reset();
}

void BehaviourAIBoatTrack::OnEnter()
{
	BehaviourAIBase::OnEnter();
	m_lineOffset = 0.0f;
	m_pRacer->PickRandomSafeRacingLineForDriveMode(0, 1, 0, 1);
	m_pTracker->PickRandomRacingLineFromCurrentWaypoint(0xFFFFFFFF, 0x280);

	m_throttle = 1.0f;
	m_speedLimit = FLT_MAX;
	m_pBoatControls = static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->m_pControls;
	m_fullThrottle = 0;
	m_timer = 0.0f;
	m_canDrift = 1;
	m_noOvertakeLatched = 1;
	m_pTracker->m_heightLimit = 20.0f;
	m_trackSide = m_pTracker->m_location.m_across;
	m_driftState = AIDriftState_None;
	m_offTrack = 0;
	m_lineChangeTimer = -1.0f;
	m_offLineTimer = 0.0f;
	m_steerAngle = 0.0f;
	m_lastDriftAngle = 0.0f;
}

void BehaviourAIBoatTrack::UpdateSpeed()
{
	const Racer* const racer = m_pRacer;
	const float speed = static_cast<const BoatPhysics*>(racer->m_models[eVehicleType_Boat].m_pBody)->m_speed;
	const float scaledTopSpeed = static_cast<float>((racer)->m_topSpeedMph * kMphToMetresPerSecond);
	m_brake = 0.0f;
	if (scaledTopSpeed == 0.0f)
	{
		m_throttle = 0.0f;
		return;
	}

	m_throttle = 1.0f;
	if (speed > m_speedLimit || m_offTrack != 0)
	{
		// over the zone's limit (or off the track): ease off, brake when really fast
		static_cast<BoatPhysics*>(racer->m_models[eVehicleType_Boat].m_pBody)->m_brakeThisFrame = 1;
		if (speed > 50.0f)
		{
			m_throttle = 0.01f;
			m_brake = 0.05f;
		}
	}
	else
	{
		m_throttle = 1.0f;
	}
	if (m_fullThrottle != 0)
	{
		m_pBoatControls->m_boostActive = 1.0f;
	}
}

void BehaviourAIBoatTrack::UpdateDrift()
{
	const int drifting = m_pRacer->IsDrifting();
	const float direction = m_pRacer->GetDriftDirection();
	const float speed = m_pRacer->GetVehicleSpeedMps();
	if (m_driftState >= AIDriftState_Drifting && m_driftState != AIDriftState_Release && drifting == 0)
	{
		m_driftState = AIDriftState_None;
	}
	switch (m_driftState)
	{
	case AIDriftState_None:
	{
		m_pRacer->HandleInputDrift(0.0f);
		NavRacingLineTracker* const tracker = m_pTracker;
		if (tracker == 0 || tracker->IsOnTrack(0.0f, FLT_MAX, FLT_MAX) == 0 || m_canDrift == 0)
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
		const float lean = m_pBoatControls->m_steer;
		m_steer = side == Siff::NavData::kTurn_Left ? 0.4f : -0.4f;
		if ((lean > 0.3f && side == Siff::NavData::kTurn_Left) || (lean < -0.3f && side == Siff::NavData::kTurn_Right))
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
		m_steer = side == Siff::NavData::kTurn_Left ? 0.6f : -0.6f;
		if ((side == Siff::NavData::kTurn_Left && direction > 0.0f) || (side == Siff::NavData::kTurn_Right && direction < 0.0f))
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
		if (drifting == 0)
		{
			m_driftState = AIDriftState_None;
		}
		return;
	default:
		return;
	}
	if (CheckForTrackMarker(Siff::NavData::NavTrackMarker::eType_DriftEnd, 1) != 0 || speed < 25.0f)
	{
		m_driftState = AIDriftState_Release;
	}
}

void BehaviourAIBoatTrack::UpdateSteeringDrift()
{
	using namespace SlSimdMath;
	const SlBody* const body = m_pRacer->m_models[eVehicleType_Boat].m_pBody;
	const SlVector4 up = SlVec(body->m_worldTransform.row[1]);
	const SlVector4 position = SlVec(body->m_worldTransform.row[3]);
	const SlVec velocity = SlVec(m_pRacer->GetLinVelocity());
	float steering = 0.0f;
	const SlVec n = Normalise3(velocity);
	const SlVec c = Cross3(SlVec(up), SlVec(m_targetPoint) - SlVec(position));
	const SlVec e = SlVec::Zero() - Cross3(SlVec(up), c);
	const float angle = -Dot3(Cross3(n, SlVec(up)), Normalise3(e)).X();
	bool inside = false;
	bool overSteer = false;
	const float direction = m_pRacer->GetDriftDirection();
	const AIVehicleHandlingSetup& setup = m_pProfile->m_boat;
	float lockAngle;
	float offset;
	if ((angle < -setup.m_driftSteerAngleCounterEngage && direction < 0.0f) || (setup.m_driftSteerAngleCounterEngage < angle && direction > 0.0f))
	{
		overSteer = true;
		lockAngle = setup.m_driftSteerMaxAngle * kDegreesToRadians;
		offset = -direction;
	}
	else
	{
		if ((angle < 0.0f && direction < 0.0f) || (angle > 0.0f && direction > 0.0f))
		{
			lockAngle = setup.m_driftSteerMaxAngleCounter * kDegreesToRadians;
		}
		else
		{
			lockAngle = kDegreesToRadians;
		}
		inside = true;
		offset = direction + direction;
	}
	m_lineOffset = offset;
	const float lineOffset = m_pTracker->GetRacingLineOffset();
	bool wide;
	if (direction < 0.0f)
	{
		wide = lineOffset < -5.0f;
	}
	else
	{
		wide = direction > 0.0f && lineOffset > 5.0f;
	}
	if (!wide && inside)
	{
		if (m_pProfile->m_boat.m_driftOverSteerAngleEngage < fabsf(angle))
		{
			const float timer = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime + m_offLineTimer;
			m_offLineTimer = timer;
			if (m_pProfile->m_boat.m_driftOverSteerBailTime < timer)
			{
				m_driftState = AIDriftState_Release;
				m_offLineTimer = 0.0f;
			}
		}
		else
		{
			m_offLineTimer = 0.0f;
		}
	}
	m_offTrack = 0;
	if (overSteer)
	{
		if (m_pTracker->m_location.GetDistanceToClosestTrackEdge(1) < 4.0f)
		{
			const float size = fabsf(angle);
			if (m_pProfile->m_boat.m_driftUnderSteerAngleEngage < size
				&& (m_lastDriftAngle == 0.0f || m_lastDriftAngle < size))
			{
				m_offTrack = 1;
				// (the angle may fall this fast, in radians a second: the original's 0.05 an update)
				const float kFallRate = 3.0f;
				m_lastDriftAngle = size - kFallRate * SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
			}
		}
	}
	else
	{
		m_lastDriftAngle = 0.0f;
	}
	m_steerAngle = angle;
	if (lockAngle != 0.0f)
	{
		const float ratio = angle / lockAngle;
		steering = -1.0f;
		if (!(ratio < -1.0f))
		{
			steering = ratio;
			if (ratio > 1.0f)
			{
				steering = 1.0f;
			}
		}
	}
	m_steer = steering;
}

void BehaviourAIBoatTrack::UpdateFlippyEffect()
{
	if (m_pRacer->m_controlFlip <= -1)
	{
		m_drawn = 0.0f;
		m_wobbleTimer = -1.0f;
		return;
	}
	const AIProfile_Abilities* const setup = m_pAbilities;
	float push = 0.0f;
	float throttle = 1.0f;
	if (setup != 0)
	{
		if (m_wobbleTimer > 0.0f)
		{
			m_wobbleTimer -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		}
		else
		{
			m_wobbleTimer = RandGame.genrand_f32(setup->m_flippyErrorChangeTimeMin, setup->m_flippyErrorChangeTimeMax);
			const float drawn = RandGame.genrand_f32(m_pAbilities->m_flippyMinSteeringError, m_pAbilities->m_flippyMaxSteeringError);
			m_drawn = drawn;
			const float across = m_pTracker->m_location.m_across;
			if (!(0.2f > across))
			{
				if (!(across > 0.8f))
				{
					unsigned int random = RandGame.genrand_u32();
					m_drawn = m_drawn * ((random & 1) == 0 ? -1.0f : 1.0f);
				}
				else
				{
					m_drawn = -drawn;
				}
			}
		}
		push = m_drawn;
		throttle = m_pAbilities->m_flippySpeedMul;
	}
	m_steer = -m_steer;
	const float wanted = m_steer + push;
	float clamped = -1.0f;
	if (!(-1.0 > wanted))
	{
		clamped = wanted > 1.0f ? 1.0f : wanted;
	}
	m_steer = clamped;
	m_throttle = m_throttle * throttle;
}

void BehaviourAIBoatTrack::UpdateStunts()
{
	float toLine = static_cast<float>(static_cast<double>(m_lineOffset) - m_pTracker->GetRacingLineOffset());
	if (m_pRacer->IsDrifting() != 0 || m_pRacer->GetVehicleSpeedMps() < 25.0)
	{
		return;
	}
	m_pRacer->HandleInputStunt(eStuntDirection_None);
	if (m_timer > 0.0f)
	{
		m_timer -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		return;
	}
	if (m_noOvertakeLatched == 0 || m_pRacer->GetIsPerformingStunt() != 0)
	{
		return;
	}
	SlSimdMath::SlVector4 depth;
	SlSimdMath::SlVec(_mm_set_ps(3.0f, 3.0f, 3.0f, 3.0f)).Store(depth);
	const SlSimdMath::SlVector4& position = m_pRacer->GetPhysPosition();
	SlSimdMath::SlVector4 below;
	(SlSimdMath::SlVec(position) - SlSimdMath::SlVec(g_SlVector4_YAxis) * SlSimdMath::SlVec(depth)).Store(below);
	WaterSurfaceProperties water(1);
	if (Racer::GetWaterProperties3(below, water) != 0)
	{
		return;
	}
	// off either side of the racing line's width: four metres that way
	if (m_pRacer->m_lineTracker.m_location.m_across < 0.0f)
	{
		toLine = -4.0f;
	}
	else if (m_pRacer->m_lineTracker.m_location.m_across > 1.0f)
	{
		toLine = 4.0f;
	}
	const float side = m_pTracker->m_location.m_across;
	const int offTrack = m_pTracker->IsOnTrack(0.1f, FLT_MAX, FLT_MAX) == 0;
	const float roll = m_pRacer->GetStuntDistanceRoll();
	const float airTime = static_cast<float>(static_cast<double>(m_pRacer->m_stuntTime) - m_pRacer->GetStuntTimeRemaining());
	if (fabsf(toLine) > roll || offTrack != 0)
	{
		if (!(airTime > 1.2f))
		{
			return;
		}
		if (fabsf(m_steerAngle) < 0.3f)
		{
			if (toLine > 0.0f && side > 0.3f)
			{
				m_pRacer->HandleInputStunt(eStuntDirection_Left);
				m_timer = 0.1f;
			}
			else if (side < 0.7f)
			{
				m_pRacer->HandleInputStunt(eStuntDirection_Right);
				m_timer = 0.1f;
			}
			return;
		}
	}
	if (airTime > 1.2f && m_pRacer->GetIsPerformingStunt() == 0)
	{
		unsigned int random = RandGame.genrand_u32();
		m_pRacer->HandleInputStunt(static_cast<int>((~random & 1) | eStuntDirection_Forward));
		m_timer = 0.1f;
	}
}

void BehaviourAIBoatTrack::UpdateSteeringTarget()
{
	using namespace SlSimdMath;
	Siff::NavData::Navigation* const navigation = Siff::NavData::Navigation::s_pNavigation;
	if (navigation == 0)
	{
		return;
	}
	if (m_lineChangeTimer > 0.0f)
	{
		if (m_pRacer->IsDrifting() != 0)
		{
			m_lineChangeTimer = 0.0f;
		}
		NavRacingLineLocation location;
		float distance = 0.0f;
		m_pTracker->GetPointDownRacingLine(10.0f, &location, &distance, 0, 0);
		location.m_across = m_trackSide;
		location.LocalToWorldSurface();
		m_rejoinTracker.m_location = location;
		m_rejoinTracker.m_navObjectInfo.Setup(eNavObjectType_Rejoin, 2.0f, 0.0f, 200.0f, NavObjectInfo::kFlag_InstancePlain | NavObjectInfo::kKind_Static | NavObjectInfo::kClass_High | NavObjectInfo::kFlag_Level4, -200.0f);
		m_rejoinTracker.UpdatePosition(m_rejoinTracker.GetWorldPos(), 1);
		m_rejoinTracker.m_navObjectInfo.m_objectMask = 1 << m_pRacer->m_index;
		m_navCluster.m_typeMasks[eNavObjectType_Rejoin] = 1 << m_pRacer->m_index;
		const float frameTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		const float left = m_lineChangeTimer - frameTime;
		m_lineChangeTimer = left;
		if (left < 0.0f)
		{
			m_nextB = m_lineOffset;
		}
	}
	else
	{
		m_rejoinTracker.m_navObjectInfo.Setup(eNavObjectType_None, 2.0f, 10.0f, 200.0f, NavObjectInfo::kKind_Static | NavObjectInfo::kFlag_Inactive, 0.0f);
		m_navCluster.m_typeMasks[eNavObjectType_Rejoin] = 0xFFFFFFFF;
		const float gap = m_nextB - m_lineOffset;
		if (gap < 0.0f)
		{
			const float frameTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
			m_lineOffset = static_cast<float>(m_lineOffset - frameTime * 0.4f);
		}
		else
		{
			const float frameTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
			m_lineOffset = static_cast<float>(frameTime * 0.4f + m_lineOffset);
		}
		const float frameTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		const float delay = m_rollDelay - frameTime;
		m_rollDelay = delay;
		if (delay < 0.0f && m_driftState == AIDriftState_None)
		{
			m_rollDelay = RandGame.genrand_f32(10.0f, 20.0f);
			m_nextB = RandGame.genrand_f32(-3.0f, 3.0f);
			if (RandGame.genrand_f32(0.0f, 1.0f) < 0.2f && m_pTracker->GetTrackDistToRouteMerge() > 100.0)
			{
				m_pTracker->PickRandomRacingLineFromCurrentWaypoint(0xFFFFFFFF, 0x280);
			}
		}
	}
	const float speed = static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->m_speed;
	// (needs a slower tick, 60 Hz: the search is costly, so the racers take turns, one a 60 Hz tick as the original's, and
	// see the track afresh as often as then)
	if (m_lineOffsetDirty != 0
		|| (m_pRacer->m_index == SeClockManager::ms_pSE_RTTI_SINGLETON->m_updateTicks % RaceHandler::m_iNumActiveRacers &&
			SeTickRate::IsBaseTick() != 0))
	{
		m_navCluster.OnUpdate(m_pTracker, speed, &m_lineOffset);
		m_lineOffsetDirty = 0;
	}
	const float lookAhead = speed + speed;
	m_lookAhead = static_cast<float>(10.0 > lookAhead ? 10.0 : (50.0 < lookAhead ? 50.0 : lookAhead));
	const SlBody* const body = m_pRacer->m_models[eVehicleType_Boat].m_pBody;
	const SlVector4& position = body->m_shapeTransform.row[3];
	int onWater = 1;
	if (m_pRacer->GetTimeInAir() > 0.02f)
	{
		SlVector4 below;
		static const __declspec(align(16)) float kProbeDepth[4] = { 3.0f, 3.0f, 3.0f, 3.0f };
		(SlVec(position) - SlVec(_mm_load_ps(kProbeDepth)) * SlVec(g_SlVector4_YAxis)).Store(below);
		WaterSurfaceProperties water(1);
		if (Racer::GetWaterProperties3(below, water) == 0)
		{
			onWater = 0;
		}
	}
	SlVector4 direction;
	SlVector4 steering;
	bool searching = true;
	while (searching)
	{
		searching = false;
		SlVector4 target;
		steering = m_navCluster.m_route.GetSteeringTargetUsingMeters(target, position, m_lookAhead, &direction, 0);
		if (onWater == 0)
		{
			const SlBody* const moving = m_pRacer->m_models[eVehicleType_Boat].m_pBody;
			const SlVec velocity(moving->m_velocity.m_linear);
			const float forward = Dot3(Normalise3(velocity), SlVec(steering) - SlVec(position)).X();
			if (!(forward > 50.0))
			{
				const float further = static_cast<float>(m_lookAhead + 25.0);
				m_lookAhead = further;
				if (!(further > 100.0))
				{
					const float trackDist = m_pTracker->GetTrackDist();
					navigation->AddTrackDist(trackDist, further);
					SlVector4 next;
					steering = m_navCluster.m_route.GetSteeringTargetUsingMeters(next, position, m_lookAhead, &direction, 0);
					searching = true;
				}
			}
		}
	}
	if (m_armed != 0)
	{
		m_lineLocation.m_pLine = m_pRacer->m_lineTracker.m_location.m_pLine;
		m_lineLocation.m_position = steering;
		int range = 10;
		if (m_lineLocation.m_segment == 0)
		{
			range = 0x7FFFFFFF;
		}
		m_lineLocation.UpdatePositionInternal(10.0f, range, 5, 1);
		float across = 0.0f;
		if (m_armMessage.m_param2 != 0.0f)
		{
			const double offset = m_armMessage.m_param2;
			across = static_cast<float>(offset / m_lineLocation.GetTrackWidth());
		}
		across = m_armMessage.m_pFollowRacer->m_lineTracker.m_location.m_across + across;
		if (across < 0.1f)
		{
			across = 0.1f;
		}
		else if (across > 0.9f)
		{
			across = 0.9f;
		}
		m_lineLocation.m_across = across;
		m_lineLocation.LocalToWorld();
		steering = m_lineLocation.m_position;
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
		const float across = Dot3(SlVec(m_pTracker->m_location.m_position) - SlVec(nearest), SlVec(nearestDirection)).X();
		result = SlVec::Splat(across) * SlVec::Splat(1.0f) + SlVec(direction) + SlVec(steering);
	}
	m_targetPoint = result;
}

void BehaviourAIBoatTrack::UpdateSteering()
{
	m_navCluster.m_searchMask |= NavObjectCluster::kSearch_SkipCarPods | NavObjectCluster::kSearch_SkipPlanePods | NavObjectCluster::kSearch_SkipCarOnly | NavObjectCluster::kSearch_SkipPlaneOnly;
	if (m_driftState != AIDriftState_Start && m_driftState != AIDriftState_TurnIn)
	{
		if (m_pRacer->IsHoldingDrift() == 0)
		{
			m_navCluster.m_searchMask &= ~NavObjectCluster::kSearch_SkipLevel1;
			BehaviourAIBoatBase::UpdateSteering();
		}
		else
		{
			m_navCluster.m_searchMask |= NavObjectCluster::kSearch_SkipLevel1;
			UpdateSteeringDrift();
		}
	}

	// never quite full lock
	if (m_steer < -0.99f)
	{
		m_steer = -0.99f;
	}
	else if (m_steer > 0.99f)
	{
		m_steer = 0.99f;
	}
}

void BehaviourAIBoatTrack::OnMsg(Message* message)
{
	BehaviourAIBase::OnMsg(message);
	const int id = static_cast<int>(message->m_id);
	switch (id)
	{
	case MSG_SET_AI_CATCHUP:
	{
		// a speed zone: its limit and flags
		m_speedLimit = message->m_payloadFloat;
		const unsigned int zoneFlags = message->m_payload[1];
		m_fullThrottle = zoneFlags & AIZoneFlag_Boost;
		const unsigned int noOvertake = (message->m_payload[1] & AIZoneFlag_NoOvertake) != 0;
		m_noOvertake = noOvertake;
		m_noOvertakeLatched = noOvertake;
		m_canDrift = (message->m_payload[1] & AIZoneFlag_CanDrift) != 0;
		if (m_noOvertake != 0)
		{
			m_navCluster.m_searchMask |= NavObjectCluster::kSearch_SkipBoatOnly;
		}
		else
		{
			m_navCluster.m_searchMask &= ~NavObjectCluster::kSearch_SkipBoatOnly;
		}
		break;
	}
	case MSG_EXIT_GRID_BEHAVIOUR:
	{
		// change the racing line offset in four to six seconds
		const float random = RandGame.genrand_f32();
		m_lineChangeTimer = random + random + 4.0f;
		m_lineOffset = m_pTracker->GetRacingLineOffset();
		break;
	}
	}
}

void BehaviourAIBoatTrack::UpdateControls()
{
	m_offTrack = 0;
	if (m_pTracker->IsOnTrack(0.0f, FLT_MAX, FLT_MAX) == 0)
	{
		m_offTrack = 1;
	}

	BehaviourAIBase::UpdateControls();
	UpdateSteeringTarget();
	if (m_pRacer->m_replay == 0)
	{
		UpdateDrift();
	}
	UpdateSteering();
	UpdateSpeed();
	UpdateFlippyEffect();

	m_pRacer->HandleInputAccel(m_throttle);
	m_pRacer->HandleInputBrake(m_brake);
	if (m_pRacer->m_replay == 0)
	{
		m_pRacer->HandleInputSteer(m_steer, 0);
		m_pRacer->HandleInputSteer(m_steer, 1);
	}
	UpdateStunts();
}

void BehaviourAIBoatTrack::OnUpdate()
{
	BehaviourAIBoatBase::OnUpdate();
}
