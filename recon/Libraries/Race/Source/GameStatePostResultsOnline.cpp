// After an online race the local player's rank is updated: each racer's rank and skill come from the
// matchmaking table (ten pairs, filled by another function); ranks are read in the range 100,000,000 ..
// 999,999,999 (larger values scaled down). CalcNewRanks gives every ranked racer (racer 7 / 9 controls
// excluded) the sum of its rating changes against every other ranked racer (Rank_RatingChange: ranks, skills
// and whether it finished ahead), clamped to +-10,000,000, in its stats. GetMyNewRank adds that change to the
// local player's rank (kept in range; the stats keep the applied change).
// OnEnter (for the master member's racer with stats and a user): the new rank goes into the profile's
// leaderboard entry for this matchmaking game (the profile's entry for this game, 0x14 bytes each: its rank)
// and the leaderboard write starts (state 1, 3 when it could not start, 2 without a game); OnUpdate waits for
// the write, then tells the network the local rank stats (when joined) and goes on to the next state (0x12
// after a party mini game, else 0xC). OnExit clears the master user's matchmaking flags and saves the profile.
// Helpers without symbols are declared with descriptive names next to their addresses.
#include "Libraries/Race/Source/GameStatePostResultsOnline.h"
#include "Libraries/Race/Source/GameManager.h"
#include "GameState_PostResultsOnline.h"
#include "PartyManager.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "User.h"
#include "UserManager.h"
#include "Libraries/Race/Source/Frontend/cASNProfile.h"
#include "PopupHelper_functions.h"
#include <math.h>

#include "Finisher.h"
#include "NetBoardsUserData.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/Frontend/cPartyPlayGameModeSelect.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/Race/Source/LeaderboardFEHelpers.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

struct MatchmakingRank
{
	unsigned int m_rank;
	unsigned int m_skill;
};
MatchmakingRank g_PostResultsOnline_Ranks[10];                       // 0x00C4EC68

int Rank_RatingChange(unsigned long long rank, unsigned long long otherRank, float skill, float otherSkill, float won);  // 0x004821F0 (no symbol)

namespace
{
	const unsigned int kNumRanks = 10;
	const unsigned int kRankMin = 100000000;
	const unsigned int kRankLimit = 1000000000;
	const int kRankCap = 0x3B994360;
	const int kChangeLimit = 10000000;
	const int kBoard_Rank = 2;
}

GameState_PostResultsOnline::GameState_PostResultsOnline()
{
	m_state = OnlineResultsWriteState_None;
	m_game = -1;
}

void GameState_PostResultsOnline::OnExit()
{
	::User* const user = GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetOrAddUser(cFrontEndManager::m_MasterPlayerDevice);
	if (user != 0)
	{
		user->ClearMatchmakingPlayedFlags();
		g_ASNProfile->OnSave();
	}
}

void GameState_PostResultsOnline::OnUpdate()
{
	const OnlineResultsWriteState state = m_state;
	if (state != OnlineResultsWriteState_Writing)
	{
		if (static_cast<unsigned int>(state - OnlineResultsWriteState_Done) > 1)
		{
			return;
		}
		if (Network_IsJoinedGame() && -1 < m_game)
		{
			Network_SetLocalRankStats(static_cast<unsigned int>(PartyManager::GetMasterMember()), g_ASNProfile->m_matchmakingStats[m_game][::cASNProfile::kOnlineStats_Rating],
				g_ASNProfile->m_matchmakingStats[m_game][::cASNProfile::kOnlineStats_Rank], g_ASNProfile->m_matchmakingStats[m_game][::cASNProfile::kOnlineStats_Games],
				g_ASNProfile->m_matchmakingStats[m_game][::cASNProfile::kOnlineStats_Wins], g_ASNProfile->m_matchmakingStats[m_game][::cASNProfile::kOnlineStats_TopThree]);
		}
		if (GetGameMode() != eGameMode_Online && cPartyPlayGameModeSelect::m_bModeIsMinigame)
		{
			Goto(StateID_ShowResultsPartyPlay);
		}
		else
		{
			Goto(StateID_ShowTopThree);
		}
		PopupHelper::PlayOffLoadSaveIcon();
	}
	else
	{
		const int result = Leaderboards_UpdateWrite();
		if (result == 1 || result == -1)
		{
			m_state = result == -1 ? OnlineResultsWriteState_Failed : OnlineResultsWriteState_Done;
		}
	}
}

// An Elo change in 1/100000ths: the racer's score against the other's, from a rank read as a
// rating (ranks under 1,000,000,000 by 100,000, others by 1,000,000). New racers (skill under
// ten) move by up to twice the usual 30, those rated 2400 or more by 20; the other's skill limits
// the loss.
int Rank_RatingChange(unsigned long long rank, unsigned long long otherRank, float skill, float otherSkill, float won)
{
	const double value = static_cast<double>(rank);
	const double rating = value >= 1000000000.0 ? value / 1000000.0f : value / 100000.0f;
	const double otherValue = static_cast<double>(otherRank);
	const double otherRating = otherValue >= 1000000000.0 ? otherValue / 1000000.0f : otherValue / 100000.0f;
	const double expected = 1.0 / (pow(10.0, (otherRating - rating) / 400.0f) + 1.0);
	double factor;
	if (skill < 10.0f)
	{
		factor = (10.0 - skill) / 10.0f * 30.0f + 30.0;
	}
	else if (rating < 2400.0)
	{
		factor = 30.0;
	}
	else
	{
		factor = 20.0;
	}
	const double change = (won - expected) * factor;
	const double limit = -(otherSkill / 10.0f * factor);
	return static_cast<int>((limit > change ? limit : change) * 100000.0f);
}

