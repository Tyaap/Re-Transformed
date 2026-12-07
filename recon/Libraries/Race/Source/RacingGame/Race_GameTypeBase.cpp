#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/NetMessage_RaceModeComplex.h"
#include "Libraries/Race/Source/NetMessage_RaceModeEvent0.h"
#include "Libraries/Race/Source/NetMessage_RaceModeEvent1.h"
#include "Libraries/Race/Source/NetMessage_RaceModeEvent2.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/RaceNetMessageFactory.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/Race_GameTypeBarriers.h"
#include "Libraries/Race/Source/Race_GameTypeBoostChallenge.h"
#include "Race_GameTypeCaptureChao.h"
#include "Libraries/Race/Source/Race_GameTypeCheckpointChallenge.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_DeRez.h"
#include "Libraries/Race/Source/Race_GameTypeDestruction.h"
#include "Race_GameTypeDriftChallenge.h"
#include "Libraries/Race/Source/Race_GameType_HotLap.h"
#include "Libraries/Race/Source/Race_GameTypeItemCollect.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_Knockout.h"
#include "Libraries/Race/Source/Race_GameTypePanza.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_Pursuit.h"
#include "Race_GameTypeTilt.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_Versus.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerCollisionSphere.h"
#include "RacerGhost.h"

#include "RacerLives.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/ResourceList.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/Race/Source/SecondaryScreenManager.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "Libraries/Race/Source/User.h"
#include "Libraries/Race/Source/UserManager.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "WeaponObject.h"
#include "Libraries/Race/Source/World.h"
#include "cFrontEndManager.h"
#include "Libraries/Race/Source/GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/HUDManager.h"
#include "HudMsgParam.h"
#include "RacePosition.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeManagerBaseTypes.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlowdownSeverity.h"
#include "SmsMsgParam.h"
#include "Libraries/SumoNet/SumoNet/NetMessageManager.h"
#include <stdlib.h>
#include <string.h>
#include "Libraries/Race/Source/Frontend/AnnouncerShoutHashes.h"
#include "Libraries/Race/Source/GameConfig.h"
#include <new>
#include "Libraries/Race/Source/MiniMapSetup.h"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Race/Source/GameInfo.h"

#include "SeSceneGraph/Common/SeFolder.h"
#include "GameEffectParticleSystem.h"
#include "GameEffectsManager.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SlMemory/Common/SlMemory.h"
#include "Track.h"
#include "Libraries/Race/Source/Race_GameTypeFree.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/GameEffect.h"
#include "WeaponLaunchProperties.h"

#include "Libraries/Race/Source/WeaponManager.h"
#include "Libraries/Race/Source/HUDSetup.h"
#include "Libraries/Race/Source/HUDObject_MiniMap.h"
#include "Libraries/Race/Source/MiniMapManager.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include <stdio.h>
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeLocatorManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeInstanceFolderNode.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/RacingGame/eRaceModeEvent.h"
#include <float.h>
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class Finisher;

ResourceList Race_GameTypeBase::m_GameModeResources;          // 0x00BD5144
ResourceList Race_GameTypeBase::m_GameModeResourcesReload;    // 0x00BD5148

namespace
{
	const int kNumSwipeTimers = 10;

	const unsigned int kNameSize = 0x40;
	const unsigned int kMaxNameLength = 0x10;
	const float kTutorialTime = 8.0f;

	const unsigned int kNumFinishReasons = 6;
	const unsigned int kSwipeShoutTime = 2000;

	const unsigned int kIcon_Target = 0x7D65CAFC;
}

static const char* SetupHud = "ui\\frontend\\gamemodes_hud\\gamemodes_hud";                         // 0x00B77C28

// The track's map bounds: the X and Z of the locators tagged BottomLeft and TopRight, when both exist.

::SlCameraBase* Race_GameTypeBase::CreateCustomCamera(Racer*)
{
	return 0;
}

// only Overtake counts used time pickups (PC: folded empty body 0x0068CB30)
void Race_GameTypeBase::TimePickupUsed(Racer*)
{
}

bool Race_GameTypeBase::InitGridPosition(Racer*, int, int)
{
	return false;
}

void Race_GameTypeBase::Init()
{
}

void Race_GameTypeBase::Render()
{
}

void Race_GameTypeBase::SortFinalPositions(Finisher*, int)
{
}

// The constructor: the mini map camera set up, a 20 s timer default, the mode's flags and the ten racer slots
// (cleared, with their floats at -1).

Race_GameTypeBase::Race_GameTypeBase()
{
	m_warningStart = 20.0f;
	m_time = 0.0f;
	m_sortAscending = 0;
	m_limit = 0.0f;
	m_addFinishers = 0;
	m_ghostHitTimer = 0.0f;
	m_warning = 0;
	m_running = 0;
	m_countDown = 0;
	m_winCompletesRace = 0;
	m_ghostCollisions = 0;
	m_modeFlag = 0;
	m_ghostHittable = 0;
	m_tutorialPending = 1;
	m_loadState = kGameTypeState_Unloaded;
	m_runState = kGameTypeState_Stopped;
	m_ghostLives = 3;
	m_ghostHitRadius = 3;
	m_interestedInVehicularCollision = 1;
	m_firstRun = 1;
	m_showEliminations = 1;
	for (int i = 0; i < 10; ++i)
	{
		m_eliminated[i] = 0;
		m_eliminationTimers[i] = -1.0f;
	}
}

void Race_GameTypeBase::Reset()
{
	for (int i = 0; i <RaceHandler::kMaxRacers; ++i)
	{
		m_eliminated[i] = 0;
		m_eliminationTimers[i] = -1.0f;
	}
}

// the positions sorted by their key: falling, or rising with m_sortAscending
int __cdecl RacePositionCompare(const void* a, const void* b)
{
	if (static_cast<const RacePosition*>(a)->m_key < static_cast<const RacePosition*>(b)->m_key)
	{
		return 1;
	}
	if (static_cast<const RacePosition*>(a)->m_key > static_cast<const RacePosition*>(b)->m_key)
	{
		return -1;
	}
	return 0;
}

int __cdecl RacePositionCompareRising(const void* a, const void* b)
{
	if (static_cast<const RacePosition*>(a)->m_key < static_cast<const RacePosition*>(b)->m_key)
	{
		return -1;
	}
	return static_cast<const RacePosition*>(a)->m_key > static_cast<const RacePosition*>(b)->m_key;
}

