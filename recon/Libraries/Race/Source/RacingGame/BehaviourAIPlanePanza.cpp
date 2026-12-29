#include "SeCore/Common/SeTickRate.h"
#include "Libraries/Race/Source/BehaviourAIPlaneBase.h"
#include "Libraries/Race/Source/BehaviourAITrackZone.h"
#include "BehaviourAIPlanePanza.h"
#include "Libraries/Race/Source/Racer.h"
#include "SlInput/Common/SlGamepad.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "Libraries/Race/Source/GenHashTable_GameHashes.h"
#include "Libraries/Race/Source/ControlScheme.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "WeaponLauncherManager.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "RaceHandler.h"
#include "SlMaths/Common/SlSimd.h"
#include "Libraries/Navigation/Game/Source/NavObjectCluster.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "SeCore/Common/SeClockManager.h"
#include "Message.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <math.h>

void BehaviourAIPlanePanza::ChangeRacingLineOffsets()
{
	// again in 10 to 20 seconds; up to 5 m either side, 1 to 12 m above the line
	m_offsetChangeTimer = RandGame.genrand_f32(10.0f, 20.0f);
	m_sideOffset = RandGame.genrand_f32(-5.0f, 5.0f);
	m_heightOffset = RandGame.genrand_f32(1.0f, 12.0f);
}

BehaviourAIPlanePanza::BehaviourAIPlanePanza()
{
	BehaviourBase::Reset();
}

void BehaviourAIPlanePanza::UpdateControls()
{
	BehaviourAIPlaneBase::UpdateControls();
	// not in the original: the weapon's fire at each of the behaviour's ticks (SeTickRate::kPart_RacerBehaviour), as
	// the player's (BehaviourHuman::UpdateControls)
	SeTickRate::TickPart weaponPart(SeTickRate::kPart_RacerBehaviour, SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime);
	if (weaponPart.m_runs == 0)
	{
		return;
	}
	SlInputDevice* const pad = m_pRacer->GetGamepad();
	const ControlScheme* const scheme = &ControlSchemeList::GetPadSchemeList(static_cast<SlGamepad*>(pad), m_pRacer->m_pUser)->m_schemes[2];
	const bool fire = scheme->GetInputAmount(eControlFunction_UseWeapon, pad, eControlButtonType_Pressed, 0) > 0.5f;
	const bool second = scheme->GetInputAmount(eControlFunction_UseWeapon, pad, eControlButtonType_Down, 0) > 0.5f;
	const bool third = scheme->GetInputAmount(eControlFunction_UseWeapon, pad, eControlButtonType_Released, 0) > 0.5f;
	const EventInfo* const event = g_GameConfig.m_pEvent;
	WeaponLauncherManager* const launchers = &RaceHandler::m_pWorld->m_pWeaponManager->m_launchers;
	if (event == 0 || event->m_nameHash != HASH_ApprovalsViewer)
	{
		launchers->UpdateLauncher(m_pRacer, fire, second, third, 0, 0);
	}
}

BehaviourAIPlanePanza::~BehaviourAIPlanePanza()
{
	BehaviourBase::Reset();
}

void BehaviourAIPlanePanza::UpdateSpeed()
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

