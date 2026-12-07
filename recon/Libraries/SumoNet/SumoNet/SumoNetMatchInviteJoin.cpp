// Joining the match an invite names: the state (2 joining, 3 joined, 4 failed), the error (1 not
// found, 2 the join failed), and a search for the invited match (state 2 or 3 done, 4 failed; its
// first result is the match).
//
// Members are reached by offset.
#include "SlMemory/Common/SlMemory.h"
#include "NetMatch.h"
#include "NetMatchInviteJoin.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"

// the search done: join the match it found, or fail
void SumoNet::NetMatchInviteJoin::UpdateSearching()
{
	const int search = m_search.m_state;
	if (search == SumoNet::NetMatchSearch::State_Done)
	{
		RaceNetDebugPrintf("NetMatchInviteJoin::UpdateSearching error (1)\n");
		m_state = StateType_Failed;
		return;
	}
	if (search != SumoNet::NetMatchSearch::State_Qos && search != SumoNet::NetMatchSearch::State_Reading)
	{
		return;
	}
	if (m_search.m_foundCount != 0)
	{
		m_pMatch->Join(m_search.m_found[0].m_matchId, m_locals, 2);
		m_state = StateType_Joining;
		return;
	}
	RaceNetDebugPrintf("NetMatchInviteJoin::UpdateSearching error (2)\n");
	m_error = 1;
	m_state = StateType_Failed;
}

// the join followed through the match's state: in (3), or failed (none, 4 or 5)
void SumoNet::NetMatchInviteJoin::UpdateJoining()
{
	const SumoNet::NetMatch::StateType match = m_pMatch->m_state;
	if (match == SumoNet::NetMatch::StateType_Idle)
	{
		RaceNetDebugPrintf("NetMatchInviteJoin::UpdateJoining error (1)\n");
		m_state = StateType_Failed;
		return;
	}
	if (match == SumoNet::NetMatch::StateType_Error || match == SumoNet::NetMatch::StateType_Failed)
	{
		RaceNetDebugPrintf("NetMatchInviteJoin::UpdateJoining error (2)\n");
		m_state = StateType_Failed;
		m_error = 2;
		return;
	}
	if (match == SumoNet::NetMatch::StateType_Running)
	{
		m_state = StateType_Joined;
	}
}