// sorts the positions and numbers the racers; finished racers become finishers
void Race_GameTypeBase::UpdateCurrentPositions(RacePosition* positions)
{
	const int numRacers = RaceHandler::m_iNumActiveRacers;
	if (positions == 0)
	{
		return;
	}
	qsort(positions, static_cast<size_t>(numRacers), sizeof(RacePosition), m_sortAscending == 0 ? RacePositionCompare : RacePositionCompareRising);
	for (int i = 0; i < numRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(positions[i].m_racer);
		if (racer == 0)
		{
			continue;
		}
		RacerStats* const stats = racer->m_pRacerStats;
		if (stats == 0)
		{
			continue;
		}
		stats->m_position = i;
		if (m_addFinishers != 0 && stats->GetIsMyRaceComplete() != 0)
		{
			SlDebugPrintfNoLevel("Adding Racer %u finisher. UpdateCurrentPositions().\n", positions[i].m_racer);
			RaceHandler::AddFinisher(positions[i].m_racer, ::eFinishReason_Finished);
		}
	}
}

void Race_GameTypeBase::DeloadResources()
{
	if (m_loadState != kGameTypeState_Unloaded)
	{
		m_GameModeResources.UnloadResources();
		m_GameModeResourcesReload.UnloadResources();
		m_loadState = kGameTypeState_Unloaded;
	}
}

int Race_GameTypeBase::HasLoadedResources()
{
	if (m_GameModeResources.GetSize() != 0)
	{
		if (!m_GameModeResources.IsLoaded())
		{
			return 0;
		}
	}
	if (m_GameModeResourcesReload.GetSize() == 0)
	{
		return 1;
	}
	return m_GameModeResourcesReload.IsLoaded();
}

void Race_GameTypeBase::LoadedInit()
{
	InitHUD();
	SetupLoadInit();
}

void Race_GameTypeBase::SynchronisedUpdate()
{
	const unsigned char state = m_runState;
	if (state == kGameTypeState_Running || state == kGameTypeState_Ready)
	{
		SyncModeUpdate();
	}
}

void Race_GameTypeBase::ReadyToStart()
{
	if (m_runState == kGameTypeState_Running)
	{
		return;
	}
	m_loadState = kGameTypeState_Loaded;
	m_runState = kGameTypeState_Ready;
	LoadedInit();
	EnableGameNodes(1);
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetMode(SecondaryScreenManager::kMode_Race);
}

void Race_GameTypeBase::Start()
{
	if (m_runState == kGameTypeState_Stopped)
	{
		ReadyToStart();
	}
	if (m_runState == kGameTypeState_Ready)
	{
		m_runState = kGameTypeState_Running;
	}
}

void Race_GameTypeBase::Stop()
{
	m_runState = kGameTypeState_Stopped;
	ResetGameNodes();
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetMode(SecondaryScreenManager::kMode_FrontEnd);
}

void Race_GameTypeBase::InitialiseTimer(float start, float limit, unsigned int countDown, unsigned int mode, float offset)
{
	m_time = start;
	m_countDown = countDown;
	m_limit = limit;
	m_running = 1;
	m_warning = mode;
	m_beepTimer = 0.0f;
	m_warningShown = 0;
	if (countDown == 0)
	{
		m_warningStart = limit - offset;
		return;
	}
	m_warningStart = offset;
}

NetMessage_RaceModeComplex* Race_GameTypeBase::SendNetMessage_CreateComplex()
{
	RaceNetMessageFactory* const factory = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory;
	if (factory != 0)
	{
		return static_cast<NetMessage_RaceModeComplex*>(factory->CreateMessage(RaceNetMessageFactory::kMessage_RaceModeComplex));
	}
	return 0;
}

void Race_GameTypeBase::SendNetMessage_SendComplex(NetMessage_RaceModeComplex* message)
{
	SumoNet::NetMessageManager* const sender = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageManager;
	if (sender != 0 && message != 0)
	{
		sender->SendMessage(message, 0);
	}
}

// a race mode event goes to every peer as one of three net messages (by how many values it has)
void Race_GameTypeBase::SendNetMessage_RaceModeEvent(int racer, int event, int value, int extra)
{
	RaceNetMessageFactory* const factory = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory;
	SumoNet::NetMessageManager* const sender = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageManager;
	if (factory == 0 || sender == 0)
	{
		return;
	}
	if (extra != 0)
	{
		NetMessage_RaceModeEvent2* const message = static_cast<NetMessage_RaceModeEvent2*>(factory->CreateMessage(RaceNetMessageFactory::kMessage_RaceModeEvent2));
		if (message != 0)
		{
			message->SetParameters(racer, event, value, extra);
			sender->SendMessage(message, 0);
		}
	}
	else if (value != 0)
	{
		NetMessage_RaceModeEvent1* const message = static_cast<NetMessage_RaceModeEvent1*>(factory->CreateMessage(RaceNetMessageFactory::kMessage_RaceModeEvent1));
		if (message != 0)
		{
			message->SetParameters(racer, event, value);
			sender->SendMessage(message, 0);
		}
	}
	else
	{
		NetMessage_RaceModeEvent0* const message = static_cast<NetMessage_RaceModeEvent0*>(factory->CreateMessage(RaceNetMessageFactory::kMessage_RaceModeEvent0));
		if (message != 0)
		{
			message->SetParameters(racer, event);
			sender->SendMessage(message, 0);
		}
	}
	RaceNetDebugPrintf("Sending race mode event %d...", event);
}

void Race_GameTypeBase::OnNetMessage_RaceModeEvent(int racer, int event, int value, int)
{
	switch (event)
	{
	case ::eRaceModeEvent_GhostTouch:
		GhostyTouch(racer, value);
		return;
	case ::eRaceModeEvent_GameWon:
		ProcessGameWonMessage(racer, value);
		return;
	case ::eRaceModeEvent_Eliminated:
		SlDebugPrintfNoLevel("Adding Racer %u finisher. OnNetMessage_RaceModeEvent().\n", racer);
		RaceHandler::AddFinisher(racer, ::eFinishReason_Eliminated);
		return;
	case ::eRaceModeEvent_Finished:
		SlDebugPrintfNoLevel("Adding Racer %u finisher. OnNetMessage_RaceModeEvent().\n", racer);
		RaceHandler::AddFinisher(racer, ::eFinishReason_Finished);
		return;
	}
	SlDebugPrintfNoLevel("Unhandled Event message\n");
}

