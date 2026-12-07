#include "cMatchMakingMenu.h"
#include "cNetwork.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cButtonBar.h"
#include "cASNProfile.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/Frontend/cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/PartyManager.h"

#include "Libraries/SumoNet/SumoNet/NetMatchOptionsState.h"
#include <vector>
#include "cLobby.h"
#include "cPartyPlayChooseNetType.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "Libraries/Race/Source/RacingGame/eFrontEndMode.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// Identifiers that are not from the matched symbols are descriptive guesses: m_unknown0, m_searchShown,
// m_networkState, m_gameMode, NetGameType, cMatchMakingMenu::m_uiSelectedPos, m_invited,
// m_joinAttempt, m_joinStep, the match sizes, the parameter names.
// The online state machine of the front end (any network error goes to 0xD):
// 0  the searching scene goes;
// 1  with pads to play: matchmaking (mode 5) or party play (mode 6) options; a party game not from an
// invite shows the searching scene and creates a game (2), otherwise a search starts (4);
// 2  a game is created: matchmaking picks a random event of the selected list (its track is remembered),
// party play takes the lobby's event; then 3 waits to be in it;
// 4  the searching scene shows until the search ends; the matches found are sorted (5);
// 5  the first three matches found are tried in turn (8 waits for each); with none left an invite ends
// (full: 7; errors handled: 6), a search creates its own game (2);
// 3/8 once in the match: this machine's stickers and matchmaking stats and its characters go out and the
// sync starts (9);
// 6, 7, 9, 10, 0xD  the searching scene goes.

unsigned int cNetwork::m_uSelectedTrack;                                    // 0x00BDEF9C  only ever cleared

// set when the state machine starts over (the searching scene killed), cleared by the next search
bool g_cNetwork_searchRestarted = true;                                       // 0x00BA4268

bool cNetwork::GetIsPartyPlayMode()
{
	if (m_gameMode == NetGameType_PartyPlay)
	{
		return true;
	}
	return false;
}

// Maps the row selected in the matchmaking menu to the value its caller stores in m_gameMode.
int MatchMakingSelectionToGameMode()
{
	switch (cMatchMakingMenu::m_uiSelectedPos)
	{
	case 0:
		return NetGameType_Race;
	case 1:
		return NetGameType_Battle;
	case 2:
		return NetGameType_LuckyDip;
	default:
		return 0;
	}
}

// the state cleared (the original's Clear; the selected track is a static)
void cNetwork::Clear()
{
	m_unknown0 = false;
	m_unknown4C = 0;
	m_searchShown = false;
	m_networkState = kNetworkState_Idle;
	m_unknown20 = 0;
	m_unknown24 = 0;
	m_unknown28 = 0;
	m_unknown2C = 0;
	m_unknown30 = 0;
	m_unknown34 = 0;
	m_unknown38 = 0;
	m_unknown3C = 0;
	m_unknown40 = 0;
	m_unknown44 = 0;
	m_uSelectedTrack = 0;
}

void cNetwork::Reset(bool fullReset)
{
	Clear();
	Network_Reset(fullReset);
}

// made by the front end manager
cNetwork::cNetwork()
{
	m_invited = false;
	Clear();
}

