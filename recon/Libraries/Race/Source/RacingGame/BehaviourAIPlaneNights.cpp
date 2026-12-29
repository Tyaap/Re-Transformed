// The AI plane behaviour of the NiGHTS stage. Members: the racer, its racing line tracker, the behaviour
// flags, throttle, the target speed, a new line was picked, the "hold" flag of message 0x2A, the wanted
// offsets from the racing line (chosen again every 10 to 20 s), a pending random reaction (its time), the
// free flight velocity and the "flying freely" flag.
// UpdateSteering is a gamepad driven free flight (it reads the first pad, not the AI): the left
// stick turns along the racing line of the first racer (40 m ahead, or behind with the stick
// left) and lifts across it, the trigger above 0.1 asks for a boost; the plane body is
// turned to face its flight direction (side, up and forward, w cleared) and its velocity is the
// damped free flight velocity (0.95 per step above 0.001, the tunables)
// times 50 plus ten times the pull back to the line's centre. The two outputs are not written.
#include "SeCore/Common/SeTickRate.h"
#include "Libraries/Race/Source/BehaviourAIBase.h"
#include "Libraries/Race/Source/BehaviourAITrackZone.h"
#include "CollisionTypes.h"
#include "Libraries/Race/Source/BehaviourAIPlaneBase.h"
#include "BehaviourAIPlaneNights.h"
#include "BehaviourAIPlanePanza.h"
#include "Libraries/Race/Source/ControlScheme.h"
#include "Message.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeCore/Common/SeClockManager.h"
#include "SlInput/Common/SlInputDevice.h"
#include "Track.h"
#include "Libraries/Race/Source/TrackManager.h"
#include "WeaponLauncherManager.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "Libraries/Race/Source/World.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "Libraries/Race/Source/GenHashTable_GameHashes.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "SlInput/Common/SlGamepad.h"
#include "SlPhysics/Common/SlCollShapeClasses.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "RaceHandler.h"
#include "Libraries/Navigation/Game/Source/NavObjectCluster.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <math.h>

namespace
{
	// Guessed: the names.
	enum
	{
		kChannel_StickX = 0,     // the analog channels
		kChannel_StickY = 1,
		kChannel_Trigger = 16
	};
}

BehaviourAIPlaneNights::BehaviourAIPlaneNights()
{
	BehaviourBase::Reset();
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 0.0f, 0.0f)).Store(m_unknown1D0);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 0.0f, 0.0f)).Store(m_flightVelocity);
	m_flying = 0;
}

void BehaviourAIPlaneNights::UpdateControls()
{
	float steerX;
	float steerY;
	UpdateSteering(steerX, steerY);
	// not in the original: the weapon's fire at each of the behaviour's ticks (SeTickRate::kPart_RacerBehaviour), as
	// the player's (BehaviourHuman::UpdateControls)
	SeTickRate::TickPart weaponPart(SeTickRate::kPart_RacerBehaviour, SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime);
	if (weaponPart.m_runs == 0)
	{
		return;
	}
	SlInputDevice* const pad = m_pRacer->GetGamepad();
	const ControlScheme* const scheme = &ControlSchemeList::GetPadSchemeList(static_cast<SlGamepad*>(pad), m_pRacer->m_pUser)->m_schemes[2];
	const bool first = scheme->GetInputAmount(eControlFunction_UseWeapon, pad, eControlButtonType_Pressed, 0) > 0.5f;
	const bool second = scheme->GetInputAmount(eControlFunction_UseWeapon, pad, eControlButtonType_Down, 0) > 0.5f;
	const bool third = scheme->GetInputAmount(eControlFunction_UseWeapon, pad, eControlButtonType_Released, 0) > 0.5f;
	if (g_GameConfig.m_pEvent == 0 || g_GameConfig.m_pEvent->m_nameHash != HASH_ApprovalsViewer)
	{
		RaceHandler::m_pWorld->m_pWeaponManager->m_launchers.UpdateLauncher(m_pRacer, first, second, third, 0, 0);
	}
}

BehaviourAIPlaneNights::~BehaviourAIPlaneNights()
{
	Reset();
}

void BehaviourAIPlaneNights::UpdateSpeed()
{
	const SlSimdMath::SlVector4& velocity = m_pRacer->m_models[eVehicleType_Plane].m_pBody->m_velocity.m_linear;
	float throttle = 1.0f;
	if (SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(velocity))).X() > m_targetSpeed)
	{
		m_pRacer->HandleInputBrake(1.0f);
		throttle = 0.0f;
	}
	m_throttle = throttle;
}

