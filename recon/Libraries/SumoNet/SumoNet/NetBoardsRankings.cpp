#include "SlMemory/Common/SlMemory.h"
#include "SumoNetBoardsRankings.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"

namespace
{
	// SumoNet::NetBoardsReadLocals::m_state
	// Guessed: the names.
	enum
	{
		kRead_Finding = 1,
		kRead_Reading = 2,
		kRead_Failed = 4
	};
}

NetBoardsRankings::NetBoardsRankings()
{
	m_pMatch = 0;
	m_state = kState_Idle;
}

// the local players of the match are taken over (a guest does not count) and their records read
void NetBoardsRankings::Init(SumoNet::NetMatch* match, NetBoardsRankingsData* data)
{
	const int state = m_state;
	if ((state != kState_Failed && state >= kState_Reading &&
		(state == kState_Reading || (m_orderFlags & kFlag_OrderFinal) != 0)) ||
		!match->IsRunning() ||
		match->m_locals.IsGuest(0))
	{
		RaceNetDebugPrintf("NetBoardsRankings::Init error (1)\n");
		m_state = kState_Failed;
		return;
	}
	if (state == kState_Failed)
	{
		return;
	}
	for (int i = 0; i < match->m_locals.GetNumLocals(); ++i)
	{
		const SumoNet::NetLocalPlayer& player = match->m_locals.m_players[i];
		if (!match->m_locals.IsGuest(i) && !m_locals.Add(player.m_padIndex, false))
		{
			RaceNetDebugPrintf("NetBoardsRankings::Init error (2)\n");
			m_state = kState_Failed;
			return;
		}
	}
	m_pMatch = match;
	m_pData = data;
	m_state = kState_Reading;
	m_mode = 1;
	m_readIndex = 0;
	m_readUser.Read(m_locals, data, 1, 0);
	m_orderFlags &= ~static_cast<unsigned int>(kFlag_OrderChanged | kFlag_OrderFinal);
}

void NetBoardsRankings::Update()
{
	const int state = m_state;
	if (state == kState_Failed || state <= kState_Idle)
	{
		return;
	}
	if (state == kState_Running)
	{
		UpdateOrder();
		return;
	}
	if (!m_pMatch->IsRunning() || m_mode != 1)
	{
		RaceNetDebugPrintf("NetBoardsRankings::Update error (2)\n");
		m_state = kState_Failed;
		return;
	}
	if (state == kState_Reading)
	{
		UpdateRead();
	}
	else if (m_pMatch->AreRankedPlayersReady())
	{
		m_state = kState_Running;
	}
}

// the read finished: on to waiting for the other players
void NetBoardsRankings::UpdateRead()
{
	const int read = m_readUser.m_state;
	if (read == kRead_Failed)
	{
		RaceNetDebugPrintf("NetBoardsRankings::UpdateRead error (1)\n");
		m_state = kState_Failed;
		return;
	}
	if (read != kRead_Finding && read != kRead_Reading &&
		m_state != kState_Failed)
	{
		m_state = kState_Waiting;
	}
}

// a new order table: every team takes its place from it
void NetBoardsRankings::UpdateOrder()
{
	const unsigned int flags = m_orderFlags;
	if ((flags & kFlag_OrderFinal) != 0)
	{
		m_orderFlags = flags & ~static_cast<unsigned int>(kFlag_OrderChanged | kFlag_OrderFinal);
		const unsigned int count = flags >> kFlag_OrderCountShift & kFlag_OrderCountMask;
		for (int i = 0; i < static_cast<int>(count); ++i)
		{
			m_teams[m_order[i]].m_place = static_cast<short>(i);
		}
		m_orderFinished = 1;
	}
	else if ((flags & kFlag_OrderChanged) != 0)
	{
		m_orderFlags = flags & ~static_cast<unsigned int>(kFlag_OrderChanged);
		const unsigned int count = flags >> kFlag_OrderCountShift & kFlag_OrderCountMask;
		for (int i = 0; i < static_cast<int>(count); ++i)
		{
			m_teams[m_order[i]].m_place = static_cast<short>(i);
		}
	}
}

namespace SumoNet
{
	// in a started round: every player of the set-up is known and ready for the rankings, this
	// machine has one of them and at least two teams play
	bool NetMatch::AreRankedPlayersReady()
	{
		if (HasRoundStarted() == 0)
		{
			return false;
		}
		int counts[10] = {};
		bool mine = false;
		int teams = 0;
		for (int team = 0; team < 10; ++team)
		{
			bool used = false;
			for (int slot = 0; slot < 1; ++slot)
			{
				if (!m_setupState.m_characters[team][slot].IsInitialised() ||
					m_setupState.m_playerIds[team][slot].m_uData == 0)
				{
					continue;
				}
				const NetId id = m_setupState.m_playerIds[team][slot];
				const NetMatchPlayer* const player = GetPlayer(id);
				if (player == 0 || player->m_rankingsReady == 0)
				{
					return false;
				}
				if (m_pMyPeer->m_id.m_uData == (id.m_uData & kPeerIdMask))
				{
					mine = true;
				}
				++counts[team];
				if (!used)
				{
					++teams;
					used = true;
				}
			}
		}
		return mine && teams > 1;
	}
}
