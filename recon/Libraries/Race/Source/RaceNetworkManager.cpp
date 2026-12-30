#include "SeCore/Common/SeTickRate.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/Frontend/cGameDatabaseHelpers.h"
#include "GameManager.h"
#include "NetCollisionManager.h"
#include "PartyManager.h"
#include "ErrorHandlingManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "RaceNetMessageFactory.h"
#include "RaceNetReplay.h"
#include "RaceNetworkManager.h"
#include "Racer.h"
#include "CarRaceStats.h"
#include "SeCore/Common/SeRTTI.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SoftResetManager.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoUser.h"
#include "Libraries/SumoPlatform/Common/SumoUserManager.h"
#include "User.h"
#include "UserManager.h"
#include "World.h"
#include "Libraries/Race/Source/Frontend/cASNProfile.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/Frontend/cPartyPlayChooseNetType.h"
#include "HUDManager.h"
#include "Libraries/Race/Source/RacingGame/HudMsgParam.h"
#include "Libraries/Race/Source/RacingGame/RacePosition.h"
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/SumoNet/SumoNet/NetBoardsReadRanks.h"
#include "Libraries/SumoNet/SumoNet/NetEvents.h"
#include "Libraries/SumoNet/SumoNet/NetId.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetLocals.h"
#include "Libraries/SumoNet/SumoNet/NetManager.h"
#include "Libraries/SumoNet/SumoNet/NetMatch.h"
#include "Libraries/SumoNet/SumoNet/NetMatchOptionsState.h"
#include "Libraries/SumoNet/SumoNet/NetMatchPeer.h"
#include "Libraries/SumoNet/SumoNet/NetMatchSetupState.h"
#include "Libraries/SumoNet/SumoNet/NetMatchState.h"
#include "Libraries/SumoNet/SumoNet/NetMessage.h"
#include "Libraries/SumoNet/SumoNet/NetMessageManager.h"
#include "Libraries/SumoNet/SumoNet/NetMessageManagerOnline.h"
#include "Libraries/SumoNet/SumoNet/SumoNetNotifications.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/SumoNet/SumoNet/NetPlay.h"
#include "Libraries/SumoNet/SumoNet/SumoNetSizedOutPacket.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "TickerMessage.h"
#include "ToolSceneManager.h"
#include "WeaponManager.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "NetMessage_ChangeNavLine.h"
#include "NetMessage_ContinualFiring.h"
#include "NetMessage_DestroyWeapon.h"
#include "NetMessage_DetonateWeapon.h"
#include "NetMessage_EvadeWeapon.h"
#include "NetMessage_GenericCollidable.h"
#include "NetMessage_GenericRacer.h"
#include "NetMessage_HandleCollision.h"
#include "NetMessage_LaunchWeapon.h"
#include "NetMessage_PerformStunt.h"
#include "NetMessage_RaceComplete.h"
#include "NetMessage_RaceModeComplex.h"
#include "NetMessage_RaceModeEvent0.h"
#include "NetMessage_RaceModeEvent1.h"
#include "NetMessage_RaceModeEvent2.h"
#include "NetMessage_RacerCollision.h"
#include "NetMessage_RacerEvent.h"
#include "NetMessage_RacerFinished.h"
#include "NetMessage_RespotRacer.h"
#include "NetMessage_Score.h"
#include "NetMessage_StartBoostLevel.h"
#include "NetMessage_WeaponEffect.h"
#include "RaceNetPlay.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "NetworkLogFileEvent.h"
#include "SlCore/Common/SlMemoryFunctions.h"
#include "VehicleAudioTweaks.h"
#include <new>
#include <stdio.h>

class SeMenu;

extern "C" __declspec(dllimport) unsigned long __stdcall GetTickCount();

namespace
{
	const unsigned int kLicenceSize = 64;
	const unsigned int kNumErrors = 8;
	const unsigned int kNumLobbyErrors = 6;             // the errors IsNetworkError(false) looks at

	// the errors (each opens its own popup)
	// Guessed: the names.
	enum
	{
		kError_LostConnection = 0,
		kError_Lobby = 1,
		kError_Game = 2,
		kError_ParentalRestricted = 3,
		kError_NoHost = 4,
		kError_HostKicked = 5,
		kError_PeersLeft = 6,
		kError_RaceState = 7,
		// an error's state
		kErrorState_None = 0,
		kErrorState_Pending = 1,
		kErrorState_Shown = 2,
		kErrorState_Handled = 3
	};

	// the match's error codes
	// Guessed: the names.
	enum
	{
		kMatchError_Kicked = 3,
		kMatchError_Parental = 4
	};

	const int kLicenceChannel = 8;
	const int kLicencePriority = 20;
	const unsigned int kMaxMessages = 33;
	const int kMessageChannel = 6;
}

// The race's side of the online match. Members: the RaceNetPlay, the net replay, the message factory, the message
// manager, the NetCollisionManager, the tick count of the last update, the messages sent, the lobby countdown
// (milliseconds, -1 when off), the pads of an accepted invite, the peer whose licence was asked for, its licence
// arrived, the licence (0x40 bytes), the state of each of the 8 network errors (0 none, 1 pending, 2 popup shown, 3
// handled) and the time each has been pending. NetManager::GetMatch / GetEvents, NetEvents::IsResetEvent and
// NetMatch's error code getter are read directly here; HandleError, RegisterError, ResetError and Update_InGame are
// the functions below. ErrorResultCallBack, NetMessageRecv and NetMessageSent are the callbacks they pass.
// NetInPacket::Discard has an empty body, so OnReceivedLicence does nothing more for a packet it does not want.
cASNProfile* g_ASNProfile;  // 0x00BD07A0

RaceNetworkManager* RaceNetworkManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A438

SE_RTTI* RaceNetworkManager::GetSE_RTTI() const
{
	return &RaceNetworkManager::m_SE_RTTI;
}

SE_RTTI* RaceNetworkManager::GetSE_RTTIPtr() const
{
	return &RaceNetworkManager::m_SE_RTTI;
}

int RaceNetworkManager::OnReset()
{
	return 1;
}

void RaceNetworkManager::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x0050CA90 folded on PC with CameoObjectManager::OnDelete
void RaceNetworkManager::OnDelete()
{
	SeNodeBase::OnDelete();
}

int RaceNetworkManager::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int RaceNetworkManager::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void RaceNetworkManager::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

int RaceNetworkManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(this, 2);
	SeApp::ms_pSingleton->AddCallback(this, 4);
	SeApp::ms_pSingleton->AddCallback(this, 3);
	return SeManagerBase::OnOpen();
}

// nothing to do
void RaceNetworkManager::OnNetworkInit()
{
}

void RaceNetworkManager::OnNetworkReset()
{
	for (unsigned int i = 0; i < kNumErrors; ++i)
	{
		m_errors[i] = kErrorState_None;
	}
	m_countdown = -1;
}

void RaceNetworkManager::OnRender()
{
	RaceNetReplay* const replay = m_pReplay;
	if (replay != 0)
	{
		replay->Render();
	}
}

void RaceNetworkManager::CreateNetReplay()
{
	delete m_pReplay;
	m_pReplay = new RaceNetReplay();
}

// the factory and the manager are built in MemAlloc blocks, so they are destroyed and freed apart
void RaceNetworkManager::DestroyInGameNetManagers()
{
	RaceNetMessageFactory*& factory = m_pMessageFactory;
	if (factory != 0)
	{
		factory->~RaceNetMessageFactory();
		MemFree(factory);
		factory = 0;
	}
	SumoNet::NetMessageManager*& messages = m_pMessageManager;
	if (messages != 0)
	{
		messages->~NetMessageManager();
		MemFree(messages);
		messages = 0;
	}
}

