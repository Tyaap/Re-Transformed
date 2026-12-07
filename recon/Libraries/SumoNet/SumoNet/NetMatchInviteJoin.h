#pragma once
#include "Libraries/Race/Source/SumoNetMatchSearch.h"
#include "NetMatch.h"

namespace SumoNet { class NetMatchSearch; }

namespace SumoNet {
class NetMatchInviteJoin
{
public:
    enum StateType { StateType_Idle = 0, StateType_Searching = 1, StateType_Joining = 2, StateType_Joined = 3, StateType_Failed = 4 };  // the values: the start (1), UpdateSearching (2 / 4), UpdateJoining (3 / 4), the destructor (0 idle / 3 joined); guessed names
    NetMatchInviteJoin(SumoNet::NetMatchesBlocked *blocked, SumoNet::NetMatch *match) : m_pBlocked(blocked), m_pMatch(match), m_state(StateType_Idle), m_error(0) {}
    ~NetMatchInviteJoin() { if (m_state != StateType_Idle && m_state != StateType_Joined) { m_pMatch->Reset(); } }
    void UpdateSearching();  // 0x00488850
    void UpdateJoining();  // 0x004888C0

    SumoNet::NetMatchesBlocked * m_pBlocked; // +0x0
    SumoNet::NetMatch * m_pMatch; // +0x4
    StateType m_state; // +0x8
    int m_error; // +0xC
    SumoNet::NetLocals m_locals; // +0x10
    SumoNet::NetMatchSearch m_search; // +0x118
};
}
