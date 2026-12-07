#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "GameDatabase.h"
#include "PartyManager.h"
#include "RaceNetPlay.h"
#include "RaceNetworkManager.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "SlInput/Common/SlInput.h"
#include "SlInput/Common/SlInputDevice.h"
#include "Libraries/Race/Source/Frontend/cASNProfile.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include "SuMTRand.h"
#include "Libraries/SumoNet/SumoNet/SumoNetCharacter.h"
#include "Libraries/SumoNet/SumoNet/NetEvents.h"
#include "Libraries/SumoNet/SumoNet/NetId.h"
#include "Libraries/SumoNet/SumoNet/NetLocals.h"
#include "Libraries/SumoNet/SumoNet/NetManager.h"
#include "Libraries/SumoNet/SumoNet/NetMatch.h"
#include "Libraries/SumoNet/SumoNet/NetMatchOptionsState.h"
#include "Libraries/SumoNet/SumoNet/NetMatchPeer.h"
#include "Libraries/SumoNet/SumoNet/NetMatchPlayer.h"
#include "Libraries/SumoNet/SumoNet/NetMatchSetupState.h"
#include "Libraries/SumoNet/SumoNet/SumoNetNotifications.h"
#include "Libraries/SumoNet/SumoNet/NetPlay.h"
#include "Libraries/SumoNet/SumoNet/SumoNetTime.h"
#include <vector>
#include "SeCore/Common/SeApp.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "SumoNetMatchSearch.h"
#include "Libraries/SumoNet/SumoNet/SumoNetMatchId.h"
#include "RankedMatchSort.h"
#include "Libraries/SumoNet/SumoNet/SumoNetVoiceManager.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/GameStatePostResultsOnline.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The front end's view of the online match: thin wrappers over SumoNet's NetMatch (the
// g_NetManager's current match) that answer "nothing" while there is no match or it is in an
// error state.
// The function names come from the matched symbol list (same order of functions, same behaviour).
// NetManager::GetMatch and NetMatch's error code getter are read directly here.
// ENetGameType is only forward declared (as a class) in the generated headers, so the game type
// is passed as unsigned int.

namespace
{
	const int kError_MatchFull = 1;
	const unsigned int kNoTrack = 0xFFFFFFFF;

	const unsigned int kNumOptions = 3;
	const unsigned int kNotFound = 0xFFFFFFFF;

// players, characters, votes and the lobby

	// kept: the match when there is one and it is not in an error state. No copy on either platform (in line
	// everywhere), but a site that tests the error again calls IsError twice on both, the second test of a
	// function that already made it (Network_GetVote). SumoNet::NetManager::GetMatch
	// is out of line, the same code as other getters.
	SumoNet::NetMatch* GetUsableMatch()
	{
		SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
		if (match == 0 || match->IsError(true))
		{
			return 0;
		}
		return match;
	}
}

void Network_Reset(bool full)
{
	RaceNetworkManager::ms_pSE_RTTI_SINGLETON->OnNetworkReset();
	SumoNet::g_NetManager.SoftReset(full);
}

void Network_Init()
{
	SumoNet::ResetNetTime();
	RaceNetworkManager::ms_pSE_RTTI_SINGLETON->OnNetworkInit();
}

// The pads in the mask (bit n for pad n; on LAN pad 0 always, the locals added as guests) are
// added to the locals.
void Network_AddLocals(SumoNet::NetLocals& locals, unsigned char mask, bool lan)
{
	unsigned char bit = 1;
	for (unsigned int pad = 0; pad < 4; ++pad)
	{
		if ((lan && pad == 0) || (mask & bit) != 0)
		{
			locals.Add(pad, lan);
		}
		bit = static_cast<unsigned char>(bit << 1 | bit >> 7);
	}
}

bool Network_IsJoinedGame()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0 && match->IsRunning())
	{
		return true;
	}
	return false;
}

bool Network_IsNetworkGame()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0 && match->IsInitialised())
	{
		return true;
	}
	return false;
}

bool Network_IsError()
{
	return RaceNetworkManager::ms_pSE_RTTI_SINGLETON->IsNetworkError(false) == 1;
}

bool Network_AreErrorsHandled()
{
	return RaceNetworkManager::ms_pSE_RTTI_SINGLETON->AreErrorsHandled(false) == 1;
}

bool Network_IsMatchFullError()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match == 0 || !match->IsError(true))
	{
		return false;
	}
	return match->m_errorCode == kError_MatchFull;
}

void Network_SetPlaylistIndex(unsigned int index)
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		match->GetOptionsState()->SetSubMatchMode(index);
	}
}

unsigned int Network_GetPlaylistIndex()
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		return match->GetOptionsState()->GetSubMatchMode();
	}
	return 0;
}

void Network_SetGameTrack(unsigned int track)
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		match->GetOptionsState()->SetLevelId(track);
	}
}

unsigned int Network_GetGameTrack()
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		return match->GetOptionsState()->GetLevelId();
	}
	return kNoTrack;
}

void Network_SetGameVoteOptions(unsigned int option0, unsigned int option1, unsigned int option2)
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		match->GetOptionsState()->SetLevelOptions(option0, option1, option2);
	}
}

unsigned int Network_GetGameVoteOption(unsigned int index)
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		return match->GetOptionsState()->GetLevelOption(index);
	}
	return 0;
}

unsigned int Network_GetGameType()
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		return match->GetOptionsState()->GetMatchMode();
	}
	return NetGameType_None;
}

