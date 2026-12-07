#include "BehaviourRespot.h"

#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/Racer.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"
#include "DisplayListNode.h"
#include "HUDInstance.h"
#include "HUDManager.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/Frontend/AnnouncerShoutHashes.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "ToolSceneManager.h"
#include "Libraries/Race/Source/RacingGame/GameCamera.h"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/GameManager.h"
#include "ServiceList.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "SeCore/Common/SeClockManager.h"
#include "World.h"
#include "AnimSequenceManager.h"
#include "GenHashTable_HUDHashes.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const float kWaitTime = 1.2f;
	const float kShutterTime = 0.5f;
	const float kMaxWaitDistanceSq = 306.25f;

	enum SubState
	{
		kSub_Wait,
		kSub_Shutter,
		kSub_Respot,
		kSub_Reopen,
		kSub_Done
	};
}

BehaviourRespot::BehaviourRespot()
{
	BehaviourBase::Reset();
	m_reason = 0;
	m_driveMode = ::eDriveMode_Any;
	m_point = -1;
	m_weaponsWereOn = 0;
}

void BehaviourRespot::UpdateControls()
{
	CarControls* const controls = static_cast<CarPhysics*>(m_pRacer->m_models[::eVehicleType_Car].m_pBody)->m_pControls;
	controls->m_steerAxis = 0.0f;
	controls->m_gear = 0;
	controls->m_throttleTarget = 0.0f;
	controls->m_clutch = 0.0f;
	controls->m_reverse = 0.0f;
	controls->m_brakeTarget = 0.0f;
	controls->m_steer = 0.0f;
	controls->m_handbrake = 0.0f;
	controls->m_boost = 0.0f;
	controls->m_drift = 0.0f;
}

BehaviourRespot::~BehaviourRespot()
{
	BehaviourBase::Reset();
}

// The respot scene and its animation depend on how many racers other than AI ones share the
// screen; with three or two of them the racer's view picks the variant.

unsigned int BehaviourRespot::GetSceneHash()
{
	if (m_pRacer->IsDRCPlayer())
	{
		return RaceHandler::GetNumLocalHumanRacers() == 1 ? 0xE15264D8u : 0x871BCBF3u;
	}
	unsigned int count = 0;     // the racers sharing the screen (no AI, remote or DRC ones)
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const int control = RaceHandler::GetCar(i)->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI &&
			control != EControlType_Remote && !RaceHandler::GetCar(i)->IsDRCPlayer())
		{
			++count;
		}
	}
	if (count >= 3)
	{
		const unsigned int hashes[4] = { 0x26AE06B0u, 0xF07ACEFBu, 0xF80C2520u, 0xA2849854u };
		return hashes[m_pRacer->m_view];
	}
	if (count == 2)
	{
		const unsigned int hashes[2] = { 0x50A1991Cu, 0x684331F4u };
		return hashes[m_pRacer->m_view];
	}
	return 0xE15264D8u;
}

unsigned int BehaviourRespot::GetAnimHash()
{
	if (m_pRacer->IsDRCPlayer())
	{
		return RaceHandler::GetNumLocalHumanRacers() == 1 ? 0x8061479Fu : 0xC3CD1FB0u;
	}
	unsigned int count = 0;     // the racers sharing the screen (no AI, remote or DRC ones)
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const int control = RaceHandler::GetCar(i)->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI &&
			control != EControlType_Remote && !RaceHandler::GetCar(i)->IsDRCPlayer())
		{
			++count;
		}
	}
	if (count >= 3)
	{
		const unsigned int hashes[4] = { 0xE0726311u, 0x39C0DF58u, 0xD21244F0u, 0x1DD0CE0Du };
		return hashes[m_pRacer->m_view];
	}
	if (count == 2)
	{
		const unsigned int hashes[2] = { 0x96AE2676u, 0xADEE0B05u };
		return hashes[m_pRacer->m_view];
	}
	return 0x8061479Fu;
}