void BehaviourAIPlaneNights::UpdateSteering(float&, float&)
{
	static float inertia = 0.95f;  // 0x00B9F0D0
	static float velScale = 50.0f;  // 0x00B9F0CC
	using namespace SlSimdMath;
	SlInputDevice* const pad = m_pRacer->GetGamepad();
	if (pad == 0)
	{
		return;
	}
	const float steerX = -pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(0)].m_analogs[kChannel_StickX];
	const float steerY = pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(0)].m_analogs[kChannel_StickY];
	float ahead = 40.0f;
	if (steerX < 0.0f)
	{
		ahead = -40.0f;
	}
	Racer* const racer = RaceHandler::GetCar(0);
	NavRacingLineTracker* const tracker = &racer->m_lineTracker;
	if (tracker == 0)
	{
		return;
	}
	NavRacingLineLocation here;
	NavRacingLineLocation there;
	float hereAlong;
	float thereAlong;
	const SlVector4 centre = tracker->GetPointDownRacingLine(0.0f, &here, &hereAlong, 0, 0);
	const SlVector4 target = tracker->GetPointDownRacingLine(ahead, &there, &thereAlong, 0, 0);
	here.m_across = 0.5f;
	here.LocalToWorldSurface();
	SlVector4 up;
	SlVector4 direction;
	SlVector4 across;
	here.GetTrackSide(&up);
	here.GetTrackDir(&direction);
	here.GetTrackUp(&across);
	SlVector4 position = SlVec(racer->GetPhysPosition());
	const float trigger = pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(0)].m_analogs[kChannel_Trigger];
	const float boost = trigger * 0.025f + 0.05f;
	if (trigger > 0.1f)
	{
		racer->RequestBoost(BoostType_PickUp, 0xFFFFFFFF, -1.0f, 1, 1.0f);
	}

	// towards the point ahead, and the pull back to the line (flat, a tenth of it beyond 1 m)
	SlVector4 toward = Normalise3(SlVec(target) - SlVec(position));
	SlVector4 pull = SlVec(centre) - SlVec(position);
	pull.Y() = 0.0f;
	if (Sqrt(Dot3(SlVec(pull), SlVec(pull))).X() > 1.0f)
	{
		pull = SlVec::Splat(0.1f) * SlVec(pull);
	}

	// the frame: forward along the flight velocity (or towards the point ahead while slow)
	SlVec heading = SlVec(toward);
	if (Sqrt(Dot3(SlVec(m_flightVelocity), SlVec(m_flightVelocity))).X() > 0.0001f)
	{
		heading = SlVec(m_flightVelocity);
	}
	const SlVec forward = Normalise3(heading);
	const SlVec side = Normalise3(Cross3(SlVec(across), forward));
	const SlVec upAxis = Normalise3(Cross3(forward, side));
	const SlVector4 sideRow = ClearW(side);
	const SlVector4 forwardRow = ClearW(forward);
	const SlVector4 upRow = ClearW(upAxis);

	const float turn = fabsf(boost * steerX);
	const float lift = boost * steerY;
	const SlVector4 push = SlVec::Splat(turn) * SlVec(toward) + SlVec::Splat(lift) * SlVec(across);

	SlBody* const body = racer->m_models[eVehicleType_Plane].m_pBody;
	SlMatrix4R frame;
	SlVec(body->m_worldTransform.row[0]).Store(frame.row[0]);
	SlVec(body->m_worldTransform.row[1]).Store(frame.row[1]);
	SlVec(body->m_worldTransform.row[2]).Store(frame.row[2]);
	SlVec(body->m_worldTransform.row[3]).Store(frame.row[3]);
	body->m_stateFlags |= SlBody::kState_Static;
	static_cast<SlAeroplane*>(racer->m_models[eVehicleType_Plane].m_pBody)->m_setup.m_general.m_collisionFilter94 = -1;
	racer->m_models[eVehicleType_Plane].m_pBody->m_pShape->m_collisionFlags = CollisionTypes_Trigger;
	toward = SlVec::Splat(0.0f);
	racer->SetLinVelocity(toward);
	m_flying = 1;
	// (a 60 Hz tick's inertia and push: a tick's share, SeTickRate, the push summed as the 60 Hz ticks' would
	// have decayed over it)
	const float n = SeTickRate::NForDt(SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime);
	const float decay = SeTickRate::Factor(inertia, n);
	const float pushScale = (1.0f - decay) / (1.0f - inertia);
	if (Sqrt(Dot3(SlVec(m_flightVelocity), SlVec(m_flightVelocity))).X() > 0.001f)
	{
		(SlVec::Splat(decay) * m_flightVelocity).Store(m_flightVelocity);
	}
	(SlVec(m_flightVelocity) + SlVec::Splat(pushScale) * SlVec(push)).Store(m_flightVelocity);
	SlVec(sideRow).Store(frame.row[0]);
	SlVec(upRow).Store(frame.row[1]);
	SlVec(forwardRow).Store(frame.row[2]);
	SlVector4 move = SlVec(m_flightVelocity);
	move = SlVec::Splat(velScale) * SlVec(move) + SlVec::Splat(10.0f) * SlVec(pull);
	racer->SetLinVelocity(move);
	racer->m_models[eVehicleType_Plane].m_pBody->SetWorldTransform(frame.AsMatrix4());
	racer->GetPhysPosition();
}

