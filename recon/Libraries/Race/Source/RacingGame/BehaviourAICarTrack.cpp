#include "SeCore/Common/SeTickRate.h"
#include "BehaviourAICarBase.h"
#include "Libraries/Race/Source/BehaviourAITrackZone.h"
#include "BehaviourAICarTrack.h"
#include "Libraries/Race/Source/BehaviourBase.h"
#include "SlPhysics/Common/Shared/CarArcadeDrift.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "Message.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "NavTrackMarker.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "AIArmMessage.h"
#include "Libraries/Navigation/Game/Source/NavObjectCluster.h"
#include "Libraries/Navigation/Game/Source/NavObjectInfo.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "RaceHandler.h"
#include "SlPhysics/Common/Shared/SlStuntDirection.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <math.h>
#include <float.h>

namespace
{
	const float kDriftSteer = 0.4f;
}

void BehaviourAICarTrack::SetDriftAllowed(int allowed)
{
	m_driftAllowed = allowed;
}

BehaviourAICarTrack::BehaviourAICarTrack()
{
	BehaviourBase::Reset();
}

BehaviourAICarTrack::~BehaviourAICarTrack()
{
	BehaviourBase::Reset();
}

// The track AI's update: the behaviour's own (non-virtual), then its stuck check (virtual).
void BehaviourAICarTrack::OnUpdate()
{
	BehaviourBase::OnUpdate();
	UpdateStuck();
}

void BehaviourAICarTrack::UpdateSpeed()
{
	const float scaledTopSpeed = static_cast<float>((m_pRacer)->m_topSpeedMph * kMphToMetresPerSecond);
	float throttle = 0.0f;
	m_brake = 0.0f;
	if (scaledTopSpeed != 0.0f)
	{
		const float speed = static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_speed;
		if (speed > m_speedLimit || m_offTrack != 0)
		{
			// over the zone's limit (or off the track): lift, and brake when really fast
			m_throttle = 0.0f;
			if (speed > 40.0f)
			{
				m_brake = 1.0f;
			}
			return;
		}
		throttle = 1.0f;
	}
	m_throttle = throttle;
}

