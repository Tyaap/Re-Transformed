// The matches a search found: up to 50 (m_found, the count m_foundCount). A match on the blocked
// list is ignored; one already listed is updated in place (NetMatchFound's implicit assignment).
#include "SlMemory/Common/SlMemory.h"
#include "BitPacker.h"
#include "NetInPacket.h"
#include "Libraries/Race/Source/SumoNetMatchSearch.h"
#include "NetMatchesBlocked.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include <algorithm>
#include <string.h>

namespace
{
	const unsigned char kMaxFound = 50;

	// the found matches, highest weight first
	struct HigherWeightFirst
	{
		bool operator()(const SumoNet::NetMatchFound* a, const SumoNet::NetMatchFound* b) const
		{
			return a->m_weight > b->m_weight;
		}
	};
}

namespace SumoNet
{
	NetMatchFound::NetMatchFound()
	{
	}

	NetMatchFound::~NetMatchFound()
	{
	}

	void NetMatchSearch::AddMatchFound(const SumoNet::NetMatchFound& found)
	{
		if (m_foundCount == kMaxFound)
		{
			RaceNetDebugPrintf("NetMatchSearch::AddMatchFound - Warning no space for match found\n");
			return;
		}
		const SumoNet::NetMatchesBlocked* const blocked = m_pBlocked;
		if (blocked != 0 && blocked->IsBlocked(found.m_matchId))
		{
			return;
		}
		for (int i = 0; i < static_cast<int>(m_foundCount); ++i)
		{
			if (found.m_matchId.m_lobbyId == m_found[i].m_matchId.m_lobbyId)
			{
				m_found[i] = found;
				return;
			}
		}
		m_found[m_foundCount] = found;
		++m_foundCount;
	}

	// a new search: its filters, options, local players, blocked list and flag; nothing found yet
	void NetMatchSearch::InitDefaults(const SumoNet::NetLocals& locals)
	{
		m_locals = locals;
		m_filters.m_value = 1;
		m_filters.m_flags = 0;
		m_pBlocked = 0;
		m_foundCount = 0;
		m_optionsState.m_options.m_roundState = NetMatchOptionsState::RoundState_Idle;
		m_optionsState.m_options.m_levelOptions = 0;
		m_optionsState.m_options.m_countDown = 0;
		m_optionsState.m_options.m_matchMode = 0;
		m_optionsState.m_options.m_subMatchMode = 0;
		m_optionsState.m_options.m_difficulty = 0;
		m_optionsState.m_options.m_numRounds = 0;
		m_optionsState.m_options.m_roundNum = 0;
		m_optionsState.m_options.m_roundProgress = 0;
		m_optionsState.m_options.m_ranked = 0;
		m_optionsState.m_options.m_party = 1;
		m_optionsState.m_options.m_playerMax = 4;
		m_optionsState.m_options.m_privateMax = 0;
		m_optionsState.m_options.m_comMax = 0;
		m_optionsState.m_options.m_levelId = 0;
		m_optionsState.m_lobbyName[0] = '?';
		m_optionsState.m_lobbyName[1] = '\0';
		m_optionsState.m_options.m_randomSeed = 0;
	}

	void NetMatchSearch::InitCommon(const SumoNet::NetMatchFilters& filters, const SumoNet::NetMatchOptionsState& optionsState,
		const SumoNet::NetLocals& locals, const SumoNet::NetMatchesBlocked* pBlocked, bool primary)
	{
		m_filters = filters;
		m_optionsState = optionsState;
		m_locals = locals;
		m_primary = primary;
		m_pBlocked = pBlocked;
		m_foundCount = 0;
	}

	// a found match's options and the QoS numbers its host sent
	void NetMatchSearch::ReadQosPacket(SumoNet::NetInPacket& packet, SumoNet::NetMatchFound& found)
	{
		found.m_optionsState.Read(packet);
		found.m_qosLow = packet.Read(4);
		found.m_qosHigh = packet.Read(4);
		found.m_qosValue = static_cast<unsigned short>(packet.Read(16));
	}

	void NetMatchSearch::ReorderMatchesFound(SumoNet::NetMatchFound** order)
	{
		SumoNet::NetMatchFound copies[kMaxFound];
		const unsigned int count = m_foundCount;
		for (unsigned int i = 0; i < count; ++i)
		{
			copies[i] = *order[i];
		}
		for (unsigned int i = 0; i < count; ++i)
		{
			m_found[i] = copies[i];
		}
	}

	// The sort function weights the found matches through a list of pointers; the list is then sorted
	// by those weights and the matches take its order.
	void NetMatchSearch::WeightedSort(void (*sort)(SumoNet::NetMatchFound**, unsigned int))
	{
		if (sort == 0)
		{
			return;
		}
		const unsigned char count = m_foundCount;
		if (count <= 1)
		{
			return;
		}
		SumoNet::NetMatchFound* order[kMaxFound];
		memset(order, 0, sizeof(order));
		for (unsigned int i = 0; i < count; ++i)
		{
			order[i] = &m_found[i];
		}
		sort(order, count);
		std::sort(order, order + m_foundCount, HigherWeightFirst());
		ReorderMatchesFound(order);
	}

	NetMatchSearchSlot::~NetMatchSearchSlot()
	{
	}

	NetMatchSearch::NetMatchSearch()
	{
		m_flags &= ~kSearch_SocketOpen;
		m_foundCount = 0;
		m_state = 0;
		m_searchState = 0;
	}

	NetMatchSearch::~NetMatchSearch()
	{
	}
}