void cNetwork::Update()
{
	const bool lan = cPartyPlayChooseNetType::m_bIsLAN;
	if (Network_IsError())
	{
		m_networkState = kNetworkState_Error;
	}
	switch (m_networkState)
	{
	case kNetworkState_Idle:
		m_searchShown = false;
		ToolSceneManager()->KillScene(Hash("LOBBY_SEARCHING"));
		g_cNetwork_searchRestarted = true;
		break;
	case kNetworkState_Start:
	{
		if (Network_GetPadMask(lan) == 0)
		{
			break;
		}
		m_invited = Network_IsMatchInvite();
		if (m_invited)
		{
			Network_ClearResetEvent();
		}
		g_cNetwork_searchRestarted = false;
		const int mode = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode;
		SumoNet::NetMatchOptionsState options;
		if (mode == eFrontEndMode_PartyPlay)
		{
			options.SetParty(true);
			options.SetMatchMode(NetGameType_PartyPlay);
			if (!m_invited)
			{
				if (GetSceneManager()->IsSceneCreated(Hash("LOBBY_SEARCHING")) == 0)
				{
					GetSceneManager()->CreateScene(Hash("LOBBY_SEARCHING"), true, 0);
				}
				GetSceneManager()->ShowObject(Hash("LOBBY_SEARCHING\\LOBBY_SEARCHING_BUTTONTEXT"), true);
				GetSceneManager()->PlayObjectAnimByHash(Hash("LOBBY_SEARCHING\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
				GetSceneManager()->PlayObjectAnimByHash(Hash("LOBBY_SEARCHING\\SEARCHING_GROUP"), Hash("LOOP_START"), Hash("LOOP_START"), Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
				GetSceneManager()->PlayObjectAnimByHash(Hash("LOBBY_SEARCHING\\INFO_SWEEP"), Hash("LOOP_START"), Hash("LOOP_START"), Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
				GetSceneManager()->ChangeTextObjectString(Hash("LOBBY_SEARCHING\\SEARCHING_TEXT"), Hash("LOBBY_CREATING_GAME"), Hash("MENUSCENE"));
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->RemapTextObjButtons(Hash("LOBBY_SEARCHING\\LOBBY_SEARCHING_BUTTONTEXT"), 0, 0, 0, false);
				m_networkState = kNetworkState_CreateGame;
				break;
			}
		}
		else if (mode == eFrontEndMode_Online)
		{
			options.SetParty(false);
			options.SetMatchMode(MatchMakingSelectionToGameMode());
		}
		Network_StartGameSearch(lan, static_cast<unsigned char>(Network_GetPadMask(lan)), options, m_invited);
		m_networkState = kNetworkState_Searching;
		break;
	}
	case kNetworkState_CreateGame:
		RaceNetDebugPrintf("Creating game...\n");
		m_playerMax = 10;
		m_comMax = 10;
		m_privateMax = 0;
		m_gameMode = 0;
		m_subMode = 0;
		switch (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode)
		{
		case eFrontEndMode_Online:
		{
			m_gameMode = MatchMakingSelectionToGameMode();
			const ::std::vector<PPEventInfo*> events = FeGameDatabaseHelpers::GetAllMatchMakingEvents(cMatchMakingMenu::m_uiSelectedPos);
			unsigned int count = events.size();
			switch (cMatchMakingMenu::m_uiSelectedPos)
			{
			case 0:
				count = GameDatabase::m_uNumOPSingleRaceEventsNonMirrored;
				break;
			case 2:
				count = GameDatabase::m_uNumOPLuckySingleRaceNonMirrored;
				break;
			}
			unsigned int random = RandGame.genrand_u32();
			m_subMode = random % count;
			g_LobbyRecentTracks[0] = events[m_subMode]->m_track;
			m_comMax = 0;
			break;
		}
		case eFrontEndMode_PartyPlay:
			m_gameMode = NetGameType_PartyPlay;
			m_privateMax = lan ? 0 : 10;
			m_subMode = FeGameDatabaseHelpers::GetPartyPlayEventIndex(cLobby::m_PartyPlayEvent);
			break;
		}
		Network_CreateGame(lan, static_cast<unsigned char>(Network_GetPadMask(lan)), GameDatabase::GetTrackIndex("panzerdragoon"), m_gameMode, m_subMode,
			m_playerMax, m_privateMax, m_comMax, 0, g_ASNProfile->m_difficulty);
		m_networkState = kNetworkState_Creating;
		break;
	case kNetworkState_Creating:
		if (Network_IsJoinedGame())
		{
			m_joinStep = 0;
			m_networkState = kNetworkState_Joined;
			const unsigned int index = Network_GetMatchmakingGameIndex();
			Network_SetLocalStickers(static_cast<unsigned int>(PartyManager::GetMasterMember()), g_ASNProfile->m_stickers[0], g_ASNProfile->m_stickers[1], g_ASNProfile->m_stickers[2]);
			for (unsigned int i = 0; i <PartyManager::CountMemberNum(); ++i)
			{
				if (PartyManager::GetPadIndexByCount(i) != cFrontEndManager::m_MasterPlayerDevice)
				{
					Network_SetLocalStickers(PartyManager::GetPadIndexByCount(i), 200, 200, 200);
				}
			}
			const int* const stats = g_ASNProfile->m_matchmakingStats[index];
			Network_SetLocalRankStats(static_cast<unsigned int>(PartyManager::GetMasterMember()), stats[::cASNProfile::kOnlineStats_Rating], stats[::cASNProfile::kOnlineStats_Rank], stats[::cASNProfile::kOnlineStats_Games],
				stats[::cASNProfile::kOnlineStats_Wins], stats[::cASNProfile::kOnlineStats_TopThree]);
			Network_SetUnlockedCharacters();
		}
		break;
	case kNetworkState_Searching:
		if (!m_searchShown)
		{
			if (GetSceneManager()->IsSceneCreated(Hash("LOBBY_SEARCHING")) == 0)
			{
				GetSceneManager()->CreateScene(Hash("LOBBY_SEARCHING"), true, 0);
			}
			GetSceneManager()->ShowObject(Hash("LOBBY_SEARCHING\\LOBBY_SEARCHING_BUTTONTEXT"), true);
			GetSceneManager()->PlayObjectAnimByHash(Hash("LOBBY_SEARCHING\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
			GetSceneManager()->PlayObjectAnimByHash(Hash("LOBBY_SEARCHING\\SEARCHING_GROUP"), Hash("LOOP_START"), Hash("LOOP_START"), Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
			GetSceneManager()->PlayObjectAnimByHash(Hash("LOBBY_SEARCHING\\INFO_SWEEP"), Hash("LOOP_START"), Hash("LOOP_START"), Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->RemapTextObjButtons(Hash("LOBBY_SEARCHING\\LOBBY_SEARCHING_BUTTONTEXT"), 0, 0, 0, false);
			if (!m_invited)
			{
				if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_Online || lan)
				{
					GetSceneManager()->ChangeTextObjectString(Hash("LOBBY_SEARCHING\\SEARCHING_TEXT"), Hash("SEARCHING_FOR_GAMES"));
				}
				else
				{
					GetSceneManager()->ChangeTextObjectString(Hash("LOBBY_SEARCHING\\SEARCHING_TEXT"), Hash("LOBBY_CREATING_GAME"), Hash("MENUSCENE"));
				}
			}
			else
			{
				GetSceneManager()->HideObject(Hash("LOBBY_SEARCHING\\LOBBY_SEARCHING_BUTTONTEXT"), true);
				GetSceneManager()->ChangeTextObjectString(Hash("LOBBY_SEARCHING\\SEARCHING_TEXT"), Hash("SEARCHING_FOR_GAMES"));
			}
			m_searchShown = true;
		}
		if (Network_IsNotSearching())
		{
			Network_SortMatchesFound();
			m_searchShown = false;
			m_joinAttempt = 0;
			m_networkState = kNetworkState_TryJoin;
		}
		break;
	case kNetworkState_TryJoin:
	{
		const unsigned int found = static_cast<unsigned int>(Network_GetFoundNum());
		RaceNetDebugPrintf("Got %d search results...\n", found);
		const unsigned int tries = found <= 3 ? found : 3;
		if (found != 0 && m_joinAttempt < static_cast<int>(tries))
		{
			RaceNetDebugPrintf("Attempting to join match %d...\n", m_joinAttempt);
			Network_JoinSearchResultGame(lan, m_joinAttempt, static_cast<unsigned char>(Network_GetPadMask(lan)), m_invited);
			m_networkState = kNetworkState_Joining;
			break;
		}
		if (m_invited)
		{
			if (Network_IsMatchFullError())
			{
				m_networkState = kNetworkState_MatchFull;
			}
			else if (Network_AreErrorsHandled())
			{
				m_networkState = kNetworkState_NotFound;
			}
			break;
		}
		m_networkState = kNetworkState_CreateGame;
		break;
	}
	case kNetworkState_NotFound:
	case kNetworkState_MatchFull:
	case kNetworkState_Joined:
	case kNetworkState_Failed:
	case kNetworkState_Error:
		ToolSceneManager()->KillScene(Hash("LOBBY_SEARCHING"));
		break;
	case kNetworkState_Joining:
		if (!Network_IsJoinedGame())
		{
			if (Network_IsMatchIdle())
			{
				RaceNetDebugPrintf("Match join failed!\n");
				++m_joinAttempt;
				m_networkState = kNetworkState_TryJoin;
			}
		}
		else
		{
			RaceNetDebugPrintf("Match joined!\n");
			m_joinStep = 0;
			m_networkState = kNetworkState_Joined;
			m_gameMode = Network_GetGameType();
			const unsigned int index = Network_GetMatchmakingGameIndex();
			Network_SetLocalStickers(static_cast<unsigned int>(PartyManager::GetMasterMember()), g_ASNProfile->m_stickers[0], g_ASNProfile->m_stickers[1], g_ASNProfile->m_stickers[2]);
			for (unsigned int i = 0; i <PartyManager::CountMemberNum(); ++i)
			{
				if (PartyManager::GetPadIndexByCount(i) != cFrontEndManager::m_MasterPlayerDevice)
				{
					Network_SetLocalStickers(PartyManager::GetPadIndexByCount(i), 200, 200, 200);
				}
			}
			const int* const stats = g_ASNProfile->m_matchmakingStats[index];
			Network_SetLocalRankStats(static_cast<unsigned int>(PartyManager::GetMasterMember()), stats[::cASNProfile::kOnlineStats_Rating], stats[::cASNProfile::kOnlineStats_Rank], stats[::cASNProfile::kOnlineStats_Games],
				stats[::cASNProfile::kOnlineStats_Wins], stats[::cASNProfile::kOnlineStats_TopThree]);
			Network_SetUnlockedCharacters();
		}
		break;
	}
}

void cNetwork::SetNetworkState(int state)
{
	m_networkState = state;
}

// (an empty destructor)
cNetwork::~cNetwork()
{
}
