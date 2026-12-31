#include "AIProfileTypes.h"
#include "AIProfile.h"
#include "BehaviourAIBase.h"
#include "BehaviourBase.h"
#include "Libraries/Race/Source/RacingGame/BehaviourHuman.h"
#include "ControlScheme.h"
#include "Libraries/Race/Source/RacingGame/GameCamera.h"
#include "GameManager.h"
#include "Inventory.h"
#include "Libraries/Race/Source/RacingGame/Message.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Racer.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "ServiceList.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"
#include "Libraries/Race/Source/RacingGame/CameraApprovalViewerSubject.h"
#include "SlInput/Common/SlGamepad.h"
#include "StateBase.h"
#include "StateMachine.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "Libraries/Race/Source/RacingGame/NavTrackMarker.h"
#include "SuMTRand.h"
#include "GenHashTable_GameHashes.h"
#include "MessageManager.h"
#include "Libraries/Water/Common/WaterManager.h"
#include "GameConfig.h"
#include "User.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "GameDatabase.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "Libraries/Navigation/Game/Source/NavObjectCluster.h"
#include "SeCore/Common/SeApp.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "GenHashTable_ServiceHashes.h"
#include "SlCore/Common/SlStringT.h"
#include "VehicleAudioTweaks.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include <math.h>
#include <new>
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeTickRate.h"

namespace
{
	const float kLookDeadZone = 0.3f;
}

void BehaviourBase::OnMsg(Message*)
{
}

void BehaviourBase::OnEnter()
{
	Racer* const racer = static_cast<Racer*>(GetOwnerObject());
	m_pTracker = &racer->m_lineTracker;
	m_pRacer = racer;

	const ServiceList* const services = &racer->m_services;
	m_pInventory = static_cast<Inventory*>(services->GetService(ServiceHash_INVENTORY));
}

void BehaviourBase::Reset()
{
	m_pRacer = 0;
}

// The behaviour's update: while it has a racer it updates its controls (virtual).
void BehaviourBase::OnUpdate()
{
	if (m_pRacer != 0)
	{
		UpdateControls();
	}
}

void BehaviourBase::UpdateCameras(const ControlScheme* scheme, SlGamepad* pad)
{
	float twist = 0.0f;
	float look = 0.0f;
	const float amount = scheme->GetInputAmount(eControlFunction_LookBack, pad,
		eControlButtonType_Down, 0);
	// (the cameras are left alone in the ApprovalsViewer event)
	if (amount != 0.0f && !(GameManager::m_GameConfig.m_pEvent != 0 && GameManager::m_GameConfig.m_pEvent->m_nameHash == HASH_ApprovalsViewer))
	{
		look = -1.0f;
	}
	if (fabsf(look) < kLookDeadZone && fabsf(twist) < kLookDeadZone)
	{
		look = 0.0f;
		twist = 0.0f;
	}
	m_pRacer->m_pGameCamera->m_pCameras[m_pRacer->m_pGameCamera->m_type]->m_pSubject->m_twist = twist;
	m_pRacer->m_pGameCamera->m_pCameras[m_pRacer->m_pGameCamera->m_type]->m_pSubject->m_twistTan = look;
}

void BehaviourBase::UpdateDebugControls(const ControlScheme* scheme, SlGamepad* pad)
{
	if (GameManager::ms_pSE_RTTI_SINGLETON->m_debug == 0)
	{
		return;
	}
	SlInputDevice* const device = pad;
	const bool plane = scheme->GetInputAmount(eControlFunction_DebugPlane, device, eControlButtonType_Pressed, 0) > 0.5f;
	const bool boat = scheme->GetInputAmount(eControlFunction_DebugBoat, device, eControlButtonType_Pressed, 0) > 0.5f;
	if (GameManager::m_GameConfig.m_pEvent == 0 || GameManager::m_GameConfig.m_pEvent->m_nameHash != HASH_ApprovalsViewer)
	{
		if (plane)
		{
			::MessageManager::Send(m_pRacer->m_driveMode == eDriveMode_Plane ? MSG_TRANSFORM_CAR : MSG_TRANSFORM_PLANE, 0, m_pRacer, 0, 1);
		}
		else if (boat)
		{
			::MessageManager::Send(m_pRacer->m_driveMode == eDriveMode_Boat ? MSG_TRANSFORM_CAR : MSG_TRANSFORM_BOAT, 0, m_pRacer, 0, 1);
		}
	}
	if (scheme->GetInputAmount(eControlFunction_DebugWater, device, eControlButtonType_Pressed, 0) > 0.5f)
	{
		WaterManager::ms_pSE_RTTI_SINGLETON->ToggleAllWater();
	}
}