// the matchmaking list of the match's game type: 0 race (0xD), 1 battle (0xE), 2 lucky dip (0xF)
unsigned int Network_GetMatchmakingGameIndex()
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	const unsigned int type = match != 0 ? match->GetOptionsState()->GetMatchMode() : NetGameType_None;
	unsigned int index = ::cASNProfile::kMatchmaking_Race;
	switch (type)
	{
	case NetGameType_Race:
		return ::cASNProfile::kMatchmaking_Race;
	case NetGameType_Battle:
		return ::cASNProfile::kMatchmaking_Battle;
	case NetGameType_LuckyDip:
		return ::cASNProfile::kMatchmaking_LuckyDip;
	}
	return index;
}

void Network_SetDifficulty(unsigned int difficulty)
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		match->GetOptionsState()->SetDifficulty(difficulty);
	}
}

unsigned int Network_GetDifficulty()
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		return match->GetOptionsState()->GetDifficulty();
	}
	return 0;
}

void Network_GetOptions(unsigned int& playerMax, unsigned int& privateMax, unsigned int& track, unsigned int& gameType,
	unsigned int& comMax, unsigned int& numRounds, unsigned int& round, unsigned int& difficulty)
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match == 0)
	{
		return;
	}
	SumoNet::NetMatchOptionsState* const options = match->GetOptionsState();
	playerMax = options->GetPlayerMax();
	privateMax = options->GetPrivateMax();
	track = options->GetLevelId();
	gameType = options->GetMatchMode();
	comMax = options->GetComMax();
	numRounds = options->GetNumRounds();
	round = options->GetRoundNum();
	difficulty = options->GetDifficulty();
}

// The locals of the pads asked for look for the lobby of an invite, or for a match by the options;
// "netnofilters" looks for any match.
void Network_StartGameSearch(bool lan, unsigned char mask, const SumoNet::NetMatchOptionsState& options, bool invited)
{
	enum
	{
		kFilter_Clear = 0xFFF80001,
		kFilter_Any = 1,
		kFilter_Options = 0x100,
		kFilter_CountClear = 0xFFFC0700,
		kFilter_Count = 0x400
	};
	SumoNet::NetMatchFilters filters;
	SumoNet::NetLocals locals;
	Network_AddLocals(locals, mask, lan);
	SumoNet::NetMatchSearch* const search = SumoNet::g_NetManager.GetMatchSearch();
	if (search != 0)
	{
		if (invited)
		{
			const SumoNet::NetEvents* const events = SumoNet::g_NetManager.GetEvents();
			if (events != 0)
			{
				search->Reset();
				search->Search(events->m_inviteMatchId, locals);
			}
		}
		else
		{
			filters.m_bits = (filters.m_bits & kFilter_Clear) | kFilter_Any;
			if (SeApp::ms_pSingleton->FindCommandLineArg("netnofilters") == 0)
			{
				filters.m_bits |= kFilter_Options;
				filters.m_bits = (filters.m_bits & kFilter_CountClear) | locals.m_count | kFilter_Count;
			}
			search->Reset();
			search->Search(filters, options, locals, SumoNet::g_NetManager.GetMatchesBlocked(), lan);
		}
	}
	SumoPlatform::GetInstance();
}

// The match search: done when there is no search or it is not searching; the matches found
// sorted by the ranked weighting; their number; and the match idle (none busy or running).

bool Network_IsNotSearching()
{
	const SumoNet::NetMatchSearch* const search = SumoNet::g_NetManager.GetMatchSearch();
	if (search == 0 || !search->IsSearching())
	{
		return true;
	}
	return false;
}

void Network_SortMatchesFound()
{
	SumoNet::NetMatchSearch* const search = SumoNet::g_NetManager.GetMatchSearch();
	if (search != 0 && !search->IsSearching())
	{
		search->WeightedSort(&RankedMatchSort::PerformWeighting);
	}
}

int Network_GetFoundNum()
{
	const SumoNet::NetMatchSearch* const search = SumoNet::g_NetManager.GetMatchSearch();
	return search != 0 ? search->GetFoundNum() : 0;
}

bool Network_IsMatchIdle()
{
	const SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0 && !match->IsBusy() && !match->IsRunning())
	{
		return true;
	}
	return false;
}

// the peers in the round (only the playing ones once it started)
unsigned int Network_GetNumPlayingPeers()
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match == 0)
	{
		return 0;
	}
	const int state = match->GetOptionsState()->GetRoundState();
	unsigned int count = 0;
	for (int i = 0; i < match->GetNumPeers(); ++i)
	{
		SumoNet::NetMatchPeer* const peer = match->GetPeerInRound(i);
		if (peer != 0 && (state != SumoNet::NetMatchOptionsState::RoundState_Started || peer->GetStatus() == SumoNet::NetMatchPeer::kStatus_Playing))
		{
			++count;
		}
	}
	return count;
}

int Network_GetNumPlayers()
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		return match->GetSetupState()->GetTotalPlayerNumber();
	}
	return 0;
}

int Network_GetNumHumanPlayers()
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		return match->GetSetupState()->GetHumanPlayerNumber();
	}
	return 0;
}

const char* Network_GetPlayerName(unsigned int index)
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		const SumoNet::NetMatchSetupState* const setup = match->GetSetupState();
		if (setup->IsHumanPlayer(index, 0))
		{
			const SumoNet::NetId& id = setup->GetPlayerId(index, 0);
			if (id.IsInitialised())
			{
				const SumoNet::NetMatchPlayer* const player = match->GetPlayer(id);
				if (player != 0)
				{
					return player->m_name;
				}
			}
		}
	}
	return "";
}

