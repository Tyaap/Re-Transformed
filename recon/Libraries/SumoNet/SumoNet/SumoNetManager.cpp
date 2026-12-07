// The network manager: flags (bit 0 online), the voice manager, the match, the party, an object told to
// reset (when it is set), the match search, the quick match, the match invite join, the blocked
// matches. A soft reset rebuilds the search, the quick match and the invite join that exist and,
// online, resets the voice manager, the party (when asked) and leaves the match.
// Members are reached by offset.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include "NetManager.h"
#include "NetMatch.h"
#include "NetMatchInviteJoin.h"
#include "Libraries/Race/Source/SumoNetMatchSearch.h"
#include "NetParty.h"
#include "NetPlay.h"
#include "NetQuickMatch.h"
#include "SumoNetVoiceManager.h"
#include "SumoNetTime.h"
#include <new>
#include <string.h>
#include "NetMatchesBlocked.h"
#include "NetEvents.h"
#include "SumoNetBoardsRankings.h"
#include "NetBandwidthStats.h"
#include <steam_api.h>
#include "NetTestBed.h"
#include "SlCore/Common/SlMemoryFunctions.h"
#include "Libraries/SumoNet/SumoNet/SumoNetSupport.h"

SumoNet::NetManager SumoNet::g_NetManager;                          // 0x00EC1A80

// No pointers yet, not online (the original calls it only from g_NetManager's initializer)
SumoNet::NetManager::NetManager()
{
	m_flags &= ~kFlag_Online;
	m_unknown34 = 0;
	m_pVoice = 0;
	m_pMatch = 0;
	m_pParty = 0;
	m_pPlay = 0;
	m_pMatchSearch = 0;
	m_pQuickMatch = 0;
	m_pMatchInviteJoin = 0;
	m_pMatchesBlocked = 0;
	m_pRankings = 0;
	m_pEvents = 0;
	m_pBandwidthStats = 0;
	m_pTestBed = 0;
	SumoNet::ClearNetTime();
}

// the session forgotten: released, the online flag and the objects cleared and the time stamp reset
void SumoNet::NetManager::ClearSession()
{
	Release();
	m_flags &= ~kFlag_Online;
	m_pVoice = 0;
	m_pMatch = 0;
	m_pParty = 0;
	m_pPlay = 0;
	m_pMatchSearch = 0;
	m_pQuickMatch = 0;
	m_pMatchInviteJoin = 0;
	m_pMatchesBlocked = 0;
	m_pRankings = 0;
	m_pEvents = 0;
	m_pBandwidthStats = 0;
	m_pTestBed = 0;
	SumoNet::ClearNetTime();
}

namespace
{
	const unsigned int kMatchesBlockedSize = 0x58;
	const unsigned int kEventsSize = 0x18;
}

void SumoNet::NetManager::SoftReset(bool resetParty)
{
	SumoNet::NetPlay* const play = m_pPlay;
	if (play != 0 && play->m_pMatch != 0)
	{
		play->Reset();
	}
	if (m_pMatchSearch != 0)
	{
		m_pMatchSearch->~NetMatchSearch();
		MemFree(m_pMatchSearch);
		m_pMatchSearch = 0;
		m_pMatchSearch = new (kMemAlloc) SumoNet::NetMatchSearch();
	}
	if (m_pQuickMatch != 0)
	{
		DestoryQuickMatch();
		m_pQuickMatch = new (kMemAlloc) SumoNet::NetQuickMatch(m_pMatchesBlocked, m_pMatch);
	}
	if (m_pMatchInviteJoin != 0)
	{
		DestoryMatchInviteJoin();
		CreateMatchInviteJoin();
	}
	if ((m_flags & kFlag_Online) != 0)
	{
		m_pVoice->Reset();
		if (resetParty)
		{
			m_pParty->Reset();
		}
		m_pMatch->Reset();
	}
	m_unknown38 = 0;
	SumoNet::ClearNetTime();
}

void SumoNet::NetManager::CreateMatchSearch()
{
	m_pMatchSearch = new (kMemAlloc) SumoNet::NetMatchSearch;
}

void SumoNet::NetManager::CreateMatchInviteJoin()
{
	m_pMatchInviteJoin = new (kMemAlloc) SumoNet::NetMatchInviteJoin(m_pMatchesBlocked, m_pMatch);
}

