#pragma once
#include "Libraries/Race/Source/SumoNetMatchSearch.h"
#include "NetMatch.h"

namespace SumoNet { class NetMatchSearch; }

namespace SumoNet {
class NetQuickMatch
{
public:
    enum StateType { StateType_Idle = 0, StateType_Searching = 1, StateType_Joining = 2, StateType_Hosting = 3, StateType_Done = 4, StateType_Failed = 5 };  // the values: Init (1), UpdateSearching (2 / 3), UpdateJoining / UpdateHosting (4 / 5), the destructor (0 idle / 4 done); guessed names
    void UpdateHosting();
    void Init(const SumoNet::NetMatchFilters &, const SumoNet::NetMatchOptionsState &, const SumoNet::NetLocals &);
    void UpdateSearching();
    void UpdateJoining();
    ~NetQuickMatch() { if (m_state != StateType_Idle && m_state != StateType_Done && m_pMatch != 0) { m_pMatch->Reset(); } }
    NetQuickMatch(SumoNet::NetMatchesBlocked*, SumoNet::NetMatch*);  // 0x00488530
    // Init(const SumoNet::NetMatchFilters&, const SumoNet::NetMatchOptionsState&, const SumoNet::NetLocals&);  // 0x004885F0
    void Reset();  // 0x00488680
    // UpdateSearching();  // 0x004886F0
    // UpdateJoining();  // 0x00488780
    // UpdateHosting();  // 0x004887F0

    SumoNet::NetMatchesBlocked * m_pBlocked; // +0x0
    SumoNet::NetMatch * m_pMatch; // +0x4
    StateType m_state; // +0x8
    char m_unknownC[0x4];
    SumoNet::NetLocals m_locals; // +0x10
    SumoNet::NetMatchFilters m_filters; // +0x118
    SumoNet::NetMatchOptionsState m_options; // +0x11C
    SumoNet::NetMatchSearch m_search; // +0x170
};
}