// a racer's rank stats (the post-results rank table is filled from them): the skill
// and the rank of the player at the racer's place; 0 without one
unsigned int Network_GetRacerSkill(unsigned int index)
{
	const SumoNet::NetMatchPlayer* player = 0;
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0 && match->IsInitialised())
	{
		const SumoNet::NetId& id = match->GetSetupState()->GetPlayerId(index, 0);
		if (id.IsInitialised())
		{
			player = match->GetPlayer(id);
		}
	}
	return player != 0 ? player->m_rankStats[1] : 0;
}

unsigned int Network_GetRacerRank(unsigned int index)
{
	const SumoNet::NetMatchPlayer* player = 0;
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0 && match->IsInitialised())
	{
		const SumoNet::NetId& id = match->GetSetupState()->GetPlayerId(index, 0);
		if (id.IsInitialised())
		{
			player = match->GetPlayer(id);
		}
	}
	return player != 0 ? player->m_rankStats[2] : 0;
}

// whether the racer's place has a player
bool Network_IsRacerRanked(int index)
{
	const SumoNet::NetMatchPlayer* player = 0;
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		const SumoNet::NetId& id = match->GetSetupState()->GetPlayerId(static_cast<unsigned int>(index), 0);
		if (id.IsInitialised())
		{
			player = match->GetPlayer(id);
		}
	}
	if (player != 0)
	{
		return true;
	}
	return false;
}

bool Network_AmIHost()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0 && match->IsRunning())
	{
		return match->IsHost();
	}
	return false;
}

// a client in a working match calls a match function that is empty on the PC, so nothing happens
void Network_ClientMatchNotify()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0 && !match->IsError(true) && !match->IsHost())
	{
		// the empty match call
	}
}

void Network_StartVoteCountDown(unsigned int seconds)
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match == 0 || !match->IsHost())
	{
		return;
	}
	SumoNet::NetMatchOptionsState* const options = match->GetOptionsState();
	if (options->GetRoundState() == SumoNet::NetMatchOptionsState::RoundState_Idle)
	{
		options->SetRoundState(SumoNet::NetMatchOptionsState::RoundState_Voting);
		options->SetCountDown(seconds);
	}
}

bool Network_HasCountdownStarted()
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		return static_cast<int>(match->GetOptionsState()->GetCountDown()) >= 0;
	}
	return false;
}

void Network_StopCountdown()
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match == 0 || !match->IsHost())
	{
		return;
	}
	SumoNet::NetMatchOptionsState* const options = match->GetOptionsState();
	options->SetRoundState(SumoNet::NetMatchOptionsState::RoundState_Idle);
	options->SetCountDown(-1);
}

int Network_GetCountDown()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0 && match->IsRunning())
	{
		return match->GetOptionsState()->GetCountDown();
	}
	return -1;
}

bool Network_IsGameStarted()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0 && match->IsRunning())
	{
		return match->GetOptionsState()->GetRoundState() == SumoNet::NetMatchOptionsState::RoundState_Started;
	}
	return false;
}

// with a match, the race network manager's net play reset
void Network_RefreshManagerSession()
{
	if (SumoNet::g_NetManager.GetMatch() != 0 && RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		SumoNet::NetPlay* const play = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pNetPlay;
		if (play != 0)
		{
			play->Reset();
		}
	}
	SumoPlatform::GetInstance();
}

bool Network_IsGameRunning()
{
	if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		SumoNet::NetPlay* const play = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pNetPlay;
		if (play != 0 && play->IsTurnRunning())
		{
			return true;
		}
	}
	return false;
}

bool Network_AmIInGame()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0 && match->IsRunning())
	{
		const SumoNet::NetMatchSetupState* const setup = match->GetSetupState();
		return setup->IsPlayer(*match->GetMyPeerId());
	}
	return false;
}

void Network_EndGame()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0 && match->IsInitialised())
	{
		match->EndRound();
	}
}

bool Network_IsReturningToLobby()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match == 0 || !match->IsInitialised() || !match->IsRunning())
	{
		return false;
	}
	if (match->GetMyPeer() == 0)
	{
		return false;
	}
	return match->GetMyPeer()->IsLobbyReturnRequested();
}

void Network_ReturnToLobby()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0 && match->IsInitialised() && match->IsRunning() && match->GetMyPeer() != 0)
	{
		match->GetMyPeer()->SetLobbyReturnRequest(true);
	}
}

bool Network_IsMyGameEnded()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match == 0 || !match->IsInitialised() || !match->IsRunning())
	{
		return false;
	}
	if (match->GetMyPeer() == 0)
	{
		return false;
	}
	return match->GetMyPeer()->IsGameEnded();
}

void Network_SetMyGameEnded()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0 && match->IsInitialised() && match->IsRunning() && match->GetMyPeer() != 0)
	{
		match->GetMyPeer()->SetGameEnded(true);
	}
}

bool Network_HaveAllGamesEnded()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0 && match->IsInitialised() && match->IsRunning())
	{
		for (int i = 0; i < match->GetNumPeers(); ++i)
		{
			SumoNet::NetMatchPeer* const peer = match->GetPeer(i);
			if (peer != 0 && peer->GetStatus() == SumoNet::NetMatchPeer::kStatus_Playing && !peer->IsGameEnded())
			{
				return false;
			}
		}
	}
	return true;
}