void BehaviourAIPlaneNights::OnMsg(Message* message)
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
		m_newLine = 1;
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

// the track's root node
SePtr<SeNodeBase> Track::GetRoot() const
{
	return m_pRoot;
}

void BehaviourAIPlaneNights::OnEnter()
{
	BehaviourAIPlaneBase::OnEnter();
	SlStringT<char> name;
	{
		SePtr<SeNodeBase> node = RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->GetRoot();
		const char* text = node->GetName();
		name = text;
	}
	if (name.FindFirst("carnival") == -1)
	{
		m_pRacer->PickRandomSafeRacingLineForDriveMode(0, 1, 0, 0);
	}
	m_newLine = 0;
	m_hold = 0;
	m_reactionPending = 0;
	m_sideOffset = RandGame.genrand_f32() * 10.0f - 5.0f;
	const float random = RandGame.genrand_f32();
	m_heightOffset = random * 11.0f + 1.0f;
	m_reactionTime = 0.0f;
	m_pTracker->m_heightLimit = 100.0f;
	m_navCluster.m_searchMask |= NavObjectCluster::kSearch_SkipLevel1;
	ChangeRacingLineOffsets();
	m_targetSpeed = 0.0f;
}

void BehaviourAIPlaneNights::ChangeRacingLineOffsets()
{
	// again in 10 to 20 seconds; up to 5 m either side, 1 to 12 m above the line
	m_offsetChangeTimer = RandGame.genrand_f32() * 10.0f + 10.0f;
	m_sideOffset = RandGame.genrand_f32() * 10.0f - 5.0f;
	m_heightOffset = RandGame.genrand_f32() * 11.0f + 1.0f;
}

void BehaviourAIPlaneNights::OnUpdate()
{
	BehaviourAIPlaneBase::OnUpdate();
	const float remaining = m_offsetChangeTimer - SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	m_offsetChangeTimer = remaining;
	if (remaining < 0.0f)
	{
		ChangeRacingLineOffsets();
	}
}

void BehaviourAIPlaneNights::UpdateSteeringTarget()
{
	using namespace SlSimdMath;
	float sideOffset = m_sideOffset;
	const SlBody* const body = m_pRacer->m_models[eVehicleType_Plane].m_pBody;
	const float speed = Sqrt(LengthSq3(SlVec(body->m_velocity.m_linear))).X();
	m_navCluster.OnUpdate(m_pTracker, speed, &sideOffset);
	const float lookAhead = speed + speed;
	m_lookAhead = static_cast<float>(lookAhead < 60.0 ? 60.0 : (lookAhead > 100.0 ? 100.0 : lookAhead));
	m_pTracker->m_location.GetSmoothPointOnRacingLine(m_pTracker->m_location.m_segment, m_pTracker->m_location.m_along);
	if (m_newLine != 0)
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
	m_pTracker->GetPointDownRacingLine(ahead, &location, &adjust, 0, m_newLine == 1);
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
	if (m_newLine != 0)
	{
		m_steeringTarget.Y() = static_cast<float>(m_steeringTarget.Y() + 10.0);
	}
}
