#pragma once
#include "Libraries/Race/Source/SumoNetMatchSearch.h"
#include "NetMatch.h"

namespace SumoNet { class NetMatchSearch; }

namespace SumoNet
{
class NetQuickMatch
{
public:
	// guessed names
	enum StateType
	{
		StateType_Idle = 0,
		StateType_Searching = 1,
		StateType_Joining = 2,
		StateType_Hosting = 3,
		StateType_Done = 4,
		StateType_Failed = 5
	};
	void UpdateHosting();  // 0x004887F0
	void Init(const SumoNet::NetMatchFilters& filters, const SumoNet::NetMatchOptionsState& options, const SumoNet::NetLocals& locals);  // 0x004885F0
	void UpdateSearching();  // 0x004886F0
	void UpdateJoining();  // 0x00488780
	~NetQuickMatch()
	{
		if (m_state != StateType_Idle && m_state != StateType_Done && m_pMatch != 0)
		{
			m_pMatch->Reset();
		}
	}
	NetQuickMatch(SumoNet::NetMatchesBlocked* blocked, SumoNet::NetMatch* match);  // 0x00488530
	void Reset();  // 0x00488680

	SumoNet::NetMatchesBlocked* m_pBlocked; // +0x0
	SumoNet::NetMatch* m_pMatch; // +0x4
	StateType m_state; // +0x8
	char m_unknownC[0x4];
	SumoNet::NetLocals m_locals; // +0x10
	SumoNet::NetMatchFilters m_filters; // +0x118
	SumoNet::NetMatchOptionsState m_options; // +0x11C
	SumoNet::NetMatchSearch m_search; // +0x170
};
}