void BehaviourRespot::ChangeSubState(int subState)
{
	Racer* racer;
	m_subState = subState;
	switch (subState)
	{
	case kSub_Wait:
	{
		m_timer = kWaitTime;
		m_screenShown = 0;
		racer = m_pRacer;
		if (!(racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI && racer->m_control != EControlType_Remote))
		{
			return;
		}
		switch (m_reason)
		{
		case RespotReason_Hazard:
		case RespotReason_Crashed:
		case RespotReason_Triggered:
		{
			if (racer->IsHumanControlled() && Network_IsNetworkGame() && GetGameMode() == eGameMode_Online)
			{
				GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pRacer->m_pUser,
					"Fall Out!", 1, 0);
			}
			GameCamera* const camera = m_pRacer->m_pGameCamera;
			camera->m_armed = 1;
			camera->m_delay = 0.0f;
			break;
		}
		case RespotReason_None:
		case RespotReason_OutOfBounds:
		case RespotReason_TransformGate:
		case RespotReason_Scripted2:
		{
			GameCamera* const camera = racer->m_pGameCamera;
			camera->m_armed = 1;
			camera->m_delay = 0.0f;
			break;
		}
		case RespotReason_OffTrack:
			m_timer = 0.0f;
			break;
		default:
			break;
		}
		m_pRacer->RemoveAttachedWeapons(1);
		racer = m_pRacer;
		const HUD::HUDInstance* const view = RaceHandler::m_pWorld->m_pHUDManager->m_instances[racer->m_view];
		const HUD::DisplayListNode* const screen = view->m_displayList.Get();
		const unsigned int layer = screen != 0 ? screen->m_renderList : 0;
		if (!RaceHandler::GetIsFinished(racer->m_index))
		{
			const unsigned int scene = GetSceneHash();
			m_screenShown = static_cast<unsigned char>(ToolSceneManager()->CreateScene(scene, true, layer));
		}
		return;
	}
	case kSub_Shutter:
		m_timer = kShutterTime;
		if (m_reason == RespotReason_OffTrack)
		{
			m_timer = kShutterTime;
		}
		if (m_screenShown != 0 &&
			!RaceHandler::GetIsFinished(m_pRacer->m_index) &&
			RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
		{
			const unsigned int anim = GetAnimHash();
			ToolSceneManager()->PlayObjectAnimByHash(anim, HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, true);
			RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlAudio_Wwise::GetIDFromString("Play_ASN_Shutter"), 0, 0);
		}
		return;
	case kSub_Respot:
	{
		m_timer = 0.0f;
		GameCamera* const respot = m_pRacer->m_pGameCamera;
		if (respot != 0)
		{
			respot->m_delay = 0.0f;
			respot->m_armed = 0;
		}
		if (m_driveMode != ::eDriveMode_Any)
		{
			const unsigned int mode = m_driveMode;
			if (static_cast<unsigned int>(m_pRacer->GetDriveMode(1)) != mode)
			{
				racer = m_pRacer;
				if ((racer->m_statusController.m_activeStatusMask & ::status_AllStar) == 0)
				{
					racer->ForceVehicleTransform(static_cast<::eDriveMode>(mode), 0);
				}
				else
				{
					racer->SetAllStarDriveMode(static_cast<::eDriveMode>(mode));
				}
			}
		}
		const unsigned int reason = m_reason;
		if (reason != RespotReason_WrongWay && (reason <RespotReason_Scripted1 || RespotReason_Scripted2 < reason))
		{
			racer = m_pRacer;
			if (racer->IsLocallyControlled() != 0 && racer->m_services.GetService(ServiceHash_RACERLIVES) != 0)
			{
				const unsigned int flags = m_pRacer->m_statusController.m_activeStatusMask;
				if ((flags & ::status_Immune) == 0 && (flags & ::status_Shield) == 0)
				{
					m_pRacer->SendNetMessage_RacerEvent(::eRacerEvent_LoseLife, -1);
				}
			}
		}
		m_pRacer->m_pendingEvents |= ::eRacerEvent_Respot;
		m_pRacer->HandleRespotEvent(m_point, m_driveMode,
			m_reason);
		racer = m_pRacer;
		if (racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI && racer->m_control != EControlType_Remote && m_reason == RespotReason_OffTrack &&
			(racer->m_statusController.m_activeStatusMask & ::status_Eliminated) == 0)
		{
			Announcer::PlayAnnouncerShout(HASH_Race_Respot, 0, 0, 2000);
		}
	}
	// fall through: the screen reopens at once
	case kSub_Reopen:
	{
		m_timer = kShutterTime;
		if (m_screenShown != 0 &&
			!RaceHandler::GetIsFinished(m_pRacer->m_index) &&
			RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
		{
			const unsigned int anim = GetAnimHash();
			ToolSceneManager()->PlayObjectAnimByHash(anim, HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END, PLAYBACK_LINEAR, true);
			m_animPlayed = 1;
		}
		NavRacingLineTracker* const tracker = m_pTracker;
		if (tracker != 0)
		{
			tracker->m_respotPending = 1;
		}
		return;
	}
	case kSub_Done:
		if (m_screenShown != 0)
		{
			if (m_animPlayed == 0)
			{
				const unsigned int anim = GetAnimHash();
				ToolSceneManager()->PlayObjectAnimByHash(anim, HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END, PLAYBACK_LINEAR, true);
				m_animPlayed = 1;
			}
			if (!RaceHandler::GetIsFinished(m_pRacer->m_index))
			{
				const unsigned int scene = GetSceneHash();
				ToolSceneManager()->KillScene(scene);
			}
		}
		return;
	default:
		return;
	}
}

