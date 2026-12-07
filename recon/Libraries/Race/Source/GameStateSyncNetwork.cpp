// The state that holds the race at the start line until every machine is ready. OnEnter starts a network "turn"
// of 5000 and puts a "waiting for players" message on every racer's HUD; OnUpdate waits until the turn is running
// (or the network failed), distributes the AI racers, asks each racer's HUD whether it is ready (message 0x7E fills
// in a value) and, once all are, goes on to state 8. Without a network game it goes straight to state 6.
// m_bWaitingShown (m_bWaitingShown) is set when the waiting message was shown; m_bAwaitingReady (m_bAwaitingReady)
// is set once the turn has started; m_uReady (m_uReady) receives the answer of the readiness message.
// Identifiers that are not from the matched symbols are descriptive guesses: the g_* stand-in declarations, the
// kMsg_* ids (the names of the HUD messages are not known), kStateID_*, kRacer_*, the three member names (m_uReady,
// m_bAwaitingReady, m_bWaitingShown; named in w31.overrides.csv) and all locals. The racer's state word and id
// and the clock manager's word are read raw.
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "GameState_SyncNetwork.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "RaceNetworkManager.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "World.h"
#include "HUDManager.h"
#include "Libraries/Race/Source/RacingGame/HudMsgParam.h"
#include "Libraries/SumoNet/SumoNet/NetPlay.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const int kTurnLength = 5000;

	const unsigned int kHudElements_All = 0xFFFFFFFF;
	const unsigned int kHudElements_ShowOnly = 0xFFFF7FFF;      // what is hidden while waiting
}

GameState_SyncNetwork::GameState_SyncNetwork()
{
}

void GameState_SyncNetwork::OnExit()
{
	if (static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsSceneCreated(Hash("INLINE3_TRACK_INTRO")))
	{
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->KillScene(Hash("INLINE3_TRACK_INTRO"));
	}
}

void GameState_SyncNetwork::OnEnter()
{
	const bool network = Network_IsNetworkGame();

	m_bWaitingShown = 0;
	m_uReady = 0;
	m_bAwaitingReady = 0;
	SeClockManager::ms_pSE_RTTI_SINGLETON->m_noSync = !network;

	if (!Network_IsNetworkGame())
	{
		Goto(StateID_ShowInstructions);
		return;
	}

	if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON == 0)
	{
		return;
	}

	SumoNet::NetPlay* const netPlay = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pNetPlay;
	if (netPlay != 0)
	{
		netPlay->StartTurn(kTurnLength);
	}

	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0 && racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI
			&& racer->m_control != EControlType_Remote)
		{
			const HUD::MsgParam waiting[2] = { HUD::MsgParam(static_cast<int>(Hash("WAITING_FOR_PLAYERS"))), HUD::MsgParam(-1.0f) };
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_CENTRAL_TEXT_SET, racer->m_view, waiting, 2);
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_CENTRAL_TEXT_SHOW, racer->m_view, 0, 0);
			m_bWaitingShown = 1;
		}
	}

	if (m_bWaitingShown != 0)
	{
		RaceHandler::m_pWorld->m_pHUDManager->ShowHud();
		RaceHandler::m_pWorld->m_pHUDManager->HideHudElements(kHudElements_ShowOnly);
	}
}

void GameState_SyncNetwork::OnUpdate()
{
	RaceNetworkManager* const network = RaceNetworkManager::ms_pSE_RTTI_SINGLETON;
	if (network == 0)
	{
		return;
	}

	SumoNet::NetPlay* const netPlay = network->m_pNetPlay;
	if (!((netPlay != 0 && netPlay->IsTurnRunning() != 0) || Network_IsError()))
	{
		return;
	}

	network->DistributeAIRacers();

	if (m_bWaitingShown == 1)
	{
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			Racer* const racer = RaceHandler::GetCar(i);
			if (racer != 0 && racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI
				&& racer->m_control != EControlType_Remote)
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_CENTRAL_TEXT_HIDE, racer->m_view, 0, 0);
			}
		}
		m_bWaitingShown = 0;
		m_bAwaitingReady = 1;
	}

	bool allReady = true;
	if (m_bAwaitingReady == 0)
	{
		Goto(StateID_ShowCountdown);
	}
	else
	{
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			Racer* const racer = RaceHandler::GetCar(i);
			if (racer != 0 && racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI
				&& racer->m_control != EControlType_Remote)
			{
				// the HUD writes its answer through the pointer it is given
				HUD::MsgParam answer(reinterpret_cast<int*>(&m_uReady));
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_CENTRAL_TEXT_IS_FINISHED, racer->m_view, &answer, 1);
				if (*answer.m_pInt == 0)
				{
					allReady = false;
				}
			}
		}
		if (!allReady)
		{
			return;
		}
	}

	m_bAwaitingReady = 0;
	RaceHandler::m_pWorld->m_pHUDManager->ShowHudElements(kHudElements_All);
	RaceHandler::m_pWorld->m_pHUDManager->HideHud();

	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0 && racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI
			&& racer->m_control != EControlType_Remote)
		{
			const HUD::MsgParam cleared[2] = { HUD::MsgParam(0), HUD::MsgParam(-1.0f) };
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_CENTRAL_TEXT_SET, racer->m_view, cleared, 2);
		}
	}
}
