#pragma once
// Hand-written (docs/Overrides.csv: hand). The ranked match search's sort:
// PerformWeighting (handed to NetMatchSearch::WeightedSort) weights the found matches and
// sorts them with the comparators below.
// Known: the class and comparator names (RankSort,
// PingSort, SlotsSort: static bool (WeightingMatch *, WeightingMatch *)) and that a WeightingMatch
// starts with the found match. Assumed: the member name. Not verified against the running game.
#include "SumoNetMatchFound.h"

class RankedMatchSort
{
public:
	// one found match being weighted
	struct WeightingMatch
	{
		SumoNet::NetMatchFound* m_pMatch;                         // +0x0
		int m_rankScore;                                            // +0x4
		int m_pingScore;                                            // +0x8
		int m_slotsScore;                                           // +0xC
	};

	static void PerformWeighting(SumoNet::NetMatchFound** matches, unsigned int count); // 0x008183A0
	static bool RankSort(WeightingMatch* a, WeightingMatch* b);     // 0x00817C20
	static bool PingSort(WeightingMatch* a, WeightingMatch* b);     // 0x00817CF0
	static bool SlotsSort(WeightingMatch* a, WeightingMatch* b);    // 0x00817D10
};