void GameState_PostResultsOnline::CalcNewRanks()
{
	for (int place = 0; place != RaceHandler::m_iNumActiveRacers; ++place)
	{
		const int index = RaceHandler::m_FinalPositions[place].m_racer;
		Racer* const racer = RaceHandler::GetCar(index);
		if (racer == 0 || racer->m_control == EControlType_AI || racer->m_control == EControlType_RemoteAI ||
			!Network_IsRacerRanked(index))
		{
			continue;
		}
		unsigned int rank = g_PostResultsOnline_Ranks[index].m_rank;
		if (rank >= kRankLimit)
		{
			rank = (rank / 1000000) * 100000;
		}
		if (rank < kRankMin)
		{
			rank = kRankMin;
		}
		const unsigned int skill = g_PostResultsOnline_Ranks[index].m_skill;
		int change = 0;
		for (int other = 0; other != RaceHandler::m_iNumActiveRacers; ++other)
		{
			const int otherIndex = RaceHandler::m_FinalPositions[other].m_racer;
			if (RaceHandler::GetCar(otherIndex) == 0 || otherIndex == index || !Network_IsRacerRanked(otherIndex))
			{
				continue;
			}
			unsigned int otherRank = g_PostResultsOnline_Ranks[otherIndex].m_rank;
			if (otherRank >= kRankLimit)
			{
				otherRank = (otherRank / 1000000) * 100000;
			}
			if (otherRank < kRankMin)
			{
				otherRank = kRankMin;
			}
			const float won = static_cast<unsigned int>(place + 1) < static_cast<unsigned int>(other + 1) ? 1.0f : 0.0f;
			change += Rank_RatingChange(rank, otherRank, static_cast<float>(skill), static_cast<float>(g_PostResultsOnline_Ranks[otherIndex].m_skill), won);
		}
		SlDebugPrintfNoLevel("RANK %d) %d (%+d) = %d\n", place, rank, change, change + static_cast<int>(rank));
		if (kChangeLimit < change)
		{
			change = kChangeLimit;
		}
		else if (change < -kChangeLimit)
		{
			change = -kChangeLimit;
		}
		racer->m_pRacerStats->m_rankChange = change;
	}
}

// 0x00818840
void PostResultsOnline_ClearRanks()
{
	for (unsigned int i = 0; i < kNumRanks; ++i)
	{
		g_PostResultsOnline_Ranks[i].m_rank = 0;
		g_PostResultsOnline_Ranks[i].m_skill = 0;
	}
}

// 0x008188B0
void PostResultsOnline_SetRank(unsigned int racer, unsigned int rank, unsigned int skill)
{
	if (racer < kNumRanks)
	{
		g_PostResultsOnline_Ranks[racer].m_rank = rank;
		g_PostResultsOnline_Ranks[racer].m_skill = skill;
	}
}

int GameState_PostResultsOnline::GetMyNewRank()
{
	for (int place = 0; place != RaceHandler::m_iNumActiveRacers; ++place)
	{
		const int index = RaceHandler::m_FinalPositions[place].m_racer;
		Racer* const racer = RaceHandler::GetCar(index);
		if (racer == 0)
		{
			continue;
		}
		const int control = racer->m_control;
		if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
		{
			continue;
		}
		int rank = static_cast<int>(g_PostResultsOnline_Ranks[index].m_rank);
		if (rank >= static_cast<int>(kRankLimit))
		{
			rank = (rank / 1000000) * 100000;
		}
		if (rank < static_cast<int>(kRankMin))
		{
			rank = static_cast<int>(kRankMin);
		}
		RacerStats* const stats = racer->m_pRacerStats;
		int total = stats->m_rankChange + rank;
		if (total < static_cast<int>(kRankMin))
		{
			total = static_cast<int>(kRankMin);
		}
		else if (kRankCap < total)
		{
			total = kRankCap;
		}
		stats->m_rankChange = total - rank;
		return total;
	}
	return 0;
}

void GameState_PostResultsOnline::OnEnter()
{
	m_game = -1;
	if (RaceHandler::m_iNumActiveRacers == 0)
	{
		return;
	}
	Racer* racer = 0;
	for (int i = 0; i != RaceHandler::m_iNumActiveRacers; ++i)
	{
		racer = RaceHandler::GetCar(i);
		const int control = racer->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote &&
			racer->m_control == PartyManager::GetMasterMember())
		{
			break;
		}
	}
	if (racer->m_pRacerStats != 0 && racer->m_pRacerInfo != 0)
	{
		CalcNewRanks();
		const unsigned int rank = static_cast<unsigned int>(GetMyNewRank());
		const int game = Network_GetMatchmakingGameIndex();
		m_game = game;
		if (game != -1)
		{
			g_ASNProfile->m_matchmakingStats[game][::cASNProfile::kOnlineStats_Rank] = static_cast<int>(rank);
			SumoNet::NetBoards::UserData data = { 0 };
			data.m_values[2] = static_cast<unsigned int>(g_ASNProfile->m_matchmakingStats[m_game][::cASNProfile::kOnlineStats_Games]);
			data.m_values[3] = static_cast<unsigned int>(g_ASNProfile->m_matchmakingStats[m_game][::cASNProfile::kOnlineStats_Wins]);
			data.m_values[4] = static_cast<unsigned int>(g_ASNProfile->m_matchmakingStats[m_game][::cASNProfile::kOnlineStats_TopThree]);
			const int result = Leaderboards_StartWrite(kBoard_Rank, m_game, rank, &data);
			m_state = result == -1 ? OnlineResultsWriteState_Failed : OnlineResultsWriteState_Writing;
			PopupHelper::PlayOnLoadSaveIcon();
			return;
		}
	}
	m_state = OnlineResultsWriteState_Done;
}