// The bandwidth statistics.
SumoNet::NetBandwidthSummary SumoNet::NetBandwidthSample::Summarise() const
{
	SumoNet::NetBandwidthSummary summary;
	summary.m_unknown4 = 0;
	summary.m_share[0] = 0.0f;
	summary.m_share[1] = 0.0f;
	summary.m_share[2] = 0.0f;
	summary.m_share[3] = 0.0f;
	summary.m_firstShare = 0.0f;
	const unsigned int first = m_bits[0];
	const unsigned int second = m_bits[1];
	const unsigned int third = m_bits[2];
	const unsigned int fourth = m_bits[3];
	summary.m_bytes = (m_bits[4] + first + second + third + fourth + 7) >> 3;
	if (summary.m_bytes == 0)
	{
		summary.m_bytes = 1;
	}
	const float inverse = 1.0f / static_cast<float>(summary.m_bytes);
	const float firstShare = static_cast<float>(first) * inverse;
	summary.m_share[0] = firstShare;
	summary.m_share[1] = static_cast<float>(second) * inverse;
	summary.m_share[2] = static_cast<float>(third) * inverse;
	summary.m_share[3] = static_cast<float>(fourth) * inverse;
	summary.m_firstShare = firstShare;
	return summary;
}

void SumoNet::NetBandwidthStats::NextSample()
{
	const SumoNet::NetBandwidthSummary summary = m_pCurrent->Summarise();
	m_peakBytes = summary.m_bytes > m_peakBytes ? summary.m_bytes : m_peakBytes;
	const unsigned int count = m_sampleCount + 1;
	m_sampleCount = count;
	m_pCurrent = &m_samples[count % 200];
}

// The manager's parts are made (voice, match, party, rankings, events, bandwidth statistics and the blocked matches)
// and it is marked as initialised. The game id keeps its low 24 bits under a top byte of 0x0C.
void SumoNet::NetManager::Initialise(int gameId)
{
	m_flags &= ~kFlag_PreUpdated;
	m_gameId = (static_cast<unsigned int>(gameId) & 0xFFFFFF) | 0x0C000000;
	m_pVoice = new (kMemAlloc) SumoNet::NetVoiceManager();
	m_pMatch = new (kMemAlloc) SumoNet::NetMatch();
	m_pParty = new (kMemAlloc) SumoNet::NetParty();
	SumoNet_UpdatePlatformOnline(this);
	SumoNet::NetMatchesBlocked* blocked = static_cast<SumoNet::NetMatchesBlocked*>(MemAlloc(kMatchesBlockedSize));
	if (blocked != 0)
	{
		memset(blocked->m_ids, 0, sizeof(blocked->m_ids));
		blocked->m_count = 0;
		blocked->m_dirty = 0;
	}
	m_pMatchesBlocked = blocked;
	m_pRankings = new (kMemAlloc) NetBoardsRankings();
	SumoNet::NetEvents* const events = static_cast<SumoNet::NetEvents*>(MemAlloc(kEventsSize));
	if (events != 0)
	{
		events->m_resetEvent = 0;
	}
	m_pEvents = events;
	SumoNet::NetBandwidthStats* const stats = static_cast<SumoNet::NetBandwidthStats*>(MemAlloc(sizeof(SumoNet::NetBandwidthStats)));
	if (stats != 0)
	{
		stats->m_sampleCount = 0;
		stats->m_peakBytes = 0;
		memset(stats->m_samples, 0, sizeof(stats->m_samples));
		stats->m_pCurrent = stats->m_samples;
		m_pBandwidthStats = stats;
	}
	else
	{
		m_pBandwidthStats = 0;
	}
	m_flags |= kFlag_Online;
}

// The quick match and the invite join go (a busy one leaves its match first) and are freed.
void SumoNet::NetManager::DestoryQuickMatch()
{
	SumoNet::NetQuickMatch* const quickMatch = m_pQuickMatch;
	if (quickMatch != 0)
	{
		quickMatch->~NetQuickMatch();
		MemFree(m_pQuickMatch);
		m_pQuickMatch = 0;
	}
}

void SumoNet::NetManager::DestoryMatchInviteJoin()
{
	SumoNet::NetMatchInviteJoin* const inviteJoin = m_pMatchInviteJoin;
	if (inviteJoin != 0)
	{
		inviteJoin->~NetMatchInviteJoin();
		MemFree(m_pMatchInviteJoin);
		m_pMatchInviteJoin = 0;
	}
}

void SumoNet::NetManager::Release()
{
	if (m_pQuickMatch != 0)
	{
		m_pQuickMatch->~NetQuickMatch();
		MemFree(m_pQuickMatch);
	}
	if (m_pMatchInviteJoin != 0)
	{
		m_pMatchInviteJoin->~NetMatchInviteJoin();
		MemFree(m_pMatchInviteJoin);
	}
	if (m_pMatchSearch != 0)
	{
		m_pMatchSearch->~NetMatchSearch();
		MemFree(m_pMatchSearch);
	}
	if (m_pTestBed != 0)
	{
		MemFree(m_pTestBed);
	}
	if ((m_flags & kFlag_Online) != 0)
	{
		m_pMatch->~NetMatch();
		MemFree(m_pMatch);
		m_pParty->~NetParty();
		MemFree(m_pParty);
		m_pVoice->~NetVoiceManager();
		MemFree(m_pVoice);
		MemFree(m_pMatchesBlocked);
		m_pRankings->~NetBoardsRankings();
		MemFree(m_pRankings);
		MemFree(m_pEvents);
		MemFree(m_pBandwidthStats);
	}
}