Siff::NavData::NavTrackMarker* BehaviourBase::CheckForTrackMarker(Siff::NavData::NavTrackMarker::eType type, unsigned int unused)
{
	const NavRacingLineTracker* const tracker = m_pTracker;
	if (tracker->m_location.m_pLine == 0)
	{
		return 0;
	}

	const Siff::NavData::NavWaypoint* const waypoint = tracker->m_location.m_pLink->m_pFrom;
	const unsigned int count = waypoint->m_trackMarkerCount;
	Siff::NavData::NavTrackMarker* const* marker = waypoint->m_pTrackMarkers;
	for (unsigned int i = 0; i < count; ++i, ++marker)
	{
		if (static_cast<unsigned int>((*marker)->m_type) == type)
		{
			return *marker;
		}
	}
	return 0;
}

void BehaviourAIBase::OnMsg(Message* message)
{
	const AIArmMessage* const arm = reinterpret_cast<const AIArmMessage*>(message);

	switch (message->m_id)
	{
	case MSG_SET_AI_CATCHUP:
		m_pAbilities = message->m_catchup.m_pAbilities;
		break;
	case MSG_SET_AI_WEAPONTRACKING:
		if (arm->m_pFollowRacer != 0)
		{
			if (m_armed == 0)
			{
				m_lineLocation.m_segment = 0;
			}
			m_armed = 1;
			m_armMessage = *arm;
			return;
		}
		m_armed = 0;
		break;
	}
}

void BehaviourAIBase::UpdateTakeOverCheck()
{
	Racer* const racer = m_pRacer;
	if ((racer->m_statusController.m_activeStatusMask & status_AutoPilot) != 0)
	{
		return;
	}

	SlGamepad* const pad = racer->GetGamepad();
	if (pad == 0)
	{
		return;
	}

	int index = 0;
	if (racer->m_driveMode == eDriveMode_Plane)
	{
		index = 2;
	}
	else if (racer->m_driveMode == eDriveMode_Boat)
	{
		index = 1;
	}
	ControlScheme* const scheme = &ControlSchemeList::GetPadSchemeList(pad, racer->m_pUser)->m_schemes[index];
	SlInputDevice* const device = pad;

	const float steerRight = scheme->GetInputAmount(eControlFunction_SteerRight, device, eControlButtonType_Down, 0);
	const float steerLeft = scheme->GetInputAmount(eControlFunction_SteerLeft, device, eControlButtonType_Down, 0);
	const float accelerate = scheme->GetInputAmount(eControlFunction_Accelerate, device, eControlButtonType_Down, 0);
	const float brake = scheme->GetInputAmount(eControlFunction_Brake, device, eControlButtonType_Down, 0);
	const float useWeapon = scheme->GetInputAmount(eControlFunction_UseWeapon, device, eControlButtonType_Down, 0);

	if ((steerRight + 0.0f) - steerLeft != 0.0f || accelerate != 0.0f || brake != 0.0f || useWeapon > 0.5f)
	{
		racer->SwitchToHumanControl();
	}
}

void BehaviourBase::ZeroControls()
{
	m_pRacer->HandleInputAccel(0.0f);
	m_pRacer->HandleInputBrake(0.0f);
	m_pRacer->HandleInputSteer(0.0f, 0);
	m_pRacer->HandleInputPitch(0.0f);
	m_pRacer->HandleInputDrift(0.0f);
	m_pRacer->HandleInputReverse(0.0f);
	m_pRacer->HandleInputHandBrake(0.0f);
	m_pRacer->HandleInputClutch(0.0f);
	m_pRacer->HandleInputGear(0);
	m_pRacer->HandleInputFlightStick(0.0f, 0.0f);
}

// The fruit machine at the start of a race: a debug award (1..44) is forced on the racer's user;
// else a user whose machine has a result applies its item and challenge once the front end is in
// the mode the user waits for.
void BehaviourBase::ProcessFruitMachine()
{
	if (GameManager::m_GameConfig.m_debugFruitMachineAward != 0 && GameManager::m_GameConfig.m_debugFruitMachineAward <= 44 && m_pRacer->m_pUser != 0)
	{
		m_pRacer->m_pUser->ForceFruitMachineGift(m_pRacer,
			static_cast<int>(GameDatabase::m_pFruitMachineAwardsInfo[GameManager::m_GameConfig.m_debugFruitMachineAward - 1].m_nameHash));
		return;
	}
	Racer* const racer = m_pRacer;
	if (racer != 0)
	{
		::User* const user = racer->m_pUser;
		if (user != 0 && user->m_fruitMachine != 0 && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == user->m_fruitMachineMode)
		{
			RaceHandler::ApplyFruitMachineEffect(racer, user->m_fruitMachineItem, user->GetFruitMachineChallenge());
		}
	}
}