// the racer's name for the HUD (a network player's own, "CPU" for an unnamed computer racer
// online), cut to 14 characters and a dot when longer than 16
void Race_GameTypeBase::GetPlayerName(int racer, char* name)
{
	if (name == 0)
	{
		return;
	}
	const Racer* const car = RaceHandler::GetCar(racer);
	if (car == 0)
	{
		return;
	}
	if (!Network_IsNetworkGame())
	{
		strcpy_s(name, kNameSize, car->m_pDriver != 0 ? car->m_pRacerInfo->m_pDisplayName : "");
	}
	else if ((car->m_control != EControlType_AI && car->m_control != EControlType_RemoteAI))
	{
		strcpy_s(name, kNameSize, Network_GetPlayerName(static_cast<unsigned int>(racer)));
	}
	else
	{
		strcpy_s(name, kNameSize, car->m_pDriver != 0 ? car->m_pRacerInfo->m_pDisplayName : "CPU");
	}
	if (strlen(name) > kMaxNameLength)
	{
		name[0xE] = '.';
		name[0xF] = '\0';
	}
}

void Race_GameTypeBase::EnableRacerLives(unsigned int enable, unsigned int racerIndex, float time)
{
	const int count = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < count; ++i)
	{
		if (racerIndex != 0xFFFFFFFF && racerIndex != static_cast<unsigned int>(i))
		{
			continue;
		}

		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}

		const ServiceList* const services =
			&racer->m_services;
		RacerLives* const lives = static_cast<RacerLives*>(services->GetService(ServiceHash_RACERLIVES));
		if (lives != 0)
		{
			racer->m_pRacerStats->m_lives = static_cast<char>(enable);
			lives->Enable(time);
		}
	}
}

void Race_GameTypeBase::RemoveGhosts()
{
	if (m_ghostCollisions == 0)
	{
		return;
	}

	for (unsigned int i = 0; i < 10; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(static_cast<int>(i));
		if (racer == 0)
		{
			continue;
		}

		racer->m_statusController.ClearStatus(::status_Eliminated);
		racer->m_statusController.ClearStatus(::status_Ghost);

		const ServiceList* const services = &racer->m_services;
		RacerGhost* const ghost = static_cast<RacerGhost*>(services->GetService(ServiceHash_RACERGHOST));
		if (ghost != 0)
		{
			ghost->Disable();
		}

		RacerCollisionSphere* const sphere = static_cast<RacerCollisionSphere*>(services->GetService(ServiceHash_RACERCOLLISIONSPHERE));
		if (sphere != 0)
		{
			sphere->Disable();
		}
	}
}

void Race_GameTypeBase::ProcessGhostCollisions(Racer* first, Racer* second)
{
	const bool firstIsGhost = first != 0 && (first->m_statusController.m_activeStatusMask & ::status_Ghost) != 0;
	const bool secondIsGhost = second != 0 && (second->m_statusController.m_activeStatusMask & ::status_Ghost) != 0;

	Racer* toucher;
	Racer* ghost;
	if (firstIsGhost)
	{
		ghost = first;
		toucher = second;
		if (secondIsGhost)
		{
			return;
		}
	}
	else
	{
		ghost = second;
		toucher = first;
		if (!secondIsGhost)
		{
			return;
		}
	}

	if (toucher != 0 && ghost != 0 && (toucher->m_statusController.m_activeStatusMask & ::status_Immune) == 0)
	{
		SendNetMessage_RaceModeEvent(toucher->m_index, ::eRaceModeEvent_GhostTouch, ghost->m_index, 0);
	}
}

// every game type's tuning.
void Race_GameTypeBase::SerialiseXmlData(SlXMLAttribute* parent, unsigned int flags)
{
	if (flags == 0)
	{
		return;
	}
	// Race_GameTypeTargetSmash: the shared empty body on the PC
	Race_GameTypeBarriers::SerialiseModeXmlData(parent, flags);
	Race_GameTypeBoostChallenge::SerialiseModeXmlData(parent, flags);
	Race_GameTypeCheckpointChallenge::SerialiseModeXmlData(parent, flags);
	Race_GameTypeDeRez::SerialiseModeXmlData(parent, flags);
	Race_GameTypeDestruction::SerialiseModeXmlData(parent, flags);
	Race_GameTypePursuit::SerialiseModeXmlData(parent, flags);
	Race_GameTypePanza::SerialiseModeXmlData(parent, flags);
	// Race_GameTypeOvertake: the shared empty body on the PC
	Race_GameTypeItemCollect::SerialiseModeXmlData(parent, flags);
	Race_GameTypeKnockout::SerialiseModeXmlData(parent, flags);
	Race_GameTypeVersus::SerialiseModeXmlData(parent, flags);
	Race_GameTypeDriftChallenge::SerialiseModeXmlData(parent, flags);
	// Race_GameTypeRingRace: the shared empty body on the PC
	Race_GameTypeHotLap::SerialiseModeXmlData(parent, flags);
	Race_GameTypeCaptureChao::SerialiseModeXmlData(parent, flags);
}

void Race_GameTypeBase::ProcessVehicleTovehicleCollision(Racer* first, Racer* second)
{
	if (first != 0 && second != 0)
	{
		SMS::MsgParam other;
		other.m_pRacer = second;
		first->HandleScoringMessage(HASH_Score_Crashed, &other, 1);
		other.m_pRacer = first;
		second->HandleScoringMessage(HASH_Score_Crashed, &other, 1);
	}
}

int Race_GameTypeBase::GetWTEventId()
{
	return cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_event;
}

int Race_GameTypeBase::GetWtEventDiff()
{
	return g_GameConfig.m_difficulty;
}

// an empty loop over the racers in game mode 1 (the body was compiled out)
void Race_GameTypeBase::OnFinalPositionsUpdated()
{
	if (GetGameMode() == eGameMode_Online)
	{
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
		}
	}
}