// the local pad of the match's 'index'th player, or -1 when another machine has it
int Network_GetLocalPadIndex(unsigned int index)
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match == 0)
	{
		return -1;
	}
	const SumoNet::NetMatchSetupState* const setup = match->GetSetupState();
	if (index >= static_cast<unsigned int>(setup->GetHumanPlayerNumber()))
	{
		return -1;
	}
	const SumoNet::NetId& id = setup->GetPlayerId(static_cast<int>(index), 0);
	const SumoNet::NetId& mine = *match->GetMyPeerId();
	if (static_cast<unsigned short>(mine.GetPeerId()) != static_cast<unsigned short>(id.GetPeerId()))
	{
		return -1;
	}
	return match->GetLocals()->GetPadIndex(id.GetUserNum());
}

void Network_RequestLocalCharacter(unsigned int pad, unsigned int character)
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match == 0)
	{
		return;
	}
	SumoNet::NetCharacter request;
	request.SetPlayerId(static_cast<int>(character));
	const int player = match->GetLocals()->GetPlayerIndexFromPadIndex(static_cast<int>(pad));
	if (player >= 0)
	{
		match->SetLocalCharacter(player, request);
	}
}

// The local player's request has come back: the setup state holds the character the player asked for.
bool Network_IsLocalCharacterConfirmed(unsigned int pad)
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match == 0 || match->IsError(true))
	{
		return false;
	}
	SumoNet::NetMatchPeer* const me = match->GetMyPeer();
	if (me == 0)
	{
		return false;
	}
	const SumoNet::NetMatchPlayer* const player = me->GetPlayer(match->GetLocals()->GetPlayerIndexFromPadIndex(static_cast<int>(pad)));
	const SumoNet::NetMatchSetupState* const setup = match->GetSetupState();
	if (!player->IsReady())
	{
		return false;
	}
	int slot;
	int user;
	if (!setup->IsPlayer(player->m_id, slot, user))
	{
		return false;
	}
	return setup->GetCharacter(slot, user) == player->GetCharacter();
}

void Network_ClearLocalCharacter(unsigned int pad)
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		match->ResetLocalCharacter(match->GetLocals()->GetPlayerIndexFromPadIndex(static_cast<int>(pad)));
	}
}

unsigned int Network_GetLocalCharacterNetworkId(unsigned int pad)
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		return match->GetLocalCharacterNetworkId(match->GetLocals()->GetPlayerIndexFromPadIndex(static_cast<int>(pad)));
	}
	return kNotFound;
}

unsigned int Network_GetCharacter(unsigned int index)
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		return static_cast<unsigned int>(match->GetSetupState()->GetCharacter(static_cast<int>(index), 0).GetPlayerId());
	}
	return kNotFound;
}

// the avatar is always free, the Mii never; others when no player of the match has them
bool Network_IsCharacterAvailable(unsigned int character)
{
	const RacerInfo* racer = GameDatabase::GetRacer(Hash("avatar"));
	if (racer != 0 && static_cast<unsigned int>(racer->m_networkId) == character)
	{
		return true;
	}
	racer = GameDatabase::GetRacer(Hash("mii"));
	if (racer != 0 && static_cast<unsigned int>(racer->m_networkId) == character)
	{
		return false;
	}
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match == 0)
	{
		return false;
	}
	for (unsigned int i = 0; i < static_cast<unsigned int>(Network_GetNumHumanPlayers()); ++i)
	{
		if (static_cast<unsigned int>(match->GetSetupState()->GetCharacter(static_cast<int>(i), 0).GetPlayerId()) == character)
		{
			return false;
		}
	}
	return true;
}

bool Network_IsPlayerAI(unsigned int index)
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		return match->GetSetupState()->IsComPlayer(static_cast<int>(index), 0);
	}
	return false;
}

// the reset event is one of the invite kinds (1, 3, 6 or 7)
bool Network_IsMatchInvite()
{
	const SumoNet::NetEvents* const events = SumoNet::g_NetManager.GetEvents();
	if (events == 0 || !events->IsResetEvent())
	{
		return false;
	}
	return events->GetResetEvent() == 1 || events->GetResetEvent() == 3 || events->GetResetEvent() == 6
		|| events->GetResetEvent() == 7;
}

int Network_GetInviteAcceptedPad()
{
	const SumoNet::NetEvents* const events = SumoNet::g_NetManager.GetEvents();
	if (events != 0 && events->IsResetEvent())
	{
		return events->GetInviteMaster();
	}
	return -1;
}

unsigned char Network_GetAllInvitePads()
{
	if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		return RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_invitePads;
	}
	return 0;
}

void Network_ClearResetEvent()
{
	SumoNet::NetEvents* const events = SumoNet::g_NetManager.GetEvents();
	if (events != 0)
	{
		events->ClearResetEvent();
	}
}

bool Network_IsVoting()
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		return match->GetOptionsState()->GetRoundState() == SumoNet::NetMatchOptionsState::RoundState_Voting;
	}
	return false;
}

void Network_ResetVotes()
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match == 0)
	{
		return;
	}
	for (int i = 0; i < match->GetNumPeers(); ++i)
	{
		SumoNet::NetMatchPeer* const peer = match->GetPeer(i);
		if (peer == 0)
		{
			continue;
		}
		for (int player = 0; player < peer->GetNumPlayers(); ++player)
		{
			SumoNet::NetMatchPlayer* const record = peer->GetPlayer(player);
			if (record->has_vote())
			{
				record->reset_vote();
			}
		}
	}
}