// An offset from the racing line as a fraction of the distance to the edge on its side: negative
// towards the far end of the cross section, -1 to 1.
float GetFractionAcrossTrack(const NavRacingLineLocation& location, float offset)
{
	using namespace SlSimdMath;
	if (location.m_pLine != 0)
	{
		const int segment = location.m_segment;
		const int next = location.m_pLine->GetNext(segment);
		const Siff::NavData::NavWaypointLink* const to = location.m_pLine->m_pSegments[next].m_pLink;
		const Siff::NavData::NavWaypointLink* const from = location.m_pLine->m_pSegments[segment].m_pLink;
		const SlVec along = SlVec::Splat(location.m_along);
		const SlVec position(location.m_position);
		const SlVec start((SlVec(to->m_crossSectionStart) - SlVec(from->m_crossSectionStart)) * along + SlVec(from->m_crossSectionStart) - position);
		const SlVec end((SlVec(to->m_crossSectionEnd) - SlVec(from->m_crossSectionEnd)) * along + SlVec(from->m_crossSectionEnd) - position);
		const float endDistance = Sqrt(Dot3(end, end)).X();
		const float startDistance = Sqrt(Dot3(start, start)).X();
		float distance;
		if (offset < 0.0f && endDistance > 0.0f)
		{
			distance = endDistance;
		}
		else
		{
			distance = startDistance;
			if (!(startDistance > 0.0f))
			{
				return 0.0f;
			}
		}
		const float fraction = offset / distance;
		return fraction < -1.0f ? -1.0f : (fraction > 1.0f ? 1.0f : fraction);
	}
	return 0.0f;
}

// The point the fraction of the way from the racing line (at the position on the tracker's line)
// to the edge: the start of the cross section for a positive fraction, the end for a negative one.
SlSimdMath::SlVector4 GetPointAcrossTrack(const NavRacingLineTracker* tracker, const SlSimdMath::SlVector4& position, float fraction, int)
{
	using namespace SlSimdMath;
	SlVector4 result = position;
	NavRacingLineTracker local;
	local.SetFixedRacingLine(tracker->m_location.m_pLine, tracker->m_location.m_segment, 0);
	local.UpdatePosition(result, 0);
	NavRacingLineLocation location;
	float adjust = 0.0f;
	local.GetPointDownRacingLine(0.0f, &location, &adjust, 0, 0);
	if (location.m_pLine == 0)
	{
		return result;
	}
	const int next = location.m_pLine->GetNext(location.m_segment);
	const Siff::NavData::NavWaypointLink* const from = location.m_pLine->m_pSegments[location.m_segment].m_pLink;
	const Siff::NavData::NavWaypointLink* const to = location.m_pLine->m_pSegments[next].m_pLink;
	const SlVec along = SlVec::Splat(location.m_along);
	SlVec edge;
	__m128 amount;
	if (fraction > 0.0f)
	{
		const SlVec a(from->m_crossSectionStart);
		edge = a + (SlVec(to->m_crossSectionStart) - a) * along;
		amount = _mm_set_ss(fraction);
	}
	else
	{
		const SlVec a(from->m_crossSectionEnd);
		edge = a + (SlVec(to->m_crossSectionEnd) - a) * along;
		amount = _mm_set_ss(-fraction);
	}
	(SplatX(SlVec(amount)) * (edge - SlVec(location.m_position)) + SlVec(location.m_position)).Store(result);
	return result;
}

// The point at the target position that is as far across the track as the point is across the
// track at the tracker.
SlSimdMath::SlVector4 BehaviourBase::GetMatchingPointAcrossTrack(const NavRacingLineTracker* tracker, const SlSimdMath::SlVector4& point, const SlSimdMath::SlVector4& target)
{
	using namespace SlSimdMath;
	NavRacingLineLocation location;
	float adjust = 0.0f;
	const_cast<NavRacingLineTracker*>(tracker)->GetPointDownRacingLine(0.0f, &location, &adjust, 0, 0);
	const SlVec origin(location.m_position);
	SlVector4 up;
	location.GetTrackSide(&up);
	const float offset = Dot3(SlVec(point) - origin, SlVec(up)).X();
	return GetPointAcrossTrack(tracker, target, GetFractionAcrossTrack(location, offset), 0);
}