void Race_GameTypeBase::ResetEliminationDisable(unsigned int racerIndex)
{
	Racer* const racer = RaceHandler::GetCar(static_cast<int>(racerIndex));
	if (racer != 0)
	{
		VehicleModel* const model = racer->GetVehicleModel(
			static_cast<::eVehicleTypes>(racer->GetVehicleModelType()));
		if (model != 0)
		{
			model->Enable(1, 1);
		}
		racer->m_statusController
			.ClearStatus(::status_Immune);
	}
	m_eliminationTimers[racerIndex] = -1.0f;
}

// ShowEliminatedSwipe: the announcer calls the finish reason (0x80CE5B0D finished, 0xA8D1618A
// time over, 0xA00C90C6 eliminated, 0x1DFDA63D failed) and, for a racer with a view, the HUD
// clears the swipe (0x84), shows it with the reason's text (0x86; the hashes are made once), and
// hides the 0x57 and 0x3C overlays.
void Race_GameTypeBase::ShowEliminatedSwipe(unsigned int racerIndex, ::eFinishReason reason)
{
	static const unsigned int s_texts[kNumFinishReasons] = {
		Hash("MODE_FINISHED"), Hash("MODE_FINISHED"), Hash("TIME_OVER"), Hash("ELIMINATED"), Hash("FAILED"), Hash("TIME_OVER"),
	};
	const unsigned int shouts[kNumFinishReasons] = {
		HASH_RaceEnd_Finished, HASH_RaceEnd_Finished, HASH_RaceEnd_TimeOver, HASH_RaceEnd_Eliminated, HASH_Failed, HASH_RaceEnd_TimeOver,
	};
	Announcer::PlayAnnouncerShout(shouts[reason], 1, 0, kSwipeShoutTime);
	Racer* const racer = RaceHandler::GetCar(static_cast<int>(racerIndex));
	if (racer == 0 || racer->m_view == Racer::kNoView)
	{
		return;
	}
	RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_ELIMINATED_SHOW, racer->m_view, 0, 0);
	const HUD::MsgParam text(static_cast<int>(s_texts[reason]));
	RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_ELIMINATED_SET_TEXT, racer->m_view, &text, 1);
	RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_HIDE, racer->m_view, 0, 0);
	RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HEALTH_BAR_HIDE, racer->m_view, 0, 0);
}

void Race_GameTypeBase::HideEliminatedSwipe(unsigned int racer)
{
	const Racer* const car = RaceHandler::GetCar(static_cast<int>(racer));
	if ((car->m_control != EControlType_AI && car->m_control != EControlType_RemoteAI) && car->m_view != Racer::kNoView)
	{
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_ELIMINATED_HIDE, car->m_view, 0, 0);
	}
	m_eliminationTimers[racer] = -1.0f;
}

void Race_GameTypeBase::HideAllEliminatedSwipes()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const Racer* const car = RaceHandler::GetCar(i);
		if ((car->m_control != EControlType_AI && car->m_control != EControlType_RemoteAI) && car->m_view != Racer::kNoView)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_ELIMINATED_HIDE, car->m_view, 0, 0);
		}
		m_eliminationTimers[i] = -1.0f;
	}
}

// an elimination swipe that runs out switches the racer's vehicle off
void Race_GameTypeBase::UpdateEliminated(float dt)
{
	if (m_showEliminations == 0 || dt <= 0.0f)
	{
		return;
	}
	for (int i = 0; i < kNumSwipeTimers; ++i)
	{
		float& timer = m_eliminationTimers[i];
		if (!(timer > 0.0f))
		{
			continue;
		}
		timer -= dt;
		if (timer <= 0.0f)
		{
			Racer* const car = RaceHandler::GetCar(i);
			if (car != 0)
			{
				VehicleModel* const model = car->GetVehicleModel(static_cast<::eVehicleTypes>(car->GetVehicleModelType()));
				if (model != 0)
				{
					model->Disable(1, 1);
				}
			}
			timer = 0.0f;
		}
	}
}

// The free play mode has nothing of its own to release: its destructor is the game type base's.

Race_GameTypeFree::~Race_GameTypeFree()
{
}

// a restart reloads the game mode's resources (except the first time) and drops the ghosts
void Race_GameTypeBase::OnRestart()
{
	if (m_firstRun == 0)
	{
		m_GameModeResourcesReload.UnloadResources();
		StartSetupLoad();
		m_GameModeResourcesReload.StartLoadResources();
		m_loadState = kGameTypeState_Reloading;
		m_runState = kGameTypeState_Stopped;
	}
	RemoveGhosts();
	m_firstRun = 0;
	m_showEliminations = 1;
}

// while ready or running: the mode updates (online only while the game runs), the tutorial shows
// once (with the "Newtron" sticker for a random character online in game mode 1), the game timer
// runs, and the eliminations are updated
void Race_GameTypeBase::Update(float dt)
{
	const unsigned char state = m_runState;
	if (state != kGameTypeState_Running && state != kGameTypeState_Ready)
	{
		return;
	}
	if (!Network_IsNetworkGame() || Network_IsGameRunning())
	{
		ModeUpdate(dt);
	}
	if (m_tutorialPending != 0)
	{
		if (m_runState != kGameTypeState_Running)
		{
			UpdateEliminated(dt);
			return;
		}
		m_tutorialPending = 0;
		DoModeTutorial();
		if (Network_IsNetworkGame() && GetGameMode() == eGameMode_Online &&
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasSelectedRandomCharacterByPadIndex(cFrontEndManager::m_MasterPlayerDevice) != 0)
		{
			GameManager* const manager = GameManager::ms_pSE_RTTI_SINGLETON;
			::User* const user = manager->m_pUserManager->GetMasterPadUser();
			manager->ModifySticker(user, "Newtron", 1, 0);
		}
	}
	if (m_runState == kGameTypeState_Running)
	{
		UpdateGameTimer(dt);
	}
	UpdateEliminated(dt);
}

