// Per racer statistics collected during a race: two arrays of 0xB2 words (the second is the one
// StartRace clears), a block of counters, and the id and index of the racer in the game database's
// racer table. Reset clears all of it (the id to -1); StartRace clears the second array and looks the
// racer's database id up. g_RacerInfo / g_NumRacers are the GameDatabase statics
// (m_pRacerInfo, m_uNumRacers; entries are 0x360 bytes, the id is the first word). The racer's
// database record is reached through the pointer in the racer (read by offset).
#include "Experience.h"
#include "GameDatabase.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const int kNumMoves = 0xB2;
}

void Experience::Reset()
{
	for (int i = 0; i < kNumMoves; ++i)
	{
		m_totalMoveCounts[i] = 0;
		m_moveCounts[i] = 0;
	}

	m_scores[0] = 0;
	m_scores[1] = 0;
	m_scores[2] = 0;
	m_scores[3] = 0;
	m_scores[4] = 0;
	m_scores[5] = 0;
	m_scores[6] = 0;
	m_scores[7] = 0;
	m_scores[8] = 0;
	m_scores[9] = 0;
	m_scores[10] = 0;
	m_scores[11] = 0;
	m_scores[12] = 0;
	m_scores[13] = 0;
	m_scores[14] = 0;
	m_scores[15] = 0;
	m_scores[16] = 0;
	m_scores[17] = 0;
	m_scores[18] = 0;
	m_scores[19] = 0;
	m_scores[20] = 0;
	m_scores[21] = 0;
	m_scores[22] = 0;
	m_scores[23] = 0;
	m_scores[24] = 0;
	m_scores[25] = 0;
	m_scores[26] = 0;
	m_scores[27] = 0;
	m_scores[28] = 0;
	m_scores[29] = 0;
	m_scores[30] = 0;
	m_scores[31] = 0;
	m_scores[32] = 0;
	m_scores[33] = 0;
	m_scores[34] = 0;
	m_racerHash = 0xFFFFFFFFu;
	m_scoreIndex = 0;
}

void Experience::StartRace(Racer* racer)
{
	for (unsigned int i = 0; i < kNumMoves; ++i)
	{
		m_moveCounts[i] = 0;
	}

	const unsigned int id = racer->m_pRacerInfo->m_hash;
	m_racerHash = id;

	const RacerInfo* entry = GameDatabase::m_pRacerInfo;
	for (int i = 0; i < static_cast<int>(GameDatabase::m_uNumRacers); ++i)
	{
		if (entry->m_hash == id)
		{
			m_scoreIndex = i;
			return;
		}
		++entry;
	}
}