void Network_SetLocalVoteOption(unsigned int pad, unsigned int option)
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		const int player = match->GetLocals()->GetPlayerIndexFromPadIndex(static_cast<int>(pad));
		match->GetMyPeer()->SetPlayerVote(player, static_cast<int>(option));
	}
}

// the most voted option (a tie goes to the later one)
unsigned int Network_GetWinningVote()
{
	unsigned int votes[kNumOptions] = { 0, 0, 0 };
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		for (int i = 0; i < match->GetNumPeers(); ++i)
		{
			SumoNet::NetMatchPeer* const peer = match->GetPeer(i);
			if (peer == 0)
			{
				continue;
			}
			for (int player = 0; player < peer->GetNumPlayers(); ++player)
			{
				SumoNet::NetMatchPlayer* const record = peer->GetPlayer(player);
				if (record->has_vote())
				{
					++votes[record->get_vote()];
				}
			}
		}
	}
	if (votes[1] > votes[0])
	{
		return votes[2] < votes[1] ? 1 : 2;
	}
	return votes[2] < votes[0] ? 0 : 2;
}

unsigned int Network_GetVote(unsigned int option)
{
	unsigned int votes[kNumOptions] = { 0, 0, 0 };
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0 && !match->IsError(true))
	{
		for (int i = 0; i < match->GetNumPeers(); ++i)
		{
			SumoNet::NetMatchPeer* const peer = match->GetPeer(i);
			if (peer == 0)
			{
				continue;
			}
			for (int player = 0; player < peer->GetNumPlayers(); ++player)
			{
				SumoNet::NetMatchPlayer* const record = peer->GetPlayer(player);
				if (record->has_vote())
				{
					++votes[record->get_vote()];
				}
			}
		}
	}
	return votes[option];
}

void Network_IncrementLocalScore(unsigned int pad, unsigned int score)
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		const int player = match->GetLocals()->GetPlayerIndexFromPadIndex(static_cast<int>(pad));
		match->GetMyPeer()->IncrementPlayerScore(player, static_cast<int>(score));
	}
}

void Network_SetLocalRankStats(unsigned int pad, unsigned int stat0, unsigned int stat1, unsigned int stat2, unsigned int stat3, unsigned int stat4)
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		const int player = match->GetLocals()->GetPlayerIndexFromPadIndex(static_cast<int>(pad));
		match->GetMyPeer()->SetPlayerRankStats(player, stat0, stat1, stat2, stat3, stat4);
	}
}

void Network_SetLocalStickers(unsigned int pad, unsigned int first, unsigned int second, unsigned int third)
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match != 0)
	{
		const int player = match->GetLocals()->GetPlayerIndexFromPadIndex(static_cast<int>(pad));
		match->GetMyPeer()->SetPlayerStickers(player, static_cast<int>(first), static_cast<int>(second), static_cast<int>(third));
	}
}

// the host hands the match over before leaving
void Network_FindNewHost()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0 && match->IsRunning() && match->IsHost())
	{
		const SumoNet::NetMatchPeer* const next = match->FindNextMigrateHost();
		if (next != 0)
		{
			match->TransferHost(next);
		}
	}
}

// the platform overlay's friends page (the platform made first)
void Network_ShowFriendsUI()
{
	SumoPlatform::GetInstance()->ShowUI(SumoPlatform::kUI_Friends, 0, 0);
}

// the platform overlay's invite page; the pad is not used on PC
void Network_ShowInviteUI(unsigned int)
{
	SumoPlatform::GetInstance()->ShowUI(SumoPlatform::kUI_Invite, 0, 0);
}

bool Network_IsLicenceReceived()
{
	if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		return RaceNetworkManager::ms_pSE_RTTI_SINGLETON->IsLicenceReceived();
	}
	return false;
}

bool Network_IsLicenceError()
{
	if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		return RaceNetworkManager::ms_pSE_RTTI_SINGLETON->IsLicenceError();
	}
	return true;
}

FeLicenceInfo* Network_GetReceivedLicence()
{
	const bool received = Network_IsLicenceReceived();
	if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0 && received)
	{
		return const_cast<FeLicenceInfo*>(RaceNetworkManager::ms_pSE_RTTI_SINGLETON->GetReceivedLicence());
	}
	return 0;
}

// the pads taking part online (pad 0 alone before the party exists)
int Network_GetPadMask(bool firstPadOnly)
{
	if (!firstPadOnly && PartyManager::IsInitialised())
	{
		return PartyManager::GetOnlinePadMask();
	}
	return 1;
}

bool Network_IsLobbyReady()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0 && match->IsRunning())
	{
		for (int i = 0; i < match->GetNumPeers(); ++i)
		{
			SumoNet::NetMatchPeer* const peer = match->GetPeer(i);
			if (peer == 0 || !peer->IsLobbyReady())
			{
				return false;
			}
		}
	}
	return true;
}

int Network_GetRaceProgress()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0 && match->IsRunning() && RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		SumoNet::NetMatchOptionsState* const options = match->GetOptionsState();
		if (options->GetRoundState() == SumoNet::NetMatchOptionsState::RoundState_Started)
		{
			return options->GetRoundProgress();
		}
	}
	return 0;
}