void Race_GameTypeBase::UpdateGameTimer(float dt)
{
	if (m_running == 0)
	{
		return;
	}
	int level = 0;
	if (m_countDown == 0)
	{
		if (m_time < m_limit)
		{
			m_time = dt + m_time;
		}
		if (m_warning != 0 && m_time >= m_warningStart + 0.9f)
		{
			if (m_time >= m_limit - 6.0f)
			{
				level = 3;
			}
			else
			{
				level = m_time >= m_limit - 11.0f ? 2 : 1;
			}
		}
	}
	else
	{
		if (m_time > 0.0f)
		{
			m_time = m_time - dt;
		}
		if (m_warning != 0 && m_time <= m_warningStart)
		{
			if (m_time <= 6.0f)
			{
				level = 3;
			}
			else
			{
				level = m_time <= 11.0f ? 2 : 1;
			}
		}
	}
	if (level != 0)
	{
		m_beepTimer = m_beepTimer - dt;
		if (m_warningShown == 0)
		{
			m_warningShown = 1;
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SOUND_TIMER_CHIME, 0, 0, 0);
		}
		if (m_beepTimer <= 0.0f)
		{
			m_beepTimer = m_beepTimer + 1.0f;
			if (level == 2)
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SOUND_TIMER_COUNT, 0, 0, 0);
			}
			else if (level == 3)
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SOUND_TIMER_COUNT_FINAL, 0, 0, 0);
			}
		}
	}
	if (m_countDown != 0)
	{
		if (!(m_time < 0.0f))
		{
			return;
		}
	}
	else if (!(m_limit < m_time))
	{
		return;
	}
	if (m_warning != 0)
	{
		m_warning = 0;
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SOUND_TIMER_TIME_UP, 0, 0, 0);
	}
	if (!Network_IsNetworkGame() || Network_AmIHost())
	{
		SendNetMessage_RaceModeEvent(RaceHandler::m_pRacePositions[0].m_racer, ::eRaceModeEvent_GameWon, 0, 0);
	}
	if (m_time < 0.0f)
	{
		m_time = 0.0f;
	}
	else if (m_limit < m_time)
	{
		m_time = m_limit;
	}
}

void Race_GameTypeBase::HideMessageText(int racer)
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if (racer != -1 && racer != i)
		{
			continue;
		}
		const Racer* const car = RaceHandler::GetCar(i);
		if (car == 0 || car->m_view == Racer::kNoView)
		{
			continue;
		}
		const int control = car->m_control;
		if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
		{
			continue;
		}
		HUD::MsgParam param(0);
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_PLACEHOLDER_TEXT_HIDE, car->m_view,
			&param, 1);
	}
}

void Race_GameTypeBase::HideTutorialMessageText(int racer)
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if (racer != -1 && racer != i)
		{
			continue;
		}
		const Racer* const car = RaceHandler::GetCar(i);
		if (car == 0 || car->m_view == Racer::kNoView)
		{
			continue;
		}
		const int control = car->m_control;
		if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
		{
			continue;
		}
		HUD::MsgParam param(0);
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TUTORIAL_HIDE_STRING, car->m_view,
			&param, 1);
	}
}

// InstanceParticlesParent / InstanceParticles: a one-off particle effect (0xE0 bytes, 16 byte aligned)
// instanced from the named system (OnInstance(parent, name, 0, 1)) under a parent node -- the given one, or
// the track's effects node for the matrix form -- handed to the game effects manager, started at once and given
// its scale (2 for the matrix form, which also gets its local matrix); a colour, when given, becomes the
// system's colour modifier.
void Race_GameTypeBase::InstanceParticlesParent(char* name, SeInstanceNode* parent, float* colour, float scale)
{
	GameEffectParticleSystem* const effect = new (0x10) GameEffectParticleSystem();
	effect->OnInstance(parent, name, 0, 1);
	RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(effect);
	effect->Start(0.0f);
	effect->m_timeLeft = scale;
	effect->m_spawnTimeEnd = scale;
	if (colour != 0)
	{
		const float red = colour[0];
		const float green = colour[1];
		const float blue = colour[2];
		const float alpha = colour[3];
		effect->SetColourModifier(effect->GetSystem()->Get(), red, green, blue, alpha, -1);
	}
}

void Race_GameTypeBase::InstanceParticles(char* name, SlSimdMath::SlMatrix4& matrix, float* colour)
{
	SeInstanceNode* const parent = RaceHandler::m_pTrack->m_pEffectsNode;
	GameEffectParticleSystem* const effect = new (0x10) GameEffectParticleSystem();
	effect->OnInstance(parent, name, 0, 1);
	RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(effect);
	effect->Start(0.0f);
	effect->m_timeLeft = 2.0f;
	effect->m_spawnTimeEnd = 2.0f;
	effect->SetLocalMatrix(effect->GetSystem()->Get(), 0xFFFFFFFF, matrix);
	if (colour != 0)
	{
		const float red = colour[0];
		const float green = colour[1];
		const float blue = colour[2];
		const float alpha = colour[3];
		effect->SetColourModifier(effect->GetSystem()->Get(), red, green, blue, alpha, -1);
	}
}

// a racer's finishing place (1 = first), or for -1 the best place of the local players
int Race_GameTypeBase::GetWTCriteria(int racer)
{
	if (racer != -1)
	{
		return RaceHandler::GetFinalPositionForRacer(racer) + 1;
	}
	int best = RaceHandler::GetFinalPositionForRacer(0) + 1;
	for (int i = 1; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const int control = RaceHandler::GetCar(i)->m_control;
		if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
		{
			continue;
		}
		const int place = RaceHandler::GetFinalPositionForRacer(i) + 1;
		if (best >= place)
		{
			best = place;
		}
	}
	return best;
}

// each local player who has not seen the mode's tutorial gets it for eight seconds
void Race_GameTypeBase::ShowModeInitialTutorial(int tutorial)
{
	const int numRacers = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < numRacers; ++i)
	{
		const Racer* const car = RaceHandler::GetCar(i);
		if (car == 0)
		{
			continue;
		}
		const int control = car->m_control;
		if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote || car->m_pUser == 0)
		{
			continue;
		}
		if (car->m_pUser->HasPassedTutorial(static_cast<unsigned char>(tutorial)) == 0)
		{
			car->m_pUser->ActivateTutorial(tutorial, kTutorialTime, 1);
		}
	}
}