void BehaviourAIPlanePanza::UpdateSteeringTarget()
{
	using namespace SlSimdMath;
	float sideOffset = m_sideOffset;
	const SlBody* const body = m_pRacer->m_models[eVehicleType_Plane].m_pBody;
	const float speed = Sqrt(LengthSq3(SlVec(body->m_velocity.m_linear))).X();
	m_navCluster.OnUpdate(m_pTracker, speed, &sideOffset);
	const float lookAhead = speed + speed;
	m_lookAhead = static_cast<float>(lookAhead < 60.0 ? 60.0 : (lookAhead > 100.0 ? 100.0 : lookAhead));
	m_pTracker->m_location.GetSmoothPointOnRacingLine(m_pTracker->m_location.m_segment, m_pTracker->m_location.m_along);
	if (m_flightMode != 0)
	{
		m_lookAhead = static_cast<float>(m_lookAhead + 0.0);
	}
	const SlVector4& position = m_pRacer->m_models[eVehicleType_Plane].m_pBody->m_shapeTransform.row[3];
	const float trackDist = m_pTracker->GetTrackDist();
	Siff::NavData::Navigation* const navigation = Siff::NavData::Navigation::s_pNavigation;
	if (navigation == 0)
	{
		return;
	}
	const float ahead = m_lookAhead;
	float adjust = 0.0f;
	NavRacingLineLocation location;
	const float targetDist = navigation->AddTrackDist(trackDist, ahead);
	SlVector4 target;
	SlVector4 direction;
	m_navCluster.m_route.GetSteeringTarget(target, position, targetDist, &direction);
	m_steeringTarget = target;
	m_pTracker->GetPointDownRacingLine(ahead, &location, &adjust, 0, m_flightMode == 1);
	const float height = m_heightOffset;
	SlVector4 up;
	location.GetTrackSide(&up);
	m_steeringTarget.Y() = m_steeringTarget.Y() + height;
	m_steeringTarget = SlVec::Splat(m_sideOffset) * SlVec(up) + SlVec(m_steeringTarget);
	const SlVec base(m_steeringTarget);
	SlVector4 routePoint;
	SlVector4 routeDirection;
	m_navCluster.m_route.GetSteeringTarget(routePoint, position, trackDist, &routeDirection);
	const SlVec offset = Dot3(SlVec(m_pTracker->m_location.m_position) - SlVec(routePoint), SlVec(routeDirection));
	m_steeringTarget = offset * SlVec(direction) * SlVec::Splat(0.0f) + base;
	if (m_flightMode != 0)
	{
		m_steeringTarget.Y() = static_cast<float>(m_steeringTarget.Y() + 10.0);
	}
}

void BehaviourAIPlanePanza::UpdateSteering(float&, float&)
{
}

void BehaviourAIPlanePanza::OnMsg(Message* message)
{
	BehaviourAIBase::OnMsg(message);
	float longest;
	switch (message->m_id)
	{
	case MSG_LANDPLANE:
	{
		FindRacingLineParams query;
		query.m_position = m_pRacer->m_models[eVehicleType_Plane].m_pBody->m_shapeTransform.row[3];
		query.m_lineMaskPicked = Siff::NavData::NavRacingLine::eLineFlag_Car;
		query.m_lineMask = Siff::NavData::NavRacingLine::eLineFlag_Car;
		m_pTracker->PickRandomSafeRacingLine(query);
		m_flightMode = 1;
		return;
	}
	case MSG_WEAPON_HIT:
		if (!(RandGame.genrand_f32(0.0f, 1.0f) < 0.8f))
		{
			return;
		}
		longest = 5.0f;
		break;
	case MSG_SET_AI_CATCHUP:
		m_hold = message->m_payload[1] & AIZoneFlag_Boost;
		return;
	case MSG_SET_AI_WEAPONFIRED:
		if (!(RandGame.genrand_f32(0.0f, 1.0f) < 0.8f))
		{
			return;
		}
		longest = 1.0f;
		break;
	default:
		return;
	}
	m_reactionPending = 1;
	m_reactionTime = RandGame.genrand_f32(0.75f, longest);
}

void BehaviourAIPlanePanza::OnUpdate()
{
	BehaviourAIPlaneBase::OnUpdate();
	const float remaining = m_offsetChangeTimer - SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	m_offsetChangeTimer = remaining;
	if (remaining < 0.0f)
	{
		ChangeRacingLineOffsets();
	}
}

void BehaviourAIPlanePanza::OnEnter()
{
	BehaviourAIPlaneBase::OnEnter();
	m_flightMode = 0;
	m_hold = 0;
	m_reactionPending = 0;
	m_sideOffset = RandGame.genrand_f32(-5.0f, 5.0f);
	m_heightOffset = RandGame.genrand_f32(1.0f, 12.0f);
	m_reactionTime = 0.0f;
	m_pTracker->m_heightLimit = 100.0f;
	m_navCluster.m_searchMask |= NavObjectCluster::kSearch_SkipLevel1;
	ChangeRacingLineOffsets();
	m_targetSpeed = 10.0f;
}
