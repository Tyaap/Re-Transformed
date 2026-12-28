
#include "GameConfig.h"
#include "GameDatabase.h"
#include "GameInfo.h"
#include "GrandPrixTournament.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Racer.h"
#include "CarRaceStats.h"
#include "User.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "VehicleAudioTweaks.h"
#include <stdlib.h>
#include <string.h>

// The grand prix tournament table: 20 round records of 0x114 bytes, each with twelve racer ids (12 = none), finish
// states, times (-1.0 = none), "secondary goal" bytes, the round track's name hash and short name (0x40 chars), the
// round standings and one track word; plus the racer count, the round count, the current round and the points awarded
// per position (twelve bytes, copied from the game's record). The game config's event gives the racer and round counts,
// the game (Round1) and the track ids.

const int kMaxRacers = 12;
const int kMaxRounds = 20;
const unsigned int kNoRacer = 12;

namespace
{
	// one row of the overall standings sort
	struct Standing
	{
		unsigned int m_racer;
		float m_time;
		unsigned int m_score;
	};
}

RoundRecord GrandPrixTournament::m_Rounds[kMaxRounds];  // 0x00BD5538
unsigned int GrandPrixTournament::m_NumRacers;  // 0x00BD5530
unsigned int GrandPrixTournament::m_NumRounds;  // 0x00BD5534
unsigned int GrandPrixTournament::m_CurrentRound;  // 0x00BD6AC8
// the points per finishing position (the game record's place points replace them on Init)
unsigned char GrandPrixTournament::m_PlaceScores[kMaxRacers] = { 8, 7, 6, 5, 4, 3, 2, 1 };  // 0x00B786C4

void GrandPrixTournament::Reset()
{
	m_CurrentRound = 0;

	for (unsigned int round = 0; round < kMaxRounds; ++round)
	{
		m_Rounds[round].m_trackWord = 0;
		m_Rounds[round].m_trackHash = 0;
		for (unsigned int i = 0; i < kMaxRacers; ++i)
		{
			m_Rounds[round].m_times[i] = -1.0f;
			m_Rounds[round].m_racerIds[i] = kNoRacer;
			m_Rounds[round].m_secondaryGoal[i] = 0;
			m_Rounds[round].m_standings[i] = kNoRacer;
			m_Rounds[round].m_finishState[i] = 0;
		}
	}
}

void GrandPrixTournament::Init(GameConfig* config)
{
	Reset();

	if (config == 0)
	{
		return;
	}
	const EventInfo* const event = config->m_pEvent;
	if (event == 0)
	{
		return;
	}

	m_NumRounds = event->m_numRounds;
	m_NumRacers = event->m_maxRacers;

	for (unsigned int round = 0; round < m_NumRounds; ++round)
	{
		const TrackInfo* const track = GameDatabase::GetTrack(static_cast<unsigned int>(event->m_tracks[round]));
		if (track != 0)
		{
			RoundRecord& record = m_Rounds[round];
			record.m_trackHash = Hash(track->m_pSumoToolRefString);
			strcpy_s(record.m_trackShortName, sizeof(record.m_trackShortName), track->m_pTrackEntity);
			record.m_trackWord = static_cast<unsigned int>(track->m_trackLobbyImageHash);
		}
	}

	for (unsigned int i = 0; i < static_cast<unsigned int>(kMaxRacers); ++i)
	{
		const GameInfo* const game = GameDatabase::GetGame(static_cast<unsigned int>(event->m_round1));
		// not in the original: the test (there are points for ten places)
		m_PlaceScores[i] = i < sizeof(game->m_placePoints) ? game->m_placePoints[i] : 0;
	}
}

int GrandPrixTournament::GetRacerScore(unsigned int racer, unsigned int round)
{
	for (unsigned int position = 0; position < m_NumRacers; ++position)
	{
		if (m_Rounds[round].m_racerIds[position] == racer)
		{
			if (m_Rounds[round].m_finishState[racer] == 0)
			{
				return 0;
			}
			if (m_Rounds[round].m_finishState[racer] > 1 && m_Rounds[round].m_finishState[racer] <= 5)
			{
				return 0;
			}
			return m_PlaceScores[position] + (m_Rounds[round].m_secondaryGoal[racer] != 0);
		}
	}
	return 0;
}

int GrandPrixTournament::GetPositionScore(unsigned int position)
{
	return m_PlaceScores[position];
}