unsigned int Race_GameTypeBase::UpdateMiniMapIcons(HUD::Minimap_Item* items, unsigned int maxItems, unsigned int viewer)
{
	const MiniMapSetupRecord* const setup = &GameDatabase::m_HUDSetup->m_miniMap;
	int target = -1;
	float iconScale;
	GetMiniMapIconScale(viewer, iconScale);
	GetMiniMapTargetRacer(viewer, target);
	const float scale = iconScale * setup->m_iconScale;
	const unsigned int numRacers = RaceHandler::m_iNumActiveRacers;
	unsigned int used = 0;
	if (GetShowMiniMapRacerIcons() != 0 && static_cast<int>(numRacers + 1) <= static_cast<int>(maxItems))
	{
		const float depthStep = 1.0f / static_cast<float>(numRacers);
		float depth = 0.1f;
		for (unsigned int i = 0; i < numRacers; ++i)
		{
			const int position = RaceHandler::m_pRacePositions[i].m_racer;
			if (RaceHandler::m_ppCar == 0 || position < 0 || position >= RaceHandler::m_iNumCarsInRace)
			{
				continue;
			}
			Racer* const racer = RaceHandler::m_ppCar[position];
			if (racer == 0)
			{
				continue;
			}
			const int index = racer->m_index;
			int shown = RaceHandler::m_pWorld->m_pMiniMapManager->GetRacerDisplay(viewer, index) ? 1 : 0;
			if (shown != 0 && ((racer->m_statusController.m_activeStatusMask & (::status_Ghost | ::status_Eliminated)) != 0 || racer->m_alphaMul < 0.01f))
			{
				shown = 0;
			}
			HUD::Minimap_Item& item = items[index];
			item.m_shown = shown;
			const bool remote = racer->m_control == EControlType_AI || racer->m_control == EControlType_RemoteAI || racer->m_control == EControlType_Remote;
			item.m_alpha = remote ? setup->m_enemyIconOpacity : 1.0f;
			item.m_depth = remote && target != index ? depth : 0.0f;
			item.m_position = racer->GetPhysPosition();
			item.m_scale = scale;
			item.m_icon = racer->GetBigIconHash();
			if ((racer->m_statusController.m_activeStatusMask & ::status_RecentlyHit) != 0)
			{
				item.m_marked = 1;
			}
			depth += depthStep;
		}
		HUD::Minimap_Item& marker = items[numRacers];
		if (target >= 0)
		{
			const HUD::Minimap_Item& targetItem = items[target];
			marker.m_shown = 1;
			marker.m_alpha = targetItem.m_alpha;
			marker.m_depth = targetItem.m_depth + depthStep * 0.5f;
			marker.m_position = targetItem.m_position;
			marker.m_scale = scale;
			marker.m_icon = kIcon_Target;
		}
		else
		{
			marker.m_shown = 0;
		}
		used = numRacers + 1;
	}
	for (unsigned int i = used; i < maxItems; ++i)
	{
		items[i].m_shown = 0;
		items[i].m_depth = 1.0f;
		items[i].m_scale = scale;
	}
	return used;
}

// The destructor: the mode stops (run state 6), resets its game nodes, puts the second screen back to its normal
// mode and lets go of its resources.
Race_GameTypeBase::~Race_GameTypeBase()
{
	m_runState = kGameTypeState_Stopped;
	ResetGameNodes();
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetMode(SecondaryScreenManager::kMode_FrontEnd);
	DeloadResources();
}

// LoadResources: once asked (value 1) the mode adds its own (by its virtual function), the game mode HUD
// ("ui/frontend/gamemodes/hud_gamemo...", type 4) joins the game mode resources and both lists start loading (value 2).
void Race_GameTypeBase::LoadResources()
{
	if (m_loadState != kGameTypeState_Unloaded)
	{
		return;
	}
	StartSetupLoad();
	{
		const SlStringT<char> hud(SetupHud);
		m_GameModeResources.AddResource(hud, ::eResourceType_SumoTool, false);
	}
	m_GameModeResources.StartLoadResources();
	m_GameModeResourcesReload.StartLoadResources();
	m_loadState = kGameTypeState_Loading;
}

// the base has no game nodes of its own (its copy folded with the other empty functions)
void Race_GameTypeBase::ResetGameNodes()
{
}

// the game is won: no ghosts or messages, every racer's stats note it, and the race may complete
void Race_GameTypeBase::ProcessGameWonMessage(int, int)
{
	const int numRacers = RaceHandler::m_iNumActiveRacers;
	RemoveGhosts();
	HideMessageText(-1);
	for (int i = 0; i < numRacers; ++i)
	{
		const Racer* const car = RaceHandler::GetCar(i);
		if (car != 0 && car->m_pRacerStats != 0)
		{
			car->m_pRacerStats->m_finished = 1;
		}
	}
	if (m_winCompletesRace != 0)
	{
		RaceHandler::ForceRaceComplete();
		if ((!Network_IsNetworkGame() || Network_AmIHost()) && RaceHandler::m_eGameResult == 0)
		{
			RaceHandler::SendNetMessage_RaceComplete(::eGameResult_Complete, 1);
		}
	}
	m_showEliminations = 0;
}

// The tutorial's text on the HUD of every player -- or of one -- with a viewport who is watching nothing
// else: the old one goes (message 0x2E), the upper-cased new one comes (message 0x2D). The scale goes unused.
void Race_GameTypeBase::ShowTutorialText(const char* text, float, int racerIndex)
{
	if (text == 0)
	{
		return;
	}
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if (racerIndex != -1 && racerIndex != i)
		{
			continue;
		}
		if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace)
		{
			continue;
		}
		Racer* const racer = RaceHandler::m_ppCar[i];
		if (racer == 0 || racer->m_view == Racer::kNoView)
		{
			continue;
		}
		const int control = racer->m_control;
		if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
		{
			continue;
		}
		SlStringT<char> message(text);
		message.SetToUpper();
		const HUD::MsgParam clear[1] = { HUD::MsgParam(0) };
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TUTORIAL_SHOW_STRING, racer->m_view,
			clear, 1);
		const HUD::MsgParam params[4] = { HUD::MsgParam(0), HUD::MsgParam(message.AsChar()), HUD::MsgParam(0), HUD::MsgParam(0) };
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TUTORIAL_SET_STRING, racer->m_view,
			params, 2);
	}
}