// Every game message received goes to the replay first (when recording), then to its handler by type: the weapon
// manager, the collision manager, the race handler, the game type (the secondary one when there is one) or the racer
// it names (messages for racers not in the race are dropped).
void RaceNetworkManager::OnRecvNetMessage(const SumoNet::NetMessage* message)
{
	if (m_pReplay != 0)
	{
		m_pReplay->RecordNetMessage(message);
	}
	switch (message->m_type)
	{
	case RaceNetMessageFactory::kMessage_FillWater:
		RaceHandler::OnNetMessage_FillWater();
		return;
	case RaceNetMessageFactory::kMessage_LaunchWeapon:
		RaceHandler::m_pWorld->m_pWeaponManager->OnNetMessage_LaunchWeapon(static_cast<NetMessage_LaunchWeapon*>(const_cast<SumoNet::NetMessage*>(message)));
		return;
	case RaceNetMessageFactory::kMessage_DestroyWeapon:
		RaceHandler::m_pWorld->m_pWeaponManager->OnNetMessage_DestroyWeapon(static_cast<NetMessage_DestroyWeapon*>(const_cast<SumoNet::NetMessage*>(message)));
		return;
	case RaceNetMessageFactory::kMessage_ContinualFiring:
		RaceHandler::m_pWorld->m_pWeaponManager->OnNetMessage_ContinualFiring(static_cast<NetMessage_ContinualFiring*>(const_cast<SumoNet::NetMessage*>(message)));
		return;
	case RaceNetMessageFactory::kMessage_EndContinualFiring:
	{
		WeaponManager* const weapons = RaceHandler::m_pWorld->m_pWeaponManager;
		weapons->OnNetMessage_EndContinualFiring(RaceHandler::GetCar(static_cast<NetMessage_GenericRacer*>(const_cast<SumoNet::NetMessage*>(message))->GetRacerIndex()));
		return;
	}
	case RaceNetMessageFactory::kMessage_RacerEvent:
	{
		int racerId;
		int event;
		int other;
		const NetMessage_RacerEvent* const racerEvent = static_cast<NetMessage_RacerEvent*>(const_cast<SumoNet::NetMessage*>(message));
		racerId = racerEvent->m_racerId;
		event = racerEvent->m_event;
		other = racerEvent->m_otherRacerId;
		Racer* const racer = RaceHandler::GetCar(racerId);
		if (racer != 0)
		{
			racer->OnNetMessage_RacerEvent(event, other);
		}
		return;
	}
	case RaceNetMessageFactory::kMessage_HandleCollision:
		m_collisionManager.OnNetMessage_HandleCollision(static_cast<NetMessage_HandleCollision*>(const_cast<SumoNet::NetMessage*>(message)));
		return;
	case RaceNetMessageFactory::kMessage_PhantomRacerCollision:
	case RaceNetMessageFactory::kMessage_RacerWeaponPodCollision:
		m_collisionManager.OnNetMessage_PhantomRacerCollision(static_cast<NetMessage_RacerCollision*>(const_cast<SumoNet::NetMessage*>(message)));
		return;
	case RaceNetMessageFactory::kMessage_RaceModeEvent0:
	{
		int event;
		int a;
		static_cast<NetMessage_RaceModeEvent0*>(const_cast<SumoNet::NetMessage*>(message))->GetParameters(event, a);
		(RaceHandler::m_pGameSecondaryType != 0 ? RaceHandler::m_pGameSecondaryType : RaceHandler::m_pGameType)->OnNetMessage_RaceModeEvent(event, a, 0, 0);
		return;
	}
	case RaceNetMessageFactory::kMessage_RaceModeEvent1:
	{
		int event;
		int a;
		int b;
		static_cast<NetMessage_RaceModeEvent1*>(const_cast<SumoNet::NetMessage*>(message))->GetParameters(event, a, b);
		(RaceHandler::m_pGameSecondaryType != 0 ? RaceHandler::m_pGameSecondaryType : RaceHandler::m_pGameType)->OnNetMessage_RaceModeEvent(event, a, b, 0);
		return;
	}
	case RaceNetMessageFactory::kMessage_RaceModeEvent2:
	{
		int event;
		int a;
		int b;
		int c;
		static_cast<NetMessage_RaceModeEvent2*>(const_cast<SumoNet::NetMessage*>(message))->GetParameters(event, a, b, c);
		(RaceHandler::m_pGameSecondaryType != 0 ? RaceHandler::m_pGameSecondaryType : RaceHandler::m_pGameType)->OnNetMessage_RaceModeEvent(event, a, b, c);
		return;
	}
	case RaceNetMessageFactory::kMessage_RaceModeComplex:
		(RaceHandler::m_pGameSecondaryType != 0 ? RaceHandler::m_pGameSecondaryType : RaceHandler::m_pGameType)->OnNetMessage_RaceModeComplex(static_cast<NetMessage_RaceModeComplex*>(const_cast<SumoNet::NetMessage*>(message)));
		return;
	case RaceNetMessageFactory::kMessage_Score:
	{
		int racerId;
		int score;
		racerId = static_cast<NetMessage_Score*>(const_cast<SumoNet::NetMessage*>(message))->m_racerId;
		score = static_cast<NetMessage_Score*>(const_cast<SumoNet::NetMessage*>(message))->m_score;
		Racer* const racer = RaceHandler::GetCar(racerId);
		if (racer != 0)
		{
			racer->OnNetMessage_Score(racerId, score);
		}
		return;
	}
	case RaceNetMessageFactory::kMessage_NextWeapon:
		if (Racer* const racer = RaceHandler::GetCar(static_cast<NetMessage_GenericRacer*>(const_cast<SumoNet::NetMessage*>(message))->GetRacerIndex()))
		{
			racer->OnNetMessage_NextWeapon();
		}
		return;
	case RaceNetMessageFactory::kMessage_WeaponEffect:
		if (Racer* const racer = RaceHandler::GetCar(static_cast<NetMessage_WeaponEffect*>(const_cast<SumoNet::NetMessage*>(message))->GetRacerIndex()))
		{
			racer->OnNetMessage_WeaponEffect(static_cast<NetMessage_WeaponEffect*>(const_cast<SumoNet::NetMessage*>(message)));
		}
		return;
	case RaceNetMessageFactory::kMessage_EnableAllStar:
		if (Racer* const racer = RaceHandler::GetCar(static_cast<NetMessage_GenericRacer*>(const_cast<SumoNet::NetMessage*>(message))->GetRacerIndex()))
		{
			racer->OnNetMessage_EnableAllStar();
		}
		return;
	case RaceNetMessageFactory::kMessage_StartAllStar:
		if (Racer* const racer = RaceHandler::GetCar(static_cast<NetMessage_GenericRacer*>(const_cast<SumoNet::NetMessage*>(message))->GetRacerIndex()))
		{
			racer->OnNetMessage_StartAllStar();
		}
		return;
	case RaceNetMessageFactory::kMessage_StopAllStar:
		if (Racer* const racer = RaceHandler::GetCar(static_cast<NetMessage_GenericRacer*>(const_cast<SumoNet::NetMessage*>(message))->GetRacerIndex()))
		{
			racer->OnNetMessage_StopAllStar(0);
		}
		return;
	case RaceNetMessageFactory::kMessage_CancelAllStar:
		if (Racer* const racer = RaceHandler::GetCar(static_cast<NetMessage_GenericRacer*>(const_cast<SumoNet::NetMessage*>(message))->GetRacerIndex()))
		{
			racer->OnNetMessage_StopAllStar(1);
		}
		return;
	case RaceNetMessageFactory::kMessage_RacerFinished:
		RaceHandler::OnNetMessage_RacerFinished(static_cast<NetMessage_RacerFinished*>(const_cast<SumoNet::NetMessage*>(message)));
		return;
	case RaceNetMessageFactory::kMessage_RaceComplete:
		RaceHandler::OnNetMessage_RaceComplete(static_cast<NetMessage_RaceComplete*>(const_cast<SumoNet::NetMessage*>(message)));
		return;
	case RaceNetMessageFactory::kMessage_RespotRacer:
		if (Racer* const racer = RaceHandler::GetCar(static_cast<NetMessage_RespotRacer*>(const_cast<SumoNet::NetMessage*>(message))->GetRacerIndex()))
		{
			racer->OnNetMessage_Respot(static_cast<NetMessage_RespotRacer*>(const_cast<SumoNet::NetMessage*>(message)));
		}
		return;
	case RaceNetMessageFactory::kMessage_EvadeWeapon:
		RaceHandler::m_pWorld->m_pWeaponManager->OnNetMessage_EvadeWeapon(static_cast<NetMessage_EvadeWeapon*>(const_cast<SumoNet::NetMessage*>(message)));
		return;
	case RaceNetMessageFactory::kMessage_RacerChangeNavLine:
		if (Racer* const racer = RaceHandler::GetCar(static_cast<NetMessage_ChangeNavLine*>(const_cast<SumoNet::NetMessage*>(message))->GetRacerIndex()))
		{
			racer->OnNetMessage_ChangeNavLine(static_cast<NetMessage_ChangeNavLine*>(const_cast<SumoNet::NetMessage*>(message)));
		}
		return;
	case RaceNetMessageFactory::kMessage_WeaponChangeNavLine:
		RaceHandler::m_pWorld->m_pWeaponManager->OnNetMessage_WeaponChangeNavLine(static_cast<NetMessage_ChangeNavLine*>(const_cast<SumoNet::NetMessage*>(message)));
		return;
	case RaceNetMessageFactory::kMessage_WeaponChangeTarget:
		RaceHandler::m_pWorld->m_pWeaponManager->OnNetMessage_WeaponChangeTarget(static_cast<NetMessage_RacerCollision*>(const_cast<SumoNet::NetMessage*>(message)));
		return;
	case RaceNetMessageFactory::kMessage_BeginWeaponPodAttract:
		m_collisionManager.OnNetMessage_BeginWeaponPodAttract(static_cast<NetMessage_RacerCollision*>(const_cast<SumoNet::NetMessage*>(message)));
		return;
	case RaceNetMessageFactory::kMessage_EndWeaponPodAttract:
		m_collisionManager.OnNetMessage_EndWeaponPodAttract(static_cast<NetMessage_GenericCollidable*>(const_cast<SumoNet::NetMessage*>(message)));
		return;
	case RaceNetMessageFactory::kMessage_PerformStunt:
		if (Racer* const racer = RaceHandler::GetCar(static_cast<NetMessage_PerformStunt*>(const_cast<SumoNet::NetMessage*>(message))->GetRacerIndex()))
		{
			racer->OnNetMessage_PerformStunt(static_cast<NetMessage_PerformStunt*>(const_cast<SumoNet::NetMessage*>(message))->GetDirection());
		}
		return;
	case RaceNetMessageFactory::kMessage_DetonateWeapon:
		RaceHandler::m_pWorld->m_pWeaponManager->OnNetMessage_DetonateWeapon(static_cast<NetMessage_DetonateWeapon*>(const_cast<SumoNet::NetMessage*>(message)));
		return;
	case RaceNetMessageFactory::kMessage_CameoHitRacer:
		if (Racer* const racer = RaceHandler::GetCar(static_cast<NetMessage_GenericRacer*>(const_cast<SumoNet::NetMessage*>(message))->GetRacerIndex()))
		{
			racer->OnNetMessage_CameoHitRacer();
		}
		return;
	case RaceNetMessageFactory::kMessage_StartBoostLevel:
		if (Racer* const racer = RaceHandler::GetCar(static_cast<NetMessage_StartBoostLevel*>(const_cast<SumoNet::NetMessage*>(message))->GetRacerIndex()))
		{
			racer->OnNetMessage_StartBoostLevel(static_cast<NetMessage_StartBoostLevel*>(const_cast<SumoNet::NetMessage*>(message))->GetBoostLevel());
		}
		return;
	}
}