// the higher score first; on a tie the lower total time
int __cdecl CompareTournamentStandings(const void* left, const void* right)
{
	const Standing a = *static_cast<const Standing*>(left);
	const Standing b = *static_cast<const Standing*>(right);
	if (a.m_score < b.m_score)
	{
		return 1;
	}
	if (a.m_score > b.m_score || a.m_time < b.m_time)
	{
		return -1;
	}
	return a.m_time > b.m_time;
}

int GrandPrixTournament::GetRacerScore(unsigned int racer)
{
	int total = 0;
	for (unsigned int round = 0; round < m_NumRounds; ++round)
	{
		total += GetRacerScore(racer, round);
	}
	return total;
}

float GrandPrixTournament::GetRacerTime(unsigned int racer, int round)
{
	float total = 0.0f;
	for (int i = 0; i < static_cast<int>(m_NumRounds); ++i)
	{
		if ((round == -1 || round == i) && m_Rounds[i].m_times[racer] > 0.0f)
		{
			total = m_Rounds[i].m_times[racer] + total;
		}
	}
	return total;
}

unsigned int GrandPrixTournament::GetRacerPosition(int racer)
{
	Standing rows[kMaxRacers];     // every racer's overall score and time, best first
	const unsigned int numRacers = m_NumRacers;
	for (unsigned int i = 0; i < numRacers; ++i)
	{
		rows[i].m_score = GetRacerScore(i);
		rows[i].m_racer = i;
		rows[i].m_time = GetRacerTime(i, -1);
	}
	qsort(rows, numRacers, sizeof(Standing), CompareTournamentStandings);
	for (unsigned int i = 0; i < m_NumRacers; ++i)
	{
		if (rows[i].m_racer == static_cast<unsigned int>(racer))
		{
			return i + 1;
		}
	}
	return m_NumRacers;
}

unsigned char GrandPrixTournament::HasRacerCompletedSecondaryGoal(int racer, unsigned int round)
{
	if (racer >= 0 && static_cast<unsigned int>(racer) < static_cast<unsigned int>(kMaxRacers))
	{
		return static_cast<unsigned char>(m_Rounds[round].m_secondaryGoal[racer]);
	}
	return 0;
}

unsigned int GrandPrixTournament::GetRoundTrackName(int round)
{
	return m_Rounds[round].m_trackHash;
}

unsigned int GrandPrixTournament::GetRoundTrackHash(int round)
{
	return m_Rounds[round].m_trackWord;
}

char* GrandPrixTournament::GetRoundTrackShortName(int round)
{
	return m_Rounds[round].m_trackShortName;
}

void GrandPrixTournament::SetRoundStandingsPosition(unsigned int position, unsigned int racer, unsigned int round)
{
	m_Rounds[round].m_standings[position] = racer;
}

unsigned int GrandPrixTournament::GetRoundStandingsPosition(unsigned int racer, unsigned int round)
{
	for (unsigned int position = 0; position < static_cast<unsigned int>(kMaxRacers); ++position)
	{
		if (m_Rounds[round].m_standings[position] == racer)
		{
			return position;
		}
	}
	return kNoRacer;
}

void GrandPrixTournament::SetRound(unsigned int round)
{
	m_CurrentRound = round;
}

void GrandPrixTournament::RoundComplete()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const int position = RaceHandler::GetFinalPositionForRacer(i);
		if (position >= 0)  // not in the original: the test (-1 for a racer that is not among the finishers)
		{
			m_Rounds[m_CurrentRound].m_racerIds[position] = i;
		}
		m_Rounds[m_CurrentRound].m_finishState[i] = RaceHandler::GetFinishReason(i);
		if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace)
		{
			continue;
		}
		const Racer* const racer = RaceHandler::m_ppCar[i];
		if (racer == 0)
		{
			continue;
		}
		if (racer->m_pRacerStats != 0)
		{
			m_Rounds[m_CurrentRound].m_times[i] = racer->m_pRacerStats->m_finishTime;
		}
		if (racer->m_pUser != 0 && racer->m_pUser->m_challengeSuccess != 0)
		{
			m_Rounds[m_CurrentRound].m_secondaryGoal[i] = 1;
		}
	}
	++m_CurrentRound;
}

unsigned int GrandPrixTournament::GetRacerInPosition(unsigned int position)
{
	Standing rows[kMaxRacers];     // every racer's overall score and time, best first
	const unsigned int numRacers = m_NumRacers;
	for (unsigned int racer = 0; racer < numRacers; ++racer)
	{
		rows[racer].m_score = GetRacerScore(racer);
		rows[racer].m_racer = racer;
		rows[racer].m_time = GetRacerTime(racer, -1);
	}
	qsort(rows, numRacers, sizeof(Standing), CompareTournamentStandings);
	return rows[position].m_racer;
}