void BehaviourBase::UpdateControls()
{
}

BehaviourBase::BehaviourBase()
{
	m_pRacer = 0;
	m_mask |= MessageReceiver::kGroup_Behaviours;
	m_freeCamAllowed =
		(SeApp::ms_pSingleton->FindCommandLineArg("freecam") != 0 || SeApp::ms_pSingleton->m_settings.m_toolMode != 0) ? 1 : 0;
	m_mode = 0;
	m_navCluster.m_extraSearchMask = 0x3FFFF;
}

// the destructor lets go of the racer before the nav object cluster clears its instances
BehaviourBase::~BehaviourBase()
{
	m_pRacer = 0;
}

// Not in the original: whether the racer searches the track ahead at this tick (NavObjectCluster::OnUpdate, a costly search).
// The racers take turns a sixtieth of a second apart, as the original's did an update apart.
int BehaviourAIBase::IsSearchTurn(int racers) const
{
	const unsigned int gap = SeTickRate::TicksPerBaseTick();
	return SeClockManager::ms_pSE_RTTI_SINGLETON->m_updateTicks % (racers * gap) == m_pRacer->m_index * gap;
}

// The AI behaviour starts with no racer.
BehaviourAIBase::BehaviourAIBase()
{
	m_pRacer = 0;
}

void BehaviourAIBase::UpdateControls()
{
	Racer* const racer = m_pRacer;
	const int control = racer->m_control;
	if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
	{
		return;
	}

	int index = 0;
	if (racer->m_driveMode == eDriveMode_Plane)
	{
		index = 2;
	}
	else if (racer->m_driveMode == eDriveMode_Boat)
	{
		index = 1;
	}
	SlGamepad* const pad = racer->GetGamepad();
	if (pad == 0)
	{
		return;
	}

	const ControlScheme* const scheme = &ControlSchemeList::GetPadSchemeList(pad, m_pRacer->m_pUser)->m_schemes[index];
	UpdateCameras(scheme, pad);
	UpdateDebugControls(scheme, pad);

	if (GameManager::ms_pSE_RTTI_SINGLETON != 0 &&
		GameManager::ms_pSE_RTTI_SINGLETON->m_takeover != 0)
	{
		UpdateTakeOverCheck();
	}
}

void BehaviourAIBase::OnEnter()
{
	Racer* const racer = static_cast<Racer*>(GetOwnerObject());
	m_pTracker = &racer->m_lineTracker;
	m_pRacer = racer;

	const ServiceList* const services =
		&racer->m_services;
	m_pInventory = static_cast<Inventory*>(services->GetService(ServiceHash_INVENTORY));
	m_armed = 0;

	// the profile is named by the racer's name (when it has one)
	const char* name = g_pEmptyString;
	if (m_pRacer->m_characterName.m_uLength != 0)
	{
		name = m_pRacer->m_characterName.m_pData;
	}
	AIProfile_Base* profile = AIProfileManager::FindByHash(AIProfileManager::ms_pVehicleHandling, Hash(name));
	m_pProfile = static_cast<AIProfile_VehicleHandling*>(profile);
	if (profile == 0)
	{
		profile = AIProfileManager::FindByHash(AIProfileManager::ms_pVehicleHandling, Hash("default"));
		m_pProfile = static_cast<AIProfile_VehicleHandling*>(profile);
	}

	m_rollDelay = RandGame.genrand_f32() * 10.0f + 10.0f;

	const float spread = RandGame.genrand_f32() * 6.0f - 3.0f;
	m_pAbilities = 0;
	m_lineOffsetDirty = 1;
	m_nextB = spread;
	m_nextA = spread;
	m_wobbleTimer = -1.0f;
	m_drawn = 0.0f;
	m_rollSpeed = RaceHandler::m_pTrack->GetRollingStartSpeedMps();
}

void BehaviourBase::FixMaxSpeedMps(float speed, unsigned int apply)
{
	Racer* const racer = m_pRacer;
	const float topSpeed = racer->m_classTopSpeed * kMphToMetresPerSecond;
	racer->m_gameTypeSpeedMul = speed / topSpeed;
	if (apply == 0)
	{
		return;
	}
	SlSimdMath::SlVector4 facing;
	{
		const SePtr<SeInstanceNode> node = racer->GetNode();
		facing = static_cast<SeInstanceTransformNode*>(node.Get())->m_local.row[2];
	}
	facing.X() = speed * facing.X();
	facing.Y() = speed * facing.Y();
	facing.Z() = speed * facing.Z();
	facing.W() = speed * facing.W();
	m_pRacer->SetLinVelocity(facing);
}