// when the countdown ends: a starting round starts (1 when it did), a vote picks the track
int RaceNetworkManager::LobbyCountDownTimeUp()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0 && match->IsRunning())
	{
		SumoNet::NetMatchOptionsState* const options = match->GetOptionsState();
		const int state = options->GetRoundState();
		switch (state)
		{
		case SumoNet::NetMatchOptionsState::RoundState_Starting:
			RaceNetDebugPrintf("Starting game!\n");
			match->CompleteRoster();
			if (!match->StartRound())
			{
				RaceNetDebugPrintf("WARNING: Round not started!\n");
				return 0;
			}
			break;
		case SumoNet::NetMatchOptionsState::RoundState_Voting:
			Network_SetGameTrack(Network_GetGameVoteOption(Network_GetWinningVote()));
			options->SetRoundState(SumoNet::NetMatchOptionsState::RoundState_Idle);
			break;
		}
	}
	return 1;
}

// the host publishes how far the race is: the leader's share of the race, or the share of the
// time limit that has passed
void RaceNetworkManager::UpdateRaceProgress()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match == 0 || !match->IsRunning() || !match->IsHost())
	{
		return;
	}
	SumoNet::NetMatchOptionsState* const options = match->GetOptionsState();
	if (!(RaceHandler::m_eRaceSituation > eRaceSituation_Racing))
	{
		if (RaceHandler::m_eRaceSituation != eRaceSituation_Racing)
		{
			options->SetRoundProgress(0);
			return;
		}
		if (RaceHandler::m_eRaceType == eRaceType_Race)
		{
			const Racer* const leader = RaceHandler::GetCar(RaceHandler::m_pRacePositions->m_racer);
			if (leader == 0)
			{
				return;
			}
			const int progress = static_cast<int>(leader->m_pRacerStats->GetRacePercentage() * 100.0f);
			options->SetRoundProgress(progress < 0 ? 0 : (progress > 100 ? 100 : progress));
			return;
		}
		if (!(RaceHandler::m_fTimeLimit > 0.0f))
		{
			return;
		}
		const float share = RaceHandler::m_RaceTime.m_fTime / RaceHandler::m_fTimeLimit;
		const int progress = static_cast<int>(share * 100.0f);
		options->SetRoundProgress(progress < 0 ? 0 : (progress > 100 ? 100 : progress));
	}
	else
	{
		options->SetRoundProgress(100);
	}
}

// shares the AI racers out between the peers still playing (round robin); the ones this machine
// gets are driven here, the others follow the network
void RaceNetworkManager::DistributeAIRacers()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match == 0 || !match->IsInitialised())
	{
		return;
	}
	unsigned int next = 0;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		int& control = racer->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI)
		{
			continue;
		}
		racer->ClearFixedRacingLine();
		racer->ClearNetRacingLine();
		SumoNet::NetMatchPeer* owner = 0;
		for (int tries = 0; tries < match->GetNumPeers(); ++tries)
		{
			const unsigned int numPeers = match->GetNumPeers();
			SumoNet::NetMatchPeer* const peer = match->GetPeer(static_cast<int>(next % numPeers));
			++next;
			if (peer != 0 && peer->GetStatus() == SumoNet::NetMatchPeer::kStatus_Playing && !peer->IsLobbyReturnRequested())
			{
				owner = peer;
				break;
			}
		}
		if (owner == match->GetMyPeer())
		{
			control = EControlType_AI;
			if (RaceHandler::m_eRaceSituation == eRaceSituation_Racing)
			{
				racer->SwitchToAIControl();
			}
		}
		else
		{
			control = EControlType_RemoteAI;
			if (RaceHandler::m_eRaceSituation == eRaceSituation_Racing)
			{
				racer->SwitchToRemoteControl();
			}
		}
	}
}

// an accepted match invite soft resets the game into the online menus (remembering the pads)
void RaceNetworkManager::HandleInvites()
{
	SumoNet::NetEvents* const events = SumoNet::g_NetManager.GetEvents();
	if (events == 0 || !events->IsResetEvent() || !events->IsMatchInviteIdChanged())
	{
		return;
	}
	if (SoftResetManager::ms_pSE_RTTI_SINGLETON->IsResetInProgress() != 0)
	{
		return;
	}
	if (SoftResetManager::ms_pSE_RTTI_SINGLETON->Reset(SoftResetType_Invite) != 0)
	{
		cPartyPlayChooseNetType::m_bIsLAN = false;
		Network_Reset(false);
		m_invitePads = PartyManager::GetPadMask();
	}
}

// the host makes the timeouts lenient while nothing time critical runs (no turn in the game, or
// a lobby that is not ready)
void RaceNetworkManager::CheckLenientTimeouts()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match == 0 || !match->IsRunning() || !match->IsHost())
	{
		return;
	}
	SumoNet::NetMatchState* const state = match->GetMatchState();
	SumoNet::NetMatchOptionsState* const options = match->GetOptionsState();
	state->GetLenientTimeouts();   // read and discarded
	bool busy;
	if (options->GetRoundState() == SumoNet::NetMatchOptionsState::RoundState_Started)
	{
		busy = m_pNetPlay->IsTurnRunning();
	}
	else
	{
		busy = Network_IsLobbyReady();
	}
	const bool lenient = !busy;
	if (state->GetLenientTimeouts() != lenient)
	{
		RaceNetDebugPrintf("%s lenient timeouts.\n", lenient ? "Setting" : "Unsetting");
		state->SetLenientTimeouts(lenient);
	}
}