void BehaviourAICarTrack::UpdateDrift()
{
	Racer* const racer = m_pRacer;
	const CarArcadeDrift* const drift = static_cast<CarPhysics*>(racer->m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift;
	const int carDriftState = drift->m_state;
	const bool carDrifting = carDriftState >= CarDriftState_Entering && carDriftState <= CarDriftState_Ending;
	const float lean = drift->m_driftDirection;
	const bool mustEnd = m_airTime > 3.0f || racer->GetVehicleSpeedMps() < 15.0f || m_forceDriftEnd != 0;
	m_forceDriftEnd = 0;
	if (m_driftSide != Siff::NavData::kTurn_Straight)
	{
		if (CheckForTrackMarker(Siff::NavData::NavTrackMarker::eType_DriftEnd, 1) != 0)
		{
			m_driftSide = Siff::NavData::kTurn_Straight;
		}
		else if (!mustEnd && m_driftState == AIDriftState_None
			&& m_pTracker->IsOnTrack(0.3f, FLT_MAX, FLT_MAX) != 0)
		{
			m_driftState = AIDriftState_TurnIn;
		}
	}
	if (AIDriftState_Start < m_driftState && m_driftState != AIDriftState_Release && !carDrifting)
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
		const float carLean = m_pCarControls->m_steer;
		const Siff::NavData::TurnType side = m_driftSide;
		m_steering = side == Siff::NavData::kTurn_Left ? kDriftSteer : -kDriftSteer;
		if ((carLean > 0.3f && side == Siff::NavData::kTurn_Left) || (carLean < -0.3f && side == Siff::NavData::kTurn_Right))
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
		m_steering = side == Siff::NavData::kTurn_Left ? kDriftSteer : -kDriftSteer;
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
		if (!carDrifting)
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

void BehaviourAICarTrack::UpdateStuck()
{
	Racer* const racer = m_pRacer;
	if (racer == 0)
	{
		return;
	}
	if (racer->GetVehicleSpeedMps() < 15.0f)
	{
		if (m_pRacer->m_lineTracker.IsOnTrack(0.0f, FLT_MAX, FLT_MAX) == 0)
		{
			m_stuckTimer += SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		}
		if (!(m_stuckTimer > 2.0f))
		{
			return;
		}
		// slow and off the track for two seconds: take another racing line
		const Siff::NavData::NavRacingLine* const line = m_pRacer->m_lineTracker.m_location.m_pLine;
		const unsigned int keepType = (line != 0 && (line->m_flags & Siff::NavData::NavRacingLine::eLineFlag_Disabled) != 0);
		m_pRacer->PickRandomSafeRacingLineForDriveMode(1, 1, 0, keepType);
	}
	m_stuckTimer = 0.0f;
}

// steering while drifting: the angle between the car's velocity and the way to the target point
// (both flattened to the car's up axis) against the setup's lock angles; off the track for too
// long at a big angle forces the drift to end, a big angle while over-steering asks for a boost
void BehaviourAICarTrack::UpdateSteeringDrift()
{
	using namespace SlSimdMath;
	const CarPhysics* const body = static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody);
	const SlVector4 position = SlVec(body->m_worldTransform.row[3]);
	const SlVec velocity = SlVec(m_pRacer->GetLinVelocity());
	float steering = 0.0f;
	const SlVec n = Normalise3(velocity);
	const SlVec d = SlVec(m_targetPoint) - SlVec(position);
	const SlVec up = SlVec(body->m_trackUp);
	// the way to the target in the car's plane: (up x d) x up
	const SlVec c = Cross3(up, d);
	const SlVec e = SlVec::Zero() - Cross3(up, c);
	const AIVehicleHandlingSetup* const setup = &m_pProfile->m_car;
	const float angle = -Dot3(Cross3(n, up), Normalise3(e)).X();
	bool inside = false;
	bool overSteer = false;
	const float lean = static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift->m_driftDirection;
	float lockAngle;
	if ((angle < -setup->m_driftSteerAngleCounterEngage && lean < 0.0f) || (setup->m_driftSteerAngleCounterEngage < angle && lean > 0.0f))
	{
		overSteer = true;
		lockAngle = setup->m_driftSteerMaxAngle * kDegreesToRadians;
		m_nextB = -lean;
		m_nextA = -lean;
	}
	else
	{
		if ((angle < 0.0f && lean < 0.0f) || (angle > 0.0f && lean > 0.0f))
		{
			lockAngle = setup->m_driftSteerMaxAngleCounter * kDegreesToRadians;
		}
		else
		{
			lockAngle = kDegreesToRadians;
		}
		m_nextB = lean + lean;
		m_nextA = lean + lean;
		inside = true;
	}
	const float side = m_pTracker->m_location.m_across;
	bool nearEdge;
	if (lean < 0.0f)
	{
		nearEdge = side < 1.0f - setup->m_driftOverSteerBailTrackTolerance;
	}
	else
	{
		nearEdge = lean > 0.0f && side > 0.0 + setup->m_driftOverSteerBailTrackTolerance;
	}
	if (!nearEdge && inside
		&& m_pTracker->m_location.IsOnTrack(setup->m_driftOverSteerBailTrackTolerance, FLT_MAX, FLT_MAX) == 0)
	{
		if (m_pProfile->m_car.m_driftOverSteerAngleEngage < fabsf(angle))
		{
			const float timer = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime + m_offTrackTimer;
			m_offTrackTimer = timer;
			if (m_pProfile->m_car.m_driftOverSteerBailTime < timer)
			{
				m_forceDriftEnd = 1;
				m_offTrackTimer = 0.0f;
			}
		}
		else
		{
			m_offTrackTimer = 0.0f;
		}
	}
	m_offTrack = 0;
	if (overSteer)
	{
		const float size = fabsf(angle);
		if (m_pProfile->m_car.m_driftUnderSteerAngleEngage < size
			&& (m_lastDriftAngle == 0.0f || m_lastDriftAngle < size))
		{
			m_offTrack = 1;
			// (the angle may fall this fast, in radians a second: the original's 0.05 an update)
			const float kFallRate = 3.0f;
			m_lastDriftAngle = size - kFallRate * SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		}
	}
	else
	{
		m_lastDriftAngle = 0.0f;
	}
	if (lockAngle != 0.0f)
	{
		const float ratio = angle / lockAngle;
		steering = ratio;
		if (ratio < -1.0f)
		{
			steering = -1.0f;
		}
		else if (ratio > 1.0f)
		{
			steering = 1.0f;
		}
	}
	m_steeringAngle = angle;
	m_steering = steering;
}

void BehaviourAICarTrack::OnEnter()
{
	BehaviourAICarBase::OnEnter();
	m_unknown18C = 1.0f;
	m_throttle = 1.0f;
	m_speedLimit = FLT_MAX;
	m_pCarControls = static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_pControls;
	m_driftState = AIDriftState_None;
	m_driftAllowed = 1;
	m_boost = 0;
	m_stuntsA = 1;
	m_stuntsB = 1;
	m_armed = 0;
	m_rollDelay = RandGame.genrand_f32(10.0f, 20.0f);
	const float random = RandGame.genrand_f32();
	m_forceDriftEnd = 0;
	m_driftSide = Siff::NavData::kTurn_Straight;
	const float offset = random * 6.0f - 3.0f;
	m_nextB = offset;
	m_nextA = offset;
	m_stuntCoolDown = 0.0f;
	m_offTrackTimer = 0.0f;
	m_drawn = 0.0f;
	m_wobbleTimer = -1.0f;
	m_pRacer->PickRandomSafeRacingLineForDriveMode(0, 0, 0, 1);
	m_rejoinAcross = m_pTracker->m_location.m_across;
	m_lineChangeTimer = -1.0f;
	m_pTracker->m_heightLimit = 100.0f;
	m_offTrack = 0;
	m_airTime = 0.0f;
	m_lastDriftAngle = 0.0f;
	const int holdingDrift = m_pRacer->IsHoldingDrift();
	m_stuckTimer = 0.0f;
	if (holdingDrift != 0)
	{
		m_driftState = AIDriftState_Drifting;
	}
}

void BehaviourAICarTrack::UpdateFlippyEffect()
{
	if (m_pRacer->m_controlFlip <= -1)
	{
		m_drawn = 0.0f;
		m_wobbleTimer = -1.0f;
		return;
	}
	const AIProfile_Abilities* const params = m_pAbilities;
	float wobble = 0.0f;
	float throttle = 1.0f;
	if (params != 0)
	{
		if (!(m_wobbleTimer > 0.0f))
		{
			m_wobbleTimer = RandGame.genrand_f32(params->m_flippyErrorChangeTimeMin, params->m_flippyErrorChangeTimeMax);
			const float drawn = RandGame.genrand_f32(m_pAbilities->m_flippyMinSteeringError, m_pAbilities->m_flippyMaxSteeringError);
			m_drawn = drawn;
			const float side = m_pTracker->m_location.m_across;
			if (!(0.2f > side))
			{
				if (!(side > 0.8f))
				{
					unsigned int value = RandGame.genrand_u32();
					m_drawn = m_drawn * ((value & 1) == 0 ? -1.0f : 1.0f);
				}
				else
				{
					m_drawn = -drawn;
				}
			}
		}
		else
		{
			m_wobbleTimer -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		}
		wobble = m_drawn;
		throttle = m_pAbilities->m_flippySpeedMul;
	}
	const float steering = m_steering;
	m_steering = -steering;
	wobble = -steering + wobble;
	float clamped = -1.0f;
	if (!(-1.0f > wobble))
	{
		clamped = 1.0f;
		if (!(wobble > 1.0f))
		{
			clamped = wobble;
		}
	}
	m_steering = clamped;
	m_throttle = m_throttle * throttle;
}

// decides whether to do a stunt off a jump, and which way to roll
void BehaviourAICarTrack::UpdateStunts()
{
	const float lineOffset = m_pTracker->GetRacingLineOffset();
	if (!(static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_airTime > 1.0f))
	{
		m_airTime = 0.0f;
	}
	else
	{
		m_airTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime + m_airTime;
	}
	m_pRacer->HandleInputStunt(eStuntDirection_None);

	if (m_stuntCoolDown > 0.0f)
	{
		m_stuntCoolDown -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		return;
	}
	if (m_stuntsB == 0 || m_pRacer->GetVehicleSpeedMps() < 25.0f ||
		m_pRacer->GetIsPerformingStunt() != 0 || static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_airTime < 3.0f ||
		m_pTracker->m_location.GetDistanceFromSurface() < 3.0f)
	{
		return;
	}

	const float trackSide = m_pTracker->m_location.m_across;
	const int onTrack = m_pTracker->IsOnTrack(0.2f, FLT_MAX, FLT_MAX);
	const float rollDistance = m_pRacer->GetStuntDistanceRoll();
	const float stuntTime = (m_pRacer)->m_stuntTime;
	const float timeLeft = stuntTime - m_pRacer->GetStuntTimeRemaining();

	int stunt;
	if ((!(fabsf(lineOffset) > rollDistance - 1.0f) && onTrack != 0) || (!(timeLeft > 1.0f) && (onTrack != 0 || !(timeLeft > 0.5f))) ||
		!(fabsf(m_steeringAngle) < 0.5f))
	{
		// no room (or no time) to roll sideways: flip forwards or backwards instead
		if (!(timeLeft > 1.2f))
		{
			return;
		}
		stunt = static_cast<int>((~RandGame.genrand_u32() & 1) | eStuntDirection_Forward);
	}
	else if (!(lineOffset > 0.0f) || !(trackSide > 0.3f))
	{
		if (!(trackSide < 0.7f))
		{
			return;
		}
		stunt = eStuntDirection_Right;
	}
	else
	{
		stunt = eStuntDirection_Left;
	}
	m_pRacer->HandleInputStunt(stunt);
	m_stuntCoolDown = 0.1f;
}

void BehaviourAICarTrack::UpdateSteeringTarget()
{
	using namespace SlSimdMath;
	if (m_pTracker->m_location.m_pLine == 0)
	{
		return;
	}
	const float speed = static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_speed;
	// (needs a slower tick, 60 Hz: the search is costly, so the racers take turns, one a 60 Hz tick as the original's, and
	// see the track afresh as often as then)
	if (m_lineOffsetDirty != 0
		|| (m_pRacer->m_index == SeClockManager::ms_pSE_RTTI_SINGLETON->m_updateTicks % RaceHandler::m_iNumActiveRacers &&
			SeTickRate::IsBaseTick() != 0))
	{
		m_navCluster.OnUpdate(m_pTracker, speed, &m_nextA);
		m_lineOffsetDirty = 0;
	}
	const double lookAhead = speed * 1.2f;
	m_lookAhead = static_cast<float>(10.0f > lookAhead ? 10.0f : (30.0f < lookAhead ? 30.0f : lookAhead));
	if (m_pRacer->IsBoosting() != 0)
	{
		m_lookAhead = 30.0f;
	}
	Racer* const racer = m_pRacer;
	const CarArcadeDrift* const drift = static_cast<CarPhysics*>(racer->m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift;
	if (drift->m_state >= CarDriftState_Entering && drift->m_state <= CarDriftState_Ending)
	{
		m_nextB = 0.0f;
	}
	const SlVector4& position = racer->m_models[eVehicleType_Car].m_pBody->m_shapeTransform.row[3];
	bool onGround = true;
	if (racer->GetTimeInAir() > 0.5f)
	{
		onGround = false;
	}
	Siff::NavData::Navigation* const navigation = Siff::NavData::Navigation::s_pNavigation;
	if (navigation == 0)
	{
		return;
	}
	if (0.0f < m_lineChangeTimer)
	{
		m_navCluster.m_searchMask |= NavObjectCluster::kSearch_SkipCarOnly;
		if (m_pRacer->IsDrifting() != 0)
		{
			m_lineChangeTimer = 0.0f;
		}
		NavRacingLineLocation location;
		float distance = 0.0f;
		m_pTracker->GetPointDownRacingLine(10.0f, &location, &distance, 0, 0);
		location.m_across = m_rejoinAcross;
		location.LocalToWorldSurface();
		m_rejoinTracker.m_location = location;
		m_rejoinTracker.m_navObjectInfo.Setup(eNavObjectType_Rejoin, 2.0f, 0.0f, 200.0f, NavObjectInfo::kFlag_InstancePlain | NavObjectInfo::kKind_Static | NavObjectInfo::kClass_High | NavObjectInfo::kFlag_Level4, -200.0f);
		m_rejoinTracker.UpdatePosition(m_rejoinTracker.GetWorldPos(), 1);
		const Racer* const owner = m_pRacer;
		m_rejoinTracker.m_navObjectInfo.m_objectMask = 1 << owner->m_index;
		m_navCluster.m_typeMasks[eNavObjectType_Rejoin] = 1 << owner->m_index;
		const float left = m_lineChangeTimer - SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		m_lineChangeTimer = left;
		if (left < 0.0f)
		{
			m_nextB = m_nextA;
		}
	}
	else
	{
		m_navCluster.m_searchMask &= ~NavObjectCluster::kSearch_SkipCarOnly;
		m_rejoinTracker.m_navObjectInfo.Setup(eNavObjectType_None, 2.0f, 10.0f, 200.0f, NavObjectInfo::kKind_Static | NavObjectInfo::kFlag_Inactive, 0.0f);
		m_navCluster.m_typeMasks[eNavObjectType_Rejoin] = 0xFFFFFFFF;
		const float gap = m_nextB - m_nextA;
		if (gap < 0.0f)
		{
			m_nextA = static_cast<float>(m_nextA - SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime * 0.4f);
		}
		else
		{
			m_nextA = static_cast<float>(SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime * 0.4f + m_nextA);
		}
		const float delay = m_rollDelay - SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		m_rollDelay = delay;
		if (delay < 0.0f && m_driftState == AIDriftState_None)
		{
			m_rollDelay = RandGame.genrand_f32(10.0f, 20.0f);
			m_nextB = RandGame.genrand_f32(-3.0f, 3.0f);
			if (RandGame.genrand_f32(0.0f, 1.0f) < 0.5f && m_pTracker->GetTrackDistToRouteMerge() > 100.0)
			{
				m_pTracker->PickRandomRacingLineFromCurrentWaypoint(0xFFFFFFFF, 0x280);
			}
		}
	}
	if (m_pRacer->IsDrifting() == 0)
	{
		float offset = fabsf(m_pTracker->GetRacingLineOffset());
		if (offset > 15.0)
		{
			offset = 15.0f;
		}
		else
		{
			offset = fabsf(m_pTracker->GetRacingLineOffset());
		}
		m_lookAhead = offset + m_lookAhead;
	}
	SlVector4 direction;
	SlVector4 steering;
	// in the air, a target too close ahead is looked for further on
	float ahead;
	bool searching = true;
	while (searching)
	{
		searching = false;
		ahead = m_lookAhead;
		SlVector4 target;
		steering = m_navCluster.m_route.GetSteeringTargetUsingMeters(target, position, ahead, &direction, 0);
		if (!onGround)
		{
			const SlVec velocity(m_pRacer->m_models[eVehicleType_Car].m_pBody->m_velocity.m_linear);
			const float forward = Dot3(Normalise3(velocity), SlVec(steering) - SlVec(position)).X();
			if (!(forward > 50.0))
			{
				const float further = m_lookAhead + 20.0f;
				m_lookAhead = further;
				if (!(further > 250.0))
				{
					ahead = m_pTracker->m_location.GetDistanceFromSurface() + m_lookAhead;
					const float trackDist = m_pTracker->GetTrackDist();
					navigation->AddTrackDist(trackDist, ahead);
					SlVector4 next;
					steering = m_navCluster.m_route.GetSteeringTargetUsingMeters(next, position, ahead, &direction, 0);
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
		const SlVec across = SplatX(Dot3(SlVec(m_pTracker->m_location.m_position) - SlVec(nearest), SlVec(nearestDirection)));
		result = across * SlVec(direction) * SlVec::Splat(0.0f) + SlVec(steering);
	}
	m_targetPoint = result;
}

void BehaviourAICarTrack::UpdateSteering()
{
	m_navCluster.m_searchMask |= NavObjectCluster::kSearch_SkipBoatPods | NavObjectCluster::kSearch_SkipPlanePods | NavObjectCluster::kSearch_SkipBoatOnly | NavObjectCluster::kSearch_SkipPlaneOnly;
	if (m_driftState != AIDriftState_Start && m_driftState != AIDriftState_TurnIn)
	{
		const CarArcadeDrift* const drift = static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift;
		const int driftPhase = drift->m_state;
		if (driftPhase <CarDriftState_Entering || driftPhase > CarDriftState_Ending || drift->m_driftPhase != 0)
		{
			m_navCluster.m_searchMask &= ~NavObjectCluster::kSearch_SkipCarPods;
			BehaviourAICarBase::UpdateSteering();
		}
		else
		{
			m_navCluster.m_searchMask |= NavObjectCluster::kSearch_SkipCarPods;
			UpdateSteeringDrift();
		}
	}

	float steering = -1.0f;
	if (!(m_steering < -1.0f))
	{
		steering = 1.0f;
		if (!(m_steering > 1.0f))
		{
			steering = m_steering;
		}
	}
	m_steering = steering;
}

void BehaviourAICarTrack::OnMsg(Message* message)
{
	BehaviourAIBase::OnMsg(message);
	const int id = message->m_id;
	switch (id)
	{
	case MSG_SET_AI_CATCHUP:
	{
		// a speed zone: its limit and flags
		m_speedLimit = message->m_payloadFloat;
		m_boost = message->m_payload[1] & AIZoneFlag_Boost;
		const unsigned int stunts = (message->m_payload[1] & AIZoneFlag_NoOvertake) != 0;
		m_stuntsA = stunts;
		m_stuntsB = stunts;
		if (stunts != 0)
		{
			m_navCluster.m_searchMask &= ~NavObjectCluster::kSearch_SkipCarOnly;
		}
		else
		{
			m_navCluster.m_searchMask |= NavObjectCluster::kSearch_SkipCarOnly;
		}
		break;
	}
	case MSG_EXIT_GRID_BEHAVIOUR:
	{
		// change the racing line offset in 8 to 12 seconds
		m_lineChangeTimer = RandGame.genrand_f32(8.0f, 12.0f);
		const float offset = m_pTracker->GetRacingLineOffset();
		m_lineOffsetDirty = 1;
		m_nextA = offset;
		m_nextB = offset;
		break;
	}
	case MSG_WARPED:
		m_driftState = AIDriftState_None;
		break;
	}
}

void BehaviourAICarTrack::UpdateControls()
{
	const float boost = m_boost != 0 ? 1.0f : 0.0f;
	m_offTrack = 0;
	BehaviourAIBase::UpdateControls();
	UpdateSteeringTarget();
	if (m_pRacer->m_replay == 0)
	{
		UpdateDrift();
	}
	UpdateSteering();
	UpdateSpeed();
	UpdateFlippyEffect();
	if (m_pRacer->m_replay == 0)
	{
		m_pRacer->HandleInputBrake(m_brake);
	}

	// the brake also goes straight into the car's control block
	const float brake = m_brake;
	CarControls* controls = m_pCarControls;
	controls->m_brakeTarget = brake;
	controls->m_brakeTarget = brake < 0.0f ? 0.0f : (brake > 1.0f ? 1.0f : brake);

	m_pRacer->HandleInputReverse(0.0f);
	m_pRacer->HandleInputHandBrake(0.0f);
	m_pRacer->HandleInputClutch(0.0f);
	m_pRacer->HandleInputSteer(m_steering, 0);
	m_pRacer->HandleInputGear(0);
	m_pRacer->HandleInputAccel(m_throttle);

	if (m_boost != 0)
	{
		controls = m_pCarControls;
		controls->m_boost = boost < 0.0f ? 0.0f : (boost > 1.0f ? 1.0f : boost);
	}
	if (m_driftState != AIDriftState_None)
	{
		// while drifting the steering is written straight into the control block as well
		const float steering = m_steering;
		controls = m_pCarControls;
		controls->m_steerAxis = steering;
		controls->m_steerAxis = steering < -1.0f ? -1.0f : (steering > 1.0f ? 1.0f : steering);
	}
	UpdateStunts();
}