namespace
{
	// the peers the lobby lists: those in the lobby, and while a round runs those playing it
	bool LobbyIncludePeer(SumoNet::NetMatchPeer* peer)
	{
		if (peer == 0)
		{
			return false;
		}
		if (peer->GetStatus() == SumoNet::NetMatchPeer::kStatus_Waiting)
		{
			return true;
		}
		if (Network_IsGameStarted() && peer->GetStatus() == SumoNet::NetMatchPeer::kStatus_Playing)
		{
			return true;
		}
		return false;
	}

	// the peer of the lobby's 'index'th player; 'index' becomes the player's index in the peer
	SumoNet::NetMatchPeer* GetPeerFromLobbyIndex(unsigned int& index)
	{
		SumoNet::NetMatch* const match = GetUsableMatch();
		if (match == 0)
		{
			return 0;
		}
		for (int i = 0; i < match->GetNumPeers(); ++i)
		{
			SumoNet::NetMatchPeer* const peer = match->GetPeer(i);
			if (peer != 0 && LobbyIncludePeer(peer))
			{
				if (static_cast<int>(index) < peer->GetNumPlayers())
				{
					return peer;
				}
				index -= peer->GetNumPlayers();
			}
		}
		return 0;
	}
}

// the local pad of the lobby's 'index'th player, or -1 when it is not on this machine
int Network_LobbyGetLocalPadIndex(unsigned int index)
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match == 0 || !match->IsRunning())
	{
		return -1;
	}
	SumoNet::NetMatchPeer* const peer = GetPeerFromLobbyIndex(index);
	if (peer == 0 || peer != match->GetMyPeer() || static_cast<int>(index) >= peer->GetNumPlayers())
	{
		return -1;
	}
	return match->GetLocals()->GetPadIndex(peer->GetPlayer(static_cast<int>(index))->m_id.GetUserNum());
}

int Network_LobbyGetNumPlayers()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match == 0 || !match->IsRunning())
	{
		return 0;
	}
	int count = 0;
	for (int i = 0; i < match->GetNumPeers(); ++i)
	{
		SumoNet::NetMatchPeer* const peer = match->GetPeer(i);
		if (peer != 0 && LobbyIncludePeer(peer))
		{
			count += peer->GetNumPlayers();
		}
	}
	return count;
}

// the lobby player's character, or -1
int Network_LobbyGetCharacter(unsigned int index)
{
	SumoNet::NetMatchPeer* const peer = GetPeerFromLobbyIndex(index);
	if (peer != 0 && static_cast<int>(index) < peer->GetNumPlayers())
	{
		const SumoNet::NetMatchPlayer* const record = peer->GetPlayer(static_cast<int>(index));
		if (record != 0)
		{
			const SumoNet::NetMatchSetupState* const setup = SumoNet::g_NetManager.GetMatch()->GetSetupState();
			int peer;
			int slot;
			if (setup->IsPlayer(record->m_id, peer, slot))
			{
				return setup->GetCharacter(peer, slot).GetPlayerId();
			}
		}
	}
	return -1;
}

// the lobby player's name, or ""
const char* Network_LobbyGetName(unsigned int index)
{
	SumoNet::NetMatchPeer* const peer = GetPeerFromLobbyIndex(index);
	if (peer != 0 && static_cast<int>(index) < peer->GetNumPlayers())
	{
		const SumoNet::NetMatchPlayer* const record = peer->GetPlayer(static_cast<int>(index));
		if (record != 0)
		{
			return record->m_name;
		}
	}
	return "???";
}

bool Network_LobbyIsLocal(unsigned int index)
{
	if (GetUsableMatch() == 0)
	{
		return false;
	}
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	SumoNet::NetMatchPeer* const peer = GetPeerFromLobbyIndex(index);
	if (match != 0 && peer != 0)
	{
		return peer == match->GetMyPeer();
	}
	return false;
}

void Network_LobbyTransferHost(unsigned int index)
{
	SumoNet::NetMatchPeer* const peer = GetPeerFromLobbyIndex(index);
	if (peer != 0)
	{
		SumoNet::g_NetManager.GetMatch()->TransferHost(peer);
	}
}

bool Network_LobbyIsInGame(unsigned int index)
{
	SumoNet::NetMatchPeer* const peer = GetPeerFromLobbyIndex(index);
	if (peer != 0)
	{
		return peer->GetStatus() == SumoNet::NetMatchPeer::kStatus_Playing;
	}
	return false;
}