// the host ends a round that nobody plays any more
void RaceNetworkManager::VerifyRound()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match == 0 || !match->IsRunning() || !match->IsHost() || match->HasRoundStarted() == 0)
	{
		return;
	}
	for (int i = 0; i < match->GetNumPeers(); ++i)
	{
		SumoNet::NetMatchPeer* const peer = match->GetPeer(i);
		if (peer != 0 && peer->GetStatus() == SumoNet::NetMatchPeer::kStatus_Playing)
		{
			return;
		}
	}
	match->EndRound();
}

void RaceNetworkManager::OnReceivedLicence(SumoNet::NetInPacket& packet, const SumoNet::NetId& from)
{
	const unsigned short wanted = static_cast<unsigned short>(m_licencePeer.GetPeerId());
	if (static_cast<unsigned short>(from.GetPeerId()) == wanted)
	{
		m_licenceReceived = true;
		packet.ReadBytes(reinterpret_cast<unsigned char*>(&m_licence), kLicenceSize);
		RaceNetDebugPrintf("Licence data received.\n");
		return;
	}
	RaceNetDebugPrintf("Warning: Received licence data for different peer. Discarding.\n");
	packet.Discard();
}

bool RaceNetworkManager::IsLicenceReceived() const
{
	return m_licenceReceived;
}

// the peer the licence was asked from has gone
bool RaceNetworkManager::IsLicenceError() const
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	return !(match != 0 && match->GetPeer(m_licencePeer.GetPeerId()) != 0);
}

const FeLicenceInfo* RaceNetworkManager::GetReceivedLicence() const
{
	return &m_licence;
}

void RaceNetworkManager::DestroyActiveDialogs()
{
	PopUpManager::ms_pSE_RTTI_SINGLETON->PostCloseRequest(Hash("kDIALOG_NO_HOST"));
	PopUpManager::ms_pSE_RTTI_SINGLETON->PostCloseRequest(Hash("kDIALOG_HOST_KICKED"));
	PopUpManager::ms_pSE_RTTI_SINGLETON->PostCloseRequest(Hash("kDIALOG_PEERS_LEFT_QUIT"));
	PopUpManager::ms_pSE_RTTI_SINGLETON->PostCloseRequest(Hash("kDIALOG_PEERS_LEFT"));
}

void RaceNetworkManager::ClearPendingErrors()
{
	for (unsigned int i = 0; i < kNumErrors; ++i)
	{
		if (m_errors[i] == kErrorState_Pending)
		{
			m_errors[i] = kErrorState_Handled;
		}
	}
}

// any error (or, with 'all' false, any of the first six) that is pending or shown
int RaceNetworkManager::IsNetworkError(bool all) const
{
	const int count = all ? kNumErrors : kNumLobbyErrors;
	for (int i = 0; i < count; ++i)
	{
		const int state = m_errors[i];
		if (state != kErrorState_None && state != kErrorState_Pending)
		{
			return 1;
		}
	}
	return 0;
}

int RaceNetworkManager::IsNetworkError(int error) const
{
	const int state = m_errors[error];
	return state != kErrorState_None && state != kErrorState_Pending;
}

// no error is waiting for its popup or showing it
int RaceNetworkManager::AreErrorsHandled(bool all) const
{
	const int count = all ? kNumErrors : kNumLobbyErrors;
	for (int i = 0; i < count; ++i)
	{
		const int state = m_errors[i];
		if (state == kErrorState_Shown || state == kErrorState_Pending)
		{
			return 0;
		}
	}
	return 1;
}

// an error popup was closed (its data is the error); the host ends the round
void RaceNetworkManager::ErrorResultCallBack(void* data, int)
{
	RaceNetworkManager* const manager = ms_pSE_RTTI_SINGLETON;
	if (manager != 0)
	{
		const int error = static_cast<int>(reinterpret_cast<size_t>(data));
		manager->m_errors[error] = kErrorState_Handled;
		if (error == kError_LostConnection)
		{
			manager->ClearPendingErrors();
		}
	}
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0 && match->IsRunning() && match->IsHost())
	{
		match->EndRound();
	}
}

SeManagerBase* RaceNetworkManager::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

void RaceNetworkManager::NetMessageRecv(const SumoNet::NetMessage* message, const void* data)
{
	static_cast<RaceNetworkManager*>(const_cast<void*>(data))->OnRecvNetMessage(message);
}

void RaceNetworkManager::NetMessageSent(const SumoNet::NetMessage*, const void* data)
{
	++static_cast<RaceNetworkManager*>(const_cast<void*>(data))->m_messagesSent;
}

// the host counts the lobby countdown down (it is published in whole seconds)
void RaceNetworkManager::HandleLobbyCountDown(unsigned int elapsed)
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match == 0 || !match->IsRunning())
	{
		return;
	}
	SumoNet::NetMatchOptionsState* const options = match->GetOptionsState();
	if (static_cast<int>(options->GetCountDown()) < 0)
	{
		m_countdown = -1;
		return;
	}
	if (m_countdown == -1)
	{
		m_countdown = static_cast<int>(options->GetCountDown()) * 1000;
	}
	else if (m_countdown > 0)
	{
		m_countdown -= static_cast<int>(elapsed);
		if (m_countdown < 0)
		{
			m_countdown = 0;
		}
		options->SetCountDown(m_countdown / 1000);
	}
	if (m_countdown == 0 && LobbyCountDownTimeUp() != 0)
	{
		m_countdown = -1;
		options->SetCountDown(-1);
	}
}

