#include "SlMemory/Common/SlMemory.h"
#include "RankedMatchSort.h"
#include "Libraries/SumoNet/SumoNet/NetManager.h"
#include "Libraries/SumoNet/SumoNet/NetMatch.h"
#include "Libraries/SumoNet/SumoNet/NetMatchPeer.h"
#include "Libraries/SumoNet/SumoNet/NetMatchPlayer.h"
#include <algorithm>
#include <stdlib.h>

namespace
{
	const unsigned int kMaxWeighted = 50;
	const unsigned int kPingWeight = 45;
	const unsigned int kRankWeight = 20;
	const unsigned int kSlotsWeight = 35;
	const unsigned int kEarlyRoundBonus = 10000;
}

bool RankedMatchSort::RankSort(WeightingMatch* a, WeightingMatch* b)
{
	int average = 0;
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	if (match != 0 && match->IsRunning())
	{
		SumoNet::NetMatchPeer* const peer = match->GetMyPeer();
		if (peer != 0 && peer->GetNumPlayers() > 0)
		{
			int total = 0;
			// The condition never looks at the index, so with players on the peer this does not stop at the last one.
			for (int i = 0; peer->GetNumPlayers() != 0; ++i)
			{
				unsigned int rank, stat1, stat2, stat3, stat4;
				SumoNet::NetMatchPlayer* const player = peer->GetPlayer(i);
				player->get_rankstats(rank, stat1, stat2, stat3, stat4);
				total += rank;
			}
			average = total / peer->GetNumPlayers();
		}
	}
	return abs(a->m_pMatch->m_qosValue - average) < abs(b->m_pMatch->m_qosValue - average);
}

bool RankedMatchSort::PingSort(WeightingMatch* a, WeightingMatch* b)
{
	return a->m_pMatch->m_unknownC < b->m_pMatch->m_unknownC;
}

bool RankedMatchSort::SlotsSort(WeightingMatch* a, WeightingMatch* b)
{
	return a->m_pMatch->m_qosLow < b->m_pMatch->m_qosLow;
}

void RankedMatchSort::PerformWeighting(SumoNet::NetMatchFound** matches, unsigned int count)
{
	WeightingMatch* byRank[kMaxWeighted];
	WeightingMatch* byPing[kMaxWeighted];
	WeightingMatch* bySlots[kMaxWeighted];
	WeightingMatch entries[kMaxWeighted];
	for (unsigned int i = 0; i < count; ++i)
	{
		WeightingMatch* const entry = &entries[i];
		entry->m_pMatch = matches[i];
		entry->m_rankScore = 0;
		entry->m_pingScore = 0;
		entry->m_slotsScore = 0;
		byRank[i] = entry;
		byPing[i] = entry;
		bySlots[i] = entry;
	}
	std::sort(byRank, byRank + count, RankSort);
	std::sort(byPing, byPing + count, PingSort);
	std::sort(bySlots, bySlots + count, SlotsSort);
	for (unsigned int i = 0; i < count; ++i)
	{
		const int score = count - i;
		byRank[i]->m_rankScore = score;
		byPing[i]->m_pingScore = score;
		bySlots[i]->m_slotsScore = score;
	}
	for (unsigned int i = 0; i < count; ++i)
	{
		const WeightingMatch& entry = entries[i];
		SumoNet::NetMatchFound* const match = entry.m_pMatch;
		match->m_unknown60 = entry.m_pingScore * kPingWeight + entry.m_rankScore * kRankWeight
			+ entry.m_slotsScore * kSlotsWeight;
		if (match->m_optionsState.GetRoundState() <SumoNet::NetMatchOptionsState::RoundState_Started)
		{
			match->m_unknown60 += kEarlyRoundBonus;
		}
	}
}