void BehaviourRespot::OnEnter()
{
	BehaviourBase::OnEnter();
	ChangeSubState(0);
	NavRacingLineTracker* const tracker = m_pTracker;
	if (tracker != 0)
	{
		tracker->m_respotPending = 0;
	}
	m_flag = 0;
	m_pRacer->ResetHandOfGod();
	m_animPlayed = 0;
	m_weaponsWereOn = m_pRacer->GetEnableWeapons();
	m_pRacer->SetEnableWeapons(0);
}

void BehaviourRespot::OnExit()
{
	Racer* const racer = m_pRacer;
	if (racer != 0)
	{
		GameCamera* const respot = racer->m_pGameCamera;
		if (respot != 0)
		{
			respot->m_armed = 0;
			respot->m_delay = 0.0f;
		}
	}
	m_pRacer->ResetHandOfGod();
	m_pRacer->SetEnableWeapons(m_weaponsWereOn);
	m_subState = kSub_Done;
	if (m_screenShown == 0)
	{
		return;
	}
	if (m_animPlayed == 0)
	{
		const unsigned int anim = GetAnimHash();
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())
			->PlayObjectAnimByHash(anim, HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END, PLAYBACK_LINEAR, true);
		m_animPlayed = 1;
	}
	if (RaceHandler::GetIsFinished(m_pRacer->m_index) == 0)
	{
		const unsigned int scene = GetSceneHash();
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->KillScene(scene);
	}
}

void BehaviourRespot::OnUpdate()
{
	BehaviourBase::OnUpdate();
	switch (static_cast<unsigned int>(m_subState))
	{
	case kSub_Wait:
	{
		if (g_AnimSequence.m_entered != 0)
		{
			ProcessMachineStateChanges();
			return;
		}
		Racer* const racer = m_pRacer;
		m_timer = m_timer - SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		float distanceSq = 0.0f;
		if (racer != 0)
		{
			const GameCamera* const respot = racer->m_pGameCamera;
			const ::SlCameraBase* const point = respot->m_pCameras[static_cast<int>(respot->m_type)];
			distanceSq = SlSimdMath::LengthSq3(SlSimdMath::SlVec(point->m_info.m_position) - SlSimdMath::SlVec(racer->GetPhysPosition())).X();
		}
		if (m_timer < 0.0f || distanceSq >= kMaxWaitDistanceSq)
		{
			ChangeSubState(kSub_Shutter);
		}
		return;
	}
	case kSub_Shutter:
	{
		const float timer = m_timer - SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		m_timer = timer;
		if (timer < 0.0f)
		{
			ChangeSubState(kSub_Respot);
		}
		return;
	}
	case kSub_Respot:
		m_timer = kShutterTime;
		m_subState = kSub_Reopen;
		if (m_screenShown != 0 &&
			!RaceHandler::GetIsFinished(m_pRacer->m_index) &&
			RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
		{
			const unsigned int anim = GetAnimHash();
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(anim, HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END, PLAYBACK_LINEAR, true);
			m_animPlayed = 1;
		}
		if (m_pTracker != 0)
		{
			m_pTracker->m_respotPending = 1;
		}
		return;
	case kSub_Reopen:
	{
		const float timer = m_timer - SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		m_timer = timer;
		if (timer < 0.0f)
		{
			m_subState = kSub_Done;
			if (m_screenShown != 0)
			{
				if (m_animPlayed == 0)
				{
					const unsigned int anim = GetAnimHash();
					static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(anim, HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END, PLAYBACK_LINEAR, true);
					m_animPlayed = 1;
				}
				if (!RaceHandler::GetIsFinished(m_pRacer->m_index))
				{
					const unsigned int scene = GetSceneHash();
					static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->KillScene(scene);
				}
			}
		}
		return;
	}
	case kSub_Done:
		ProcessMachineStateChanges();
		return;
	default:
		return;
	}
}