// human players whose peer has gone are handed to the AI (and announced on every HUD); the AI
// racers are then shared out again
void RaceNetworkManager::CheckPeers()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match == 0 || !match->IsRunning())
	{
		return;
	}
	Racer* left[RaceHandler::kMaxRacers] = { 0 };
	unsigned int numLeft = 0;
	bool anyLeft = false;
	const SumoNet::NetMatchSetupState* const setup = match->GetSetupState();
	for (unsigned int player = 0; player <RaceHandler::kMaxRacers; ++player)
	{
		if (!setup->IsHumanPlayer(static_cast<int>(player), 0))
		{
			continue;
		}
		SumoNet::NetMatchPeer* const peer = match->GetPeer(setup->GetPlayerId(static_cast<int>(player), 0));
		if (peer != 0 && peer->GetStatus() == SumoNet::NetMatchPeer::kStatus_Playing)
		{
			continue;
		}
		if (peer == match->GetMyPeer())
		{
			continue;
		}
		Racer* const racer = RaceHandler::GetCar(static_cast<int>(player));
		if (racer == 0)
		{
			continue;
		}
		int& control = racer->m_control;
		if (control == EControlType_AI || control == EControlType_RemoteAI || RaceHandler::m_eRaceSituation < eRaceSituation_Racing)
		{
			continue;
		}
		m_collisionManager.OnOwnerDisconnected(static_cast<unsigned int>(racer->m_index + 1));
		anyLeft = true;
		RaceNetDebugPrintf("Warning: Racer %i left. Setting control type to AI.\n", racer->m_index);
		racer->SwitchToAIControl();
		control = EControlType_AI;
		left[numLeft++] = racer;
		for (unsigned int hud = 0; hud < RaceHandler::m_pWorld->m_pHUDManager->m_numInstances; ++hud)
		{
			HUD::MsgParam param;
			param.m_pRacer = racer;
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_NAME_TAGS_UPDATE_RACER, hud,
				&param, 1);
		}
	}
	if (anyLeft)
	{
		DistributeAIRacers();
		for (unsigned int i = 0; i < numLeft; ++i)
		{
			if (left[i] != 0)
			{
				left[i]->m_pendingEvents |= eRacerEvent_Respot;
			}
		}
	}
}

// asks the peer for its licence (the answer arrives in RecvLicenceCallback)
void RaceNetworkManager::RequestLicenceData(const SumoNet::NetId& peer)
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match == 0 || !match->IsInitialised())
	{
		return;
	}
	RaceNetDebugPrintf("Requesting licence data...\n");
	SumoNet::NetSizedOutPacket<256> packet;
	packet.WriteBool(true);
	match->ReliableSend(peer, packet, kLicenceChannel, kLicencePriority, 0, 0);
	m_licencePeer = peer;
	m_licenceReceived = false;
}

void RaceNetworkManager::OnLicenceRequest(const SumoNet::NetId& peer)
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match == 0 || !match->IsInitialised())
	{
		return;
	}
	RaceNetDebugPrintf("Licence request received... Sending data....\n");
	SumoNet::NetSizedOutPacket<256> packet;
	packet.WriteBool(false);
	packet.WriteBytes(reinterpret_cast<const unsigned char*>(FeGameDatabaseHelpers::GetLicenceInfo()), kLicenceSize);
	match->ReliableSend(peer, packet, kLicenceChannel, kLicencePriority, 0, 0);
}

// An error that is not known yet becomes pending, or is shown at once
void RaceNetworkManager::RegisterError(int error, bool immediate)
{
	if (m_errors[error] != kErrorState_None)
	{
		return;
	}
	if (immediate)
	{
		HandleError(error);
		return;
	}
	m_errors[error] = kErrorState_Pending;
	m_errorTimers[error] = 0.0f;
}

void RaceNetworkManager::ResetError(int error)
{
	m_errors[error] = kErrorState_None;
}

// The error's popup opens (unless the lost connection one is already up); a network error that
// ends the game does not count as a quit from matchmaking
void RaceNetworkManager::HandleError(int error)
{
	const int lostConnection = m_errors[kError_LostConnection];
	if (lostConnection != kErrorState_None && lostConnection != kErrorState_Pending)
	{
		return;
	}
	unsigned int text = 0;
	switch (error)
	{
	case kError_LostConnection:
		text = Hash("kDIALOG_NETWORK_LOST_CONNECTION_RETURNING");
		break;
	case kError_Lobby:
		text = Hash("kDIALOG_NETWORK_LOBBY_ERROR");
		break;
	case kError_Game:
		text = Hash("kDIALOG_NETWORK_GAME_ERROR");
		break;
	case kError_ParentalRestricted:
		text = Hash("kDIALOG_NETWORK_PARENTAL_RESTRICTED");
		break;
	case kError_NoHost:
		text = Hash("kDIALOG_NO_HOST");
		break;
	case kError_HostKicked:
		text = Hash("kDIALOG_HOST_KICKED");
		break;
	case kError_PeersLeft:
		text = Hash("kDIALOG_PEERS_LEFT");
		break;
	case kError_RaceState:
		text = Hash("kDIALOG_NETWORK_RACE_STATE");
		break;
	}
	::User* const user = GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetOrAddUser(cFrontEndManager::m_MasterPlayerDevice);
	if (user != 0 && user->GetMatchmakingPlayedFlag() != 0 && error != kError_LostConnection)
	{
		user->ClearMatchmakingPlayedFlags();
		g_ASNProfile->OnSave();
	}
	PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(text, ErrorResultCallBack, reinterpret_cast<void*>(static_cast<size_t>(error)), -1, 0, 0, -1, 0);
	m_errors[error] = kErrorState_Shown;
}

// An error pending for over a second is handled
void RaceNetworkManager::UpdatePendingErrors()
{
	// (called at a slower tick, 60 Hz: OnPostUpdate)
	const float frameTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime * static_cast<float>(SeTickRate::TicksPerBaseTick());
	for (unsigned int error = 0; error < kNumErrors; ++error)
	{
		if (m_errors[error] != kErrorState_Pending)
		{
			continue;
		}
		if (m_errorTimers[error] > 1.0f)
		{
			HandleError(error);
		}
		m_errorTimers[error] += frameTime;
	}
}

void RaceNetworkManager::Update_InGame(unsigned int)
{
	SumoNet::NetPlay* const play = m_pNetPlay;
	if (play != 0 && play->IsTurnRunning() != 0)
	{
		CheckPeers();
		UpdateRaceProgress();
	}
}

// The constructor.
RaceNetworkManager::RaceNetworkManager()
	: m_pReplay(0),
	m_pMessageFactory(0),
	m_pMessageManager(0),
	m_messagesSent(0),
	m_invitePads(0)
{
	SetUidName("RaceNetworkManager", 1);
	RaceNetPlay* const netPlay = new RaceNetPlay(5, 2, 7);
	m_pNetPlay = netPlay;
	netPlay->SetNetworkMethod(RaceNetPlay::kMethod_Linear);
	ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, 0);
	m_iPriority = 0xFFFFFF;
	for (unsigned int i = 0; i < kNumErrors; ++i)
	{
		m_errors[i] = kErrorState_None;
	}
}

void RaceNetworkManager::OnTrigger()
{
	if (GameManager::ms_pSE_RTTI_SINGLETON->m_hideNetwork != 0)
	{
		ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRenderDebug, 0);
	}
	else
	{
		ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRenderDebug);
	}
}