// asks the player's machine for its licence (cLicence's versus view)
void Network_LobbyRequestLicence(unsigned int index)
{
	SumoNet::NetMatchPeer* const peer = GetPeerFromLobbyIndex(index);
	if (peer != 0 && static_cast<int>(index) < peer->GetNumPlayers())
	{
		const SumoNet::NetMatchPlayer* const record = peer->GetPlayer(static_cast<int>(index));
		if (record != 0 && RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
		{
			RaceNetworkManager::ms_pSE_RTTI_SINGLETON->RequestLicenceData(record->m_id);
		}
	}
}

int Network_LobbyGetScore(unsigned int index)
{
	SumoNet::NetMatchPeer* const peer = GetPeerFromLobbyIndex(index);
	if (peer != 0 && static_cast<int>(index) < peer->GetNumPlayers())
	{
		const SumoNet::NetMatchPlayer* const record = peer->GetPlayer(static_cast<int>(index));
		if (record != 0)
		{
			return record->get_score();
		}
	}
	return 0;
}

void Network_LobbyGetStickers(unsigned int index, int& first, int& second, int& third)
{
	SumoNet::NetMatchPeer* const peer = GetPeerFromLobbyIndex(index);
	if (peer != 0 && static_cast<int>(index) < peer->GetNumPlayers())
	{
		const SumoNet::NetMatchPlayer* const record = peer->GetPlayer(static_cast<int>(index));
		if (record != 0)
		{
			record->get_stickers(first, second, third);
		}
	}
}

// the second of the player's rank stats (the rating)
unsigned int Network_LobbyGetRating(unsigned int index)
{
	SumoNet::NetMatchPeer* const peer = GetPeerFromLobbyIndex(index);
	if (peer != 0 && static_cast<int>(index) < peer->GetNumPlayers())
	{
		const SumoNet::NetMatchPlayer* const record = peer->GetPlayer(static_cast<int>(index));
		if (record != 0)
		{
			unsigned int stat0;
			unsigned int rating;
			unsigned int stat2;
			unsigned int stat3;
			unsigned int stat4;
			record->get_rankstats(stat0, rating, stat2, stat3, stat4);
			return rating;
		}
	}
	return 0;
}

// the player's starting grid slot (the index itself outside a network race)
unsigned char Network_GetGridPos(unsigned int index)
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0 && match->IsInitialised() && RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		RaceNetPlay* const play = static_cast<RaceNetPlay*>(RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pNetPlay);
		if (play != 0)
		{
			return play->GetGridPosition(index);
		}
	}
	return static_cast<unsigned char>(index);
}

// The lobby's mute button: asks and changes the voice manager's mute state of a listed player.

int Network_LobbyIsMuted(unsigned int index)
{
	SumoNet::NetMatchPeer* const peer = GetPeerFromLobbyIndex(index);
	if (peer != 0 && static_cast<int>(index) < peer->GetNumPlayers())
	{
		const SumoNet::NetMatchPlayer* const player = peer->GetPlayer(static_cast<int>(index));
		if (player != 0)
		{
			return SumoNet::g_NetManager.GetVoiceManager()->IsOnlineIdMuted(player->m_onlineId) ? 1 : 0;
		}
	}
	return 0;
}

void Network_LobbyToggleMute(unsigned int index)
{
	SumoNet::NetMatchPeer* const peer = GetPeerFromLobbyIndex(index);
	if (peer != 0 && static_cast<int>(index) < peer->GetNumPlayers())
	{
		const SumoNet::NetMatchPlayer* const player = peer->GetPlayer(static_cast<int>(index));
		if (player != 0)
		{
			const SumoNet::NetOnlineId& id = player->m_onlineId;
			if (SumoNet::g_NetManager.GetVoiceManager()->IsOnlineIdMuted(id))
			{
				SumoNet::g_NetManager.GetVoiceManager()->UnmuteOnlineId(id);
			}
			else
			{
				SumoNet::g_NetManager.GetVoiceManager()->MuteOnlineId(id);
			}
		}
	}
}

bool Network_IsPushToTalkOn(int)
{
	return g_ASNProfile != 0 && g_ASNProfile->m_pushToTalk != 0;
}

// the game starts: my peer's lobby state is cleared, the play joins the match with the host's
// random seed, and the rank table is filled for the racers with players
void Network_InitGame()
{
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match == 0)
	{
		return;
	}
	match->GetMyPeer()->SetLobbyReady(false);
	match->GetMyPeer()->SetLobbyReturnRequest(false);
	match->GetMyPeer()->SetGameEnded(false);
	match->GetMyPeer()->ResetPlayerVote(0);
	if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		SumoNet::NetPlay* const play = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pNetPlay;
		if (play != 0)
		{
			play->Init(match);
			SumoNet::g_NetManager.RegisterPlay(play);
			RandNet.Seed(match->GetOptionsState()->GetRandomSeed());
			static_cast<RaceNetPlay*>(play)->RandomiseGridPositions();
		}
	}
	PostResultsOnline_ClearRanks();
	for (unsigned int i = 0; i < 10; ++i)
	{
		SumoNet::NetMatch* const current = SumoNet::g_NetManager.GetMatch();
		if (current != 0 && !current->IsError(true))
		{
			const SumoNet::NetId& id = current->GetSetupState()->GetPlayerId(i, 0);
			if (id.IsInitialised() && current->GetPlayer(id) != 0)
			{
				PostResultsOnline_SetRank(i, Network_GetRacerSkill(i), Network_GetRacerRank(i));
			}
		}
	}
}

bool Network_IsPlayerLocal(unsigned int index)
{
	return Network_GetLocalPadIndex(index) != -1;
}

// the host starts the race's countdown with a fresh random seed
void Network_StartGameCountDown(unsigned int seconds)
{
	SumoNet::NetMatch* const match = GetUsableMatch();
	if (match == 0 || !match->IsHost())
	{
		return;
	}
	SumoNet::NetMatchOptionsState* const options = match->GetOptionsState();
	if (options->GetRoundState() == SumoNet::NetMatchOptionsState::RoundState_Idle)
	{
		unsigned int seed = RandGame.genrand_u32();
		options->SetRandomSeed(static_cast<unsigned short>(seed));
		options->SetRoundState(SumoNet::NetMatchOptionsState::RoundState_Starting);
		options->SetCountDown(static_cast<int>(seconds));
	}
}