// The frame's update: the pre-update once (flag 2 is set when it is already done), then, online,
// the bandwidth sample cleared, the voice chat when a context is active, the play, the match, the
// party, the searches and joins, the rankings, Steam's callbacks, the bandwidth sample taken and
// the test bed (1 starting, 2 running, 4 idle).
void SumoNet::NetManager::Update()
{
	if ((m_flags & kFlag_PreUpdated) == 0)
	{
		if (m_pPlay != 0)
		{
			m_pPlay->PreUpdate();
		}
		if (m_pMatch != 0)
		{
			m_pMatch->PreUpdate();
		}
		if (m_pParty != 0)
		{
			m_pParty->Update();
		}
	}
	m_flags &= ~kFlag_PreUpdated;
	if ((m_flags & kFlag_Online) == 0)
	{
		return;
	}
	if (m_pBandwidthStats != 0)
	{
		SumoNet::NetBandwidthSample* const sample = m_pBandwidthStats->m_pCurrent;
		for (int i = 0; i < 5; ++i)
		{
			sample->m_bits[i] = 0;
		}
	}
	SumoNet::NetVoiceManager* const voice = m_pVoice;
	bool active = false;
	for (int i = 0; i < 3; ++i)
	{
		if ((voice->m_contexts[i].m_flags & SumoNet::NetVoiceManager::kContext_Active) != 0)
		{
			active = true;
		}
	}
	if (active)
	{
		voice->AddLocalVoice();
		voice->UpdateRemoteVoice();
		voice->UpdatePeers();
	}
	if (m_pPlay != 0)
	{
		m_pPlay->Update();
	}
	m_pMatch->Update();
	m_pParty->UpdateState();
	if (m_pMatchSearch != 0)
	{
		m_pMatchSearch->Update();
	}
	SumoNet::NetQuickMatch* const quickMatch = m_pQuickMatch;
	if (quickMatch != 0)
	{
		quickMatch->m_search.Update();
		switch (quickMatch->m_state)
		{
		case SumoNet::NetQuickMatch::StateType_Searching:
			quickMatch->UpdateSearching();
			break;
		case SumoNet::NetQuickMatch::StateType_Joining:
			quickMatch->UpdateJoining();
			break;
		case SumoNet::NetQuickMatch::StateType_Hosting:
			quickMatch->UpdateHosting();
			break;
		}
	}
	SumoNet::NetMatchInviteJoin* const inviteJoin = m_pMatchInviteJoin;
	if (inviteJoin != 0)
	{
		inviteJoin->m_search.Update();
		switch (inviteJoin->m_state)
		{
		case SumoNet::NetMatchInviteJoin::StateType_Searching:
			inviteJoin->UpdateSearching();
			break;
		case SumoNet::NetMatchInviteJoin::StateType_Joining:
			inviteJoin->UpdateJoining();
			break;
		}
	}
	m_pRankings->Update();
	if (m_platformOnline)
	{
		SteamAPI_RunCallbacks();
	}
	if (m_pBandwidthStats != 0)
	{
		m_pBandwidthStats->NextSample();
	}
	SumoNet::NetTestBed* const testBed = m_pTestBed;
	if (testBed != 0)
	{
		switch (testBed->m_state)
		{
		case SumoNet::NetTestBed::StateType_ReliableTestStartup:
			testBed->UpdateReliableTestStartup();
			break;
		case SumoNet::NetTestBed::StateType_ReliableTest:
			SumoNet::NetTestBed::UpdateReliableTest();
			break;
		case SumoNet::NetTestBed::StateType_Done:
			break;
		}
	}
}

// 0x004DDBA0 folded into RacerNetworkService::GetUIntTime on PC (identical code)
SumoNet::NetMatchesBlocked* SumoNet::NetManager::GetMatchesBlocked()
{
	return m_pMatchesBlocked;
}

// 0x00609E30 folded into SumoNet::NetMatch::GetErrorCode on PC (identical code)
SumoNet::NetVoiceManager* SumoNet::NetManager::GetVoiceManager()
{
	return m_pVoice;
}

// 0x00707470 folded into SeNodeBase::GetFileClassSize on PC (identical code)
SumoNet::NetMatch* SumoNet::NetManager::GetMatch()
{
	return m_pMatch;
}

// 0x008FF170 folded into CriMvEasyFileReaderMem::GetOpenStatus on PC (identical code)
SumoNet::NetEvents* SumoNet::NetManager::GetEvents()
{
	return m_pEvents;
}

// the manager's match search (many classes' getters of the same member are the same code as this
// one, among them Wwise's CAkSrcPhysModel::GetPluginParam).
SumoNet::NetMatchSearch* SumoNet::NetManager::GetMatchSearch()
{
	return m_pMatchSearch;
}