// in the lobby the local peer is ready while it is in the front end; once everybody is back the
// return and game ended requests are cleared; the host runs the countdown
void RaceNetworkManager::Update_InLobby(unsigned int elapsed)
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match == 0 || match->IsError(true))
	{
		return;
	}
	SumoNet::NetMatchPeer* const me = match->GetMyPeer();
	if (me == 0)  // not in the original: the test (made only further down)
	{
	}
	else if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->IsInFrontEnd() != 0)
	{
		if (!me->IsLobbyReady())
		{
			me->SetLobbyReady(true);
		}
	}
	else if (me->IsLobbyReady())
	{
		me->SetLobbyReady(false);
	}
	if (me != 0 && Network_IsLobbyReady())
	{
		if (me->IsLobbyReturnRequested())
		{
			me->SetLobbyReturnRequest(false);
		}
		if (me->IsGameEnded())
		{
			me->SetGameEnded(false);
		}
	}
	if (match->IsHost())
	{
		HandleLobbyCountDown(elapsed);
	}
}

// the message factory and the message manager (online through the match when there is one)
void RaceNetworkManager::CreateInGameNetManagers()
{
	RaceNetMessageFactory*& factory = m_pMessageFactory;
	if (factory == 0)
	{
		factory = new (MemAlloc(sizeof(RaceNetMessageFactory))) RaceNetMessageFactory();
	}
	SumoNet::NetMessageManager*& messages = m_pMessageManager;
	if (messages == 0)
	{
		SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
		if (match != 0 && match->IsInitialised())
		{
			messages = new (MemAlloc(sizeof(SumoNet::NetMessageManagerOnline))) SumoNet::NetMessageManagerOnline(kMaxMessages, factory,
				NetMessageRecv, this, kMessageChannel, match, m_pNetPlay, NetMessageSent, this);
		}
		else
		{
			messages = new (MemAlloc(sizeof(SumoNet::NetMessageManager))) SumoNet::NetMessageManager(kMaxMessages, factory,
				NetMessageRecv, this, NetMessageSent, this);
		}
	}
	m_messagesSent = 0;
	if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0)
	{
		m_collisionManager.Reset();
	}
}

// the licence channel: a request (true) or the licence itself
void RaceNetworkManager::RecvLicenceCallback(int, SumoNet::NetInPacket& packet, void* peer, void* data)
{
	RaceNetworkManager* const manager = static_cast<RaceNetworkManager*>(data);
	if (packet.ReadBool())
	{
		manager->OnLicenceRequest(static_cast<SumoNet::NetMatchPeer*>(peer)->GetId());
		return;
	}
	manager->OnReceivedLicence(packet, static_cast<SumoNet::NetMatchPeer*>(peer)->GetId());
}

// the players coming and going while a game is on, as ticker messages
void RaceNetworkManager_OnNotification(void*, SumoNet::sNotification* notification)
{
	if (!Network_IsGameStarted() || notification == 0)
	{
		return;
	}
	const char* name;
	switch (notification->m_type)
	{
	case SumoNet::eNetNotifications_Joined:
		name = "NET_TICKER_PLAYER_JOINED_LOBBY";
		break;
	case SumoNet::eNetNotifications_LeftPlaying:
		name = "NET_TICKER_PLAYER_LEFT_GAME";
		break;
	case SumoNet::eNetNotifications_Left:
		name = "NET_TICKER_PLAYER_LEFT_LOBBY";
		break;
	case SumoNet::eNetNotifications_ReturnedToLobby:
		name = "NET_TICKER_PLAYER_RETURNED_LOBBY";
		break;
	default:
		return;
	}
	const unsigned int hash = Hash(name);
	if (hash == 0)
	{
		return;
	}
	SceneManager* const scenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
	if (scenes == 0)
	{
		return;
	}
	const char* const text = scenes->GetTextString(Hash("NETWORKTEXT"), hash);
	if (text == 0)
	{
		return;
	}
	// 128: not in the original (64: an Italian text after a 31-byte name needs 65, which stopped the game)
	char message[128];
	sprintf_s(message, sizeof(message), "%s %s", notification->m_name, text);
	RaceHandler::m_TickerManager.AddMessage(SlStringT<char>(message), 5.0f, 0xFFFFFFFFu);
}

// the match was made: its licence channel and the notifications come here
void RaceNetworkManager_OnMatchInitialised(void* data)
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match == 0)
	{
		return;
	}
	const SumoNet::NetPacketManager::DeliveryType delivery = SumoNet::NetPacketManager::DeliveryType_Reliable;
	if (!match->IsChannelInitialised(delivery, kLicenceChannel, true, false))
	{
		match->InitChannel(delivery, kLicenceChannel, true, false);
	}
	match->RegisterCallback(delivery, kLicenceChannel, &RaceNetworkManager::RecvLicenceCallback, data);
	match->GetNotifications()->RegisterCallback(&RaceNetworkManager_OnNotification, 0);
}

void RaceNetworkManager::CheckError_Lobby()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match == 0)
	{
		return;
	}
	if (match->IsLan() == 0)
	{
		for (int i = 0; i < match->GetLocals()->GetNumLocals(); ++i)
		{
			const unsigned int pad = static_cast<unsigned int>(match->GetLocals()->GetPadIndex(i));
			if (SumoPlatform::GetInstance()->m_userManager.GetUser(pad)->IsOnline() == 0)
			{
				// the lost connection popup (shown at once, not through the pending errors)
				if (m_errors[kError_LostConnection] == kErrorState_None)
				{
					const unsigned int text = Hash("kDIALOG_NETWORK_LOST_CONNECTION_RETURNING");
					::User* const user = GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetOrAddUser(cFrontEndManager::m_MasterPlayerDevice);
					if (user != 0)
					{
						user->GetMatchmakingPlayedFlag();   // read and discarded
					}
					PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(text, RaceNetworkManager::ErrorResultCallBack, 0, -1, 0, 0, -1, 0);
					m_errors[kError_LostConnection] = kErrorState_Shown;
				}
				return;
			}
		}
	}
	if (!match->IsError(false))
	{
		// the online game mode in the race: every error clear means the race state went wrong
		if (static_cast<unsigned int>(RaceHandler::m_eRaceSituation - 1) > 3)
		{
			return;
		}
		if (GameManager::ms_pSE_RTTI_SINGLETON->m_state != GameManager::kState_Racing)
		{
			return;
		}
		for (int i = 0; i < kNumErrors; ++i)
		{
			const int state = m_errors[i];
			if (state != kErrorState_None && state != kErrorState_Pending)
			{
				return;
			}
		}
		RegisterError(kError_RaceState, false);
		return;
	}
	if (match->GetErrorCode() == kMatchError_Kicked)
	{
		RegisterError(kError_HostKicked, false);
		return;
	}
	if (match->IsRunning())
	{
		SumoNet::NetMatchPeer* const host = match->GetHostPeer();
		if (host == 0 || match->GetHostPeer()->GetStatus() == SumoNet::NetMatchPeer::kStatus_Kicked)
		{
			RegisterError(kError_NoHost, false);
			return;
		}
	}
	if (match->GetErrorCode() == kMatchError_Parental)
	{
		RegisterError(kError_ParentalRestricted, false);
	}
	else
	{
		RegisterError(kError_Lobby, false);
	}
}