// ShowMessageText: a message (upper-cased when asked) on the HUD (message 0x39: the text, its
// scale, the callback and the flags) of every player -- or of one -- with a viewport who is
// neither eliminated (0x4000000) nor finished.
void Race_GameTypeBase::ShowMessageText(const char* text, float scale, int racerIndex, HUD::HUDQueuedTextCallback* callback, unsigned int flags, unsigned int upperCase)
{
	if (text == 0)
	{
		return;
	}
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if (racerIndex != -1 && racerIndex != i)
		{
			continue;
		}
		if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace)
		{
			continue;
		}
		Racer* const racer = RaceHandler::m_ppCar[i];
		if (racer == 0 || racer->m_view == Racer::kNoView)
		{
			continue;
		}
		const int control = racer->m_control;
		if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote ||
			(racer->m_statusController.m_activeStatusMask & 0x4000000) != 0 || RaceHandler::GetIsFinished(i) != 0)
		{
			continue;
		}
		SlStringT<char> message(text);
		if (upperCase != 0)
		{
			message.SetToUpper();
		}
		const HUD::MsgParam params[4] = { HUD::MsgParam(message.AsChar()), HUD::MsgParam(scale), HUD::MsgParam(callback), HUD::MsgParam(static_cast<int>(flags)) };
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_POPUP_QUEUE_STRING, racer->m_view,
			params, 4);
	}
}

void Race_GameTypeBase::ShowGlobalText(const char* text, float time, HUD::HUDQueuedTextCallback* callback, unsigned int data)
{
	ShowMessageText(text, time, -1, callback, data, 1);
}

// The host blows the racer up: a launch of its own explosion, half a unit up from the racer's
// node, going straight up.

void Race_GameTypeBase::ExplodeRacer(Racer* racer)
{
	using namespace SlSimdMath;
	if (Network_IsNetworkGame() && !Network_AmIHost())
	{
		return;
	}
	WeaponLaunchProperties props;
	props.m_type = ::kWPN_EXPLOSION_ROCKET;
	props.m_pRacer = racer;
	props.m_pTarget = racer;
	(SlVec(static_cast<SeInstanceTransformNode*>(racer->GetNode().Get())->m_local.row[3]) + SlVec(static_cast<SeInstanceTransformNode*>(racer->GetNode().Get())->m_local.row[1]) * 0.5f).Store(props.m_position);
	props.m_surface = WeaponSurfaceTypes_Land;
	props.m_launcher = 0;
	props.m_direction = SlSimdMath::SlVec(g_SlVector4_YAxis);
	RaceHandler::m_pWorld->m_pWeaponManager->LaunchEX(&props);
}

// A folder under a track's root folder, by a path of tags or names each ended by a slash. The root
// is shown on the way. None when a part of the path is not there.

SePtr<SeInstanceNode > Race_GameTypeBase::FindTrackFolder(const char* trackName, const char* path)
{
	SePtr<SeInstanceNode > result;
	SePtr<SeInstanceNode > folder = SePtr<SeGraphNode >(SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstance(FnvHashString(trackName)));
	if (folder.Get() != 0)
	{
		folder.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
		char part[260];
		int length = 0;
		part[0] = 0;
		for (const char* c = path; *c != 0; ++c)
		{
			if (*c != '/')
			{
				part[length] = *c;
				++length;
				continue;
			}
			part[length] = 0;
			SePtr<SeInstanceNode > child = folder->m_pFirstChild;
			while (child.Get() != 0 && !(child->IsA(SeInstanceFolderNode::m_SE_RTTI)
				&& (_stricmp(child->GetTag(), part) == 0 || _stricmp(child->GetName(), part) == 0)))
			{
				child = SePtr<SeInstanceNode >(child->m_pNextSibling);
			}
			if (child.Get() == 0)
			{
				return SePtr<SeInstanceNode >();
			}
			// the folder reached so far is what the function returns: a path with no '/' gives none
			folder = result = child;
			length = 0;
			part[0] = 0;
		}
	}
	return result;
}

void Race_GameTypeBase::InitMiniMapMarkers()
{
	Se_TPointerArray<SeManagedNode > found;
	SlSimdMath::SlVec(_mm_setr_ps(-1.0f, 0.0f, -1.0f, 1.0f)).Store(m_trackBoundsMin);
	SlSimdMath::SlVec(_mm_setr_ps(1.0f, 0.0f, 1.0f, 1.0f)).Store(m_trackBoundsMax);
	SeManagerBase* const manager = SeLocatorManager::ms_pSE_RTTI_SINGLETON;
	if (manager != 0)
	{
		char tag[256];
		sprintf_s(tag, sizeof(tag), "BottomLeft");
		if (manager->FindInstancesByTag(tag, found) != 0)
		{
			const SePtr<SeInstanceTransformNode> bottomLeft(static_cast<SeInstanceTransformNode*>(found[0]));
			sprintf_s(tag, sizeof(tag), "TopRight");
			if (manager->FindInstancesByTag(tag, found) != 0)
			{
				SlSimdMath::SlVector4 first;
				first = bottomLeft->m_world.row[3];
				m_trackBoundsMin.X() = first.X();
				m_trackBoundsMin.Z() = first.Z();
				const SePtr<SeInstanceTransformNode> topRight(static_cast<SeInstanceTransformNode*>(found[0]));
				SlSimdMath::SlVector4 second;
				second = topRight->m_world.row[3];
				m_trackBoundsMax.X() = second.X();
				m_trackBoundsMax.Z() = second.Z();
			}
		}
	}
	(SlSimdMath::SlVec(m_trackBoundsMax) - m_trackBoundsMin).Store(m_trackBoundsSize);
}

void Race_GameTypeBase::RaceEventInterface(int, int, int, void*)
{
}

int Race_GameTypeBase::GetJumboMapMode()
{
	return 0;
}

void Race_GameTypeBase::ModeUpdate(float)
{
}

void Race_GameTypeBase::PostUpdate(float)
{
}

// the minimap camera looks down on the middle of the track's bounds
MiniMap::MiniMapSetup::Camera* Race_GameTypeBase::SetupMiniMapCam()
{
	InitMiniMapMarkers();
	m_miniMapCamera.m_followRacerPos = 0;
	m_miniMapCamera.m_orthographic = 1;
	const float centreX = m_trackBoundsSize.X() * 0.5f + m_trackBoundsMin.X();
	m_miniMapCamera.m_targetX = centreX;
	m_miniMapCamera.m_positionX = centreX;
	const float centreZ = m_trackBoundsSize.Z() * 0.5f + m_trackBoundsMin.Z();
	m_miniMapCamera.m_targetZ = centreZ;
	m_miniMapCamera.m_positionZ = centreZ;
	m_miniMapCamera.m_positionY = 600.0f;
	m_miniMapCamera.m_targetY = 0.0f;
	m_miniMapCamera.m_orthoSize = (m_trackBoundsMax.X() - m_trackBoundsMin.X()) * 0.5f;
	return &m_miniMapCamera;
}