// the voice chat asks whether a pad has just pressed or keeps its talk button (bit 0x200 of the
// device's focus channel record)
bool Network_IsTalkButtonDown(int pad)
{
	const int count = g_pInputDevices != 0 ? static_cast<int>(g_pInputDevices->size()) : 0;
	if (count <= pad)
	{
		return false;
	}
	SlInputDevice* const device = SlInput::GetInputDevice(pad);
	if (device == 0)
	{
		return false;
	}
	return (device->m_pPadChannels[device->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_RightThumb) != 0
		|| (device->m_pPadChannels[device->GetCleanedFocusChannelRead(10)].m_repeating & SlGamepadButton_RightThumb) != 0;
}

// the push to talk callbacks set on the voice manager's voice object
void Network_InstallMatchCallbacks()
{
	SumoNet::g_NetManager.GetVoiceManager()->m_steamVoice.SetTalkCallbacks(&Network_IsPushToTalkOn, &Network_IsTalkButtonDown);
}

// The characters a network game offers: those with a network id that are no downloadable kind, not
// the Mii or the avatar, and available in the front end on this platform.
namespace
{
	// kept: an anonymous-namespace function of the original
	void Network_GetAllCharacters(std::vector<RacerInfo*>& characters)
	{
		const unsigned int mii = Hash("mii");
		const unsigned int avatar = Hash("avatar");
		for (unsigned int i = 0; i < GameDatabase::m_uNumRacers; ++i)
		{
			RacerInfo* const racer = GameDatabase::GetRacerFromIndex(i);
			if (racer != 0 && racer->m_networkId >= 0 && racer->m_dlcPack == 0 && racer->m_hash != mii && racer->m_hash != avatar
				&& racer->m_availableInFrontEnd && racer->m_availableOnPc)
			{
				characters.push_back(racer);
			}
		}
	}

	// the match draws its characters from those.
	// kept: an anonymous-namespace function of the original
	void SetCharacterRoster(unsigned int maxComs)
	{
		SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
		SumoNet::NetCharacter roster[0x40];
		memset(roster, 0, sizeof(roster));
		std::vector<RacerInfo*> characters;
		Network_GetAllCharacters(characters);
		unsigned int count = 0;
		for (unsigned int i = 0; i < characters.size(); ++i)
		{
			roster[i].SetPlayerId(characters[i]->m_networkId);
			++count;
		}
		match->SetCharRoster(roster, count, -1);
		match->SetRosterMaxComs(maxComs);
	}
}

// The locals of the pads asked for host a new match: the options from the arguments (not ranked,
// the lobby named after the first local), the match reset, the character roster set, then hosted
// (kFlag_Lan on LAN, kFlag_Party for a party game; game types 13 to 15 are not).
void Network_CreateGame(bool lan, unsigned char mask, unsigned int levelId, unsigned int gameType, unsigned int subMode,
	unsigned int playerMax, unsigned int privateMax, unsigned int comMax, unsigned int numRounds,
	unsigned int difficulty)
{
	SumoNet::NetLocals locals;
	Network_AddLocals(locals, mask, lan);
	const bool party = gameType - NetGameType_Race > NetGameType_LuckyDip - NetGameType_Race;
	const SumoNet::NetMatchOptionsState options(false, party, playerMax, privateMax, comMax, levelId, gameType, subMode,
		numRounds, difficulty, locals.GetPlayerDataActive(0));
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0)
	{
		match->Reset();
		SetCharacterRoster(comMax);
		int flags = lan ? SumoNet::NetMatch::kFlag_Lan : 0;
		if (party)
		{
			flags |= SumoNet::NetMatch::kFlag_Party;
		}
		match->Host(options, locals, flags);
	}
	SumoPlatform::GetInstance();
}

// The locals of the pads asked for join a match the search found: the match reset, the character
// roster set for the found match's computer players, then joined (kFlag_Lan on LAN,
// kFlag_Invited for an invite, kFlag_Party when the search is for a party game).
void Network_JoinSearchResultGame(bool lan, unsigned int index, unsigned char mask, bool invited)
{
	SumoNet::NetLocals locals;
	Network_AddLocals(locals, mask, lan);
	SumoNet::NetMatchSearch* const search = SumoNet::g_NetManager.GetMatchSearch();
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (search == 0 || match == 0 || index >= static_cast<unsigned int>(search->GetFoundNum()))
	{
		return;
	}
	match->Reset();
	int flags = lan ? SumoNet::NetMatch::kFlag_Lan : 0;
	if (invited)
	{
		flags |= SumoNet::NetMatch::kFlag_Invited;
	}
	if (search->m_optionsState.IsParty())
	{
		flags |= SumoNet::NetMatch::kFlag_Party;
	}
	const SumoNet::NetMatchFound* const found = search->GetMatchFound(index);
	SetCharacterRoster(found->m_optionsState.GetComMax());
	match->Join(found->m_matchId, locals, flags);
}

// the peer tells the others which of the characters it has unlocked, one bit each
void Network_SetUnlockedCharacters()
{
	std::vector<RacerInfo*> characters;
	Network_GetAllCharacters(characters);
	unsigned int mask = 0;
	for (unsigned int i = 0; i < characters.size(); ++i)
	{
		if (characters[i]->m_unlocked)
		{
			mask |= 1u << i;
		}
	}
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0 && !match->IsError(true))
	{
		match->GetMyPeer()->SetUnlockedCharacters(mask);
	}
}