void RaceNetworkManager::CheckError_Game()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match == 0)
	{
		return;
	}
	if (match->IsLan() == 0)
	{
		for (int i = 0; i < match->GetLocals()->GetNumLocals(); ++i)
		{
			const unsigned int pad = static_cast<unsigned int>(match->GetLocals()->GetPadIndex(i));
			if (SumoPlatform::GetInstance()->m_userManager.GetUser(pad)->IsOnline() == 0)
			{
				// the lost connection popup (shown at once, not through the pending errors)
				if (m_errors[kError_LostConnection] == kErrorState_None)
				{
					const unsigned int text = Hash("kDIALOG_NETWORK_LOST_CONNECTION_RETURNING");
					::User* const user = GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetOrAddUser(cFrontEndManager::m_MasterPlayerDevice);
					if (user != 0)
					{
						user->GetMatchmakingPlayedFlag();   // read and discarded
					}
					PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(text, RaceNetworkManager::ErrorResultCallBack, 0, -1, 0, 0, -1, 0);
					m_errors[kError_LostConnection] = kErrorState_Shown;
				}
				return;
			}
		}
	}
	if (match->IsError(true))
	{
		if (match->GetErrorCode() == kMatchError_Kicked)
		{
			RegisterError(kError_HostKicked, false);
		}
		else if (match->GetHostPeer() != 0 && match->GetHostPeer()->GetStatus() != SumoNet::NetMatchPeer::kStatus_Kicked)
		{
			RegisterError(kError_Game, false);
		}
		else
		{
			RegisterError(kError_NoHost, false);
		}
		return;
	}
	// the host alone in the game
	if (match->IsRunning() && match->IsHost() && !match->GetMyPeer()->IsLobbyReturnRequested() &&
		Network_GetNumPlayingPeers() <= 1)
	{
		RegisterError(kError_PeersLeft, false);
	}
}

void RaceNetworkManager::ForceCheckError_Lobby()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0 && match->IsInitialised())
	{
		CheckError_Lobby();
	}
}

int RaceNetworkManager::Init()
{
	SumoNet::g_NetManager.Initialise(1);
	SumoNet::g_NetManager.CreateMatchSearch();
	m_lastTick = GetTickCount();
	m_messagesSent = 0;
	m_countdown = -1;
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0)
	{
		match->RegisterInitialisedCallback(&RaceNetworkManager_OnMatchInitialised, this);
	}
	return 1;
}

// the elapsed real time drives the message manager (scaled by the clock), the net manager and
// the replay; then the lobby or the game is checked, an error that is handled quits the game,
// and invites, timeouts and pending errors are looked after
void RaceNetworkManager::OnPostUpdate()
{
	// Not in the original: the network's update needs a slower tick (60 Hz), as the peers, which may run the original,
	// are sent its messages once an update
	if (!SeTickRate::IsBaseTick())
	{
		return;
	}
	const unsigned int elapsed = GetTickCount() - m_lastTick;
	SumoNet::NetMessageManager* const messages = m_pMessageManager;
	if (messages != 0)
	{
		unsigned int scaled = static_cast<unsigned int>(static_cast<float>(elapsed) * SeClockManager::ms_pSE_RTTI_SINGLETON->m_timeScale);
		if (elapsed != 0 && scaled < 1)
		{
			scaled = 1;
		}
		messages->Update(scaled);
	}
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	SumoNet::g_NetManager.Update();
	RaceNetReplay* const replay = m_pReplay;
	if (replay != 0)
	{
		replay->Update(elapsed);
	}
	if (match != 0 && match->IsInitialised())
	{
		if (match->GetOptionsState()->GetRoundState() <SumoNet::NetMatchOptionsState::RoundState_Started)
		{
			CheckError_Lobby();
			if (match->IsRunning())
			{
				Update_InLobby(elapsed);
			}
		}
		else
		{
			if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->IsInFrontEnd() != 0)
			{
				CheckError_Lobby();
			}
			if (static_cast<unsigned int>(RaceHandler::m_eRaceSituation - 1) <= 4)
			{
				CheckError_Game();
			}
			Update_InGame(elapsed);
			VerifyRound();
		}
		if (static_cast<unsigned int>(RaceHandler::m_eRaceSituation - 1) <= 4 && IsNetworkError(true) != 0 && AreErrorsHandled(true) != 0)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->QuitGame();
			if (IsNetworkError(kError_PeersLeft) != 0)
			{
				ResetError(kError_PeersLeft);
			}
			if (IsNetworkError(kError_RaceState) != 0)
			{
				ResetError(kError_RaceState);
			}
		}
	}
	HandleInvites();
	CheckLenientTimeouts();
	UpdatePendingErrors();
	m_lastTick = GetTickCount();
}

// The network objects go, the factory and the message manager freed apart (their MemAlloc blocks),
// and the session is cleared.
RaceNetworkManager::~RaceNetworkManager()
{
	delete m_pNetPlay;
	delete m_pReplay;
	if (m_pMessageFactory != 0)
	{
		m_pMessageFactory->~RaceNetMessageFactory();
		MemFree(m_pMessageFactory);
	}
	if (m_pMessageManager != 0)
	{
		m_pMessageManager->~NetMessageManager();
		MemFree(m_pMessageManager);
	}
	SumoNet::g_NetManager.ClearSession();
}