void Race_GameTypeBase::PlayerEliminated(unsigned int index, ::eFinishReason reason)
{
	const int racerIndex = static_cast<int>(index);
	Racer* const racer = RaceHandler::m_ppCar != 0 && racerIndex >= 0 && racerIndex < RaceHandler::m_iNumCarsInRace ? RaceHandler::m_ppCar[racerIndex] : 0;
	if (racer == 0)
	{
		return;
	}
	if (reason != ::eFinishReason_Finished)
	{
		StatusController* const status = &racer->m_statusController;
		status->SetStatus(::status_Eliminated, kStatusForever);
		status->ClearStatus(::status_Immune);
		GameEffectsManager* const effects = RaceHandler::m_pWorld->m_pEffectsManager;
		GameEffect* const effect = effects->GetFreeFromPool(GameEffectHash_Eliminated_01);
		if (effect != 0)
		{
			effect->Reparent(racer->GetShadowNode().Get());
			effect->Restart();
		}
	}
	racer->m_pRacerStats->m_finishTime = FLT_MAX;
	m_eliminationTimers[index] = 1.0f;
	SlDebugPrintfNoLevel("Adding Racer %u finisher. PlayerEliminated().\n", index);
	RaceHandler::AddFinisher(racerIndex, reason);
}

// A ghost touched a racer. A shield takes the hit; a racer that is not already hidden is blown up
// and the ghost scores, possibly earning a life, a sticker and the eliminated count of its index.
void Race_GameTypeBase::GhostyTouch(int racerIndex, int ghostIndex)
{
	Racer* const racer = RaceHandler::GetCar(racerIndex);
	Racer* ghost = RaceHandler::GetCar(ghostIndex);
	if (racer != 0 && ghost != 0)
	{
		const unsigned int status = racer->m_statusController.m_activeStatusMask;
		if ((status & 8) == 0)
		{
			if ((status & ::status_Immune) == 0)
			{
				ghost = RaceHandler::GetCar(ghostIndex);
				unsigned int hits = 0;
				if (ghost->m_pRacerStats != 0)
				{
					hits = ghost->m_pRacerStats->m_ghostLives + 1;
					ghost->m_pRacerStats->m_ghostLives = static_cast<unsigned char>(hits);
				}
				const int authority = !Network_IsNetworkGame() || Network_AmIHost();
				if (m_modeFlag != 0 && m_ghostLives <= hits && ghost->IsPlayerRacer() != 0)
				{
					if (authority != 0)
					{
						ghost->SendNetMessage_RacerEvent(::eRacerEvent_GainLife, -1);
					}
					RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_POWERUP_SHOW, ghost->m_view, 0, 0);
					ghost->m_pRacerStats->m_ghostLives = 0;
					if (ghost->m_pUser != 0)
					{
						GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(ghost->m_pUser, "Rise From Your Grave", 1, 0);
						if (GetGameMode() == eGameMode_Online)
						{
							GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(ghost->m_pUser, "Laser Ghost", 1, 0);
						}
					}
					++m_eliminated[ghostIndex];
					ghost->HandleScoringMessage(HASH_Score_BattleResurected, 0, 1);
					const GenHashTable_AnimationHashes reaction = HASH_Reaction_HappyBig;
					ghost->RequestRacerReaction(reaction, 0.75f, 1);
				}
				racer->m_statusController.SetStatus(::status_Immune, 3.0f);
				SlowdownSeverity severity;
				severity.m_value = SlowdownSeverity::kSeverity_Heavy;
				WeaponObject::ApplyFullWeaponEffect(racer, ::status_SpinOut, severity);
				RacerLives* const lives = static_cast<RacerLives*>(racer->m_services.GetService(ServiceHash_RACERLIVES));
				if (lives != 0)
				{
					lives->Damage(1.0f, 0, ghostIndex);
				}
				const GenHashTable_AnimationHashes hitReaction = HASH_Reaction_Happy;
				ghost->RequestRacerReaction(hitReaction, 0.0f, 1);
				const GenHashTable_AnimationHashes hurtReaction = HASH_Reaction_Sad;
				racer->RequestRacerReaction(hurtReaction, 0.0f, 1);
				ExplodeRacer(racer);
			}
		}
		else
		{
			RaceHandler::m_pWorld->m_pWeaponManager->ShieldHit(racer, 0, static_cast<SeInstanceTransformNode*>(ghost->GetNode().Get())->m_local.row[3], 0);
			racer->PostRumbleEvent(::kPlay_Rumble_Level_1, 0);
			ghost->PostRumbleEvent(::kPlay_Rumble_Level_1, 0);
		}
	}
}

int Race_GameTypeBase::EnableGameNodes(unsigned int enable)
{
	SeManagerBase* const manager = SeFolderManager::ms_pSE_RTTI_SINGLETON;
	if (RaceHandler::m_pCurrentEvent == 0 || RaceHandler::m_pCurrentGame == 0)
	{
		return 1;
	}
	const unsigned int mode = RaceHandler::m_pCurrentGame->m_subMode;
	manager->m_instanceLock.Lock();
	++manager->m_instanceWalks;
	for (SeManagedNodeMap::const_iterator entry = manager->m_pInstances->begin(); entry != manager->m_pInstances->end(); ++entry)
	{
		SeNodeBase* const folder = entry->second;
		const char* name = folder->GetName();
		if (Hash(name) != mode)
		{
			continue;
		}
		SlDebugPrintf(SlDebugLevel_Info, "FOUND RACE MODE NODE");
		if (enable == 0)
		{
			folder->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
		else
		{
			folder->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
		}
	}
	--manager->m_instanceWalks;
	manager->m_instanceLock.Unlock();
	return 1;
}

float Race_GameTypeBase::GetVehicleClassMul(Racer*, float multiplier)
{
	return multiplier;
}

void Race_GameTypeBase::GetRacerMarkerEnabled(unsigned int, unsigned int, int, unsigned int&)
{
}
