// Each update while the match runs compares the players of the last update with the match's
// peers: a notification for each one gone, new, back in the lobby or made host; then the list is
// taken again. A notification shows for 200 updates; the newest 16 are kept.
#include "SlMemory/Common/SlMemory.h"
#include "NetMatch.h"
#include "NetMatchPeer.h"
#include <string.h>
#include "NetManager.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "Libraries/SumoNet/SumoNet/NetId.h"

namespace SumoNet
{
	NetNotifications::NetNotifications()
	{
		Clear();
	}

	// the players of the last update no longer among the peers (but me)
	void NetNotifications::RemovePlayers(NetMatch* match)
	{
		for (unsigned int i = 0; i < m_numPlayers; ++i)
		{
			const Player& player = m_players[i];
			int peer = 0;
			while (peer < match->m_numPeers && player.m_id.m_uData != match->m_pPeers[peer]->m_id.m_uData)
			{
				++peer;
			}
			if (peer < match->m_numPeers || player.m_id.m_uData == match->m_pMyPeer->m_id.m_uData)
			{
				continue;
			}
			RaceNetDebugPrintf("RemovePlayers() m_bInSetup=%d, m_bLobbyReturn=%d\n", player.m_inSetup, !player.m_left);
			Add(!player.m_inSetup || player.m_left ? eNetNotifications_Left : eNetNotifications_LeftPlaying,
				player.m_name, player.m_id, player.m_slot);
		}
	}

	namespace
	{
		// the index of the last update's player with the id, or -1.
		inline int FindPlayer(const NetNotifications* notifications, unsigned short id)
		{
			for (unsigned int i = 0; i < notifications->m_numPlayers; ++i)
			{
				if (notifications->m_players[i].m_id.m_uData == id)
				{
					return i;
				}
			}
			return -1;
		}
	}

	// the peers (but me) with a name: one not in the last update has joined (unless it already
	// plays in the setup), one now leaving has gone back to the lobby
	void NetNotifications::AddPlayers(NetMatch* match)
	{
		for (int i = 0; i < match->m_numPeers; ++i)
		{
			NetMatchPeer* const peer = match->m_pPeers[i];
			if (peer == match->m_pMyPeer || peer->m_numPlayers <= 0 || strlen(peer->m_players[0].m_name) == 0)
			{
				continue;
			}
			const int index = FindPlayer(this, peer->m_id.m_uData);
			if (index != -1)
			{
				if (!m_players[index].m_left && peer->m_flags.m_lobbyReturn)
				{
					Add(eNetNotifications_ReturnedToLobby, peer->m_players[0].m_name, peer->m_id, m_players[index].m_slot);
				}
			}
			else if (!SumoNet::g_NetManager.GetMatch()->m_setupState.IsPeerPlayerPresent(peer))
			{
				Add(eNetNotifications_Joined, peer->m_players[0].m_name, peer->m_id, 0xFF);
			}
		}
	}

	// the host's machine, when it was not the host in the last update
	void NetNotifications::CheckHost(NetMatch* match)
	{
		for (unsigned int i = 0; i < m_numPlayers; ++i)
		{
			const Player& player = m_players[i];
			for (unsigned int j = 0; j < match->m_numPeers; ++j)
			{
				NetMatchPeer* const peer = match->m_pPeers[j];
				if (peer != 0 && peer->m_id.m_uData == (player.m_id.m_uData & kPeerIdMask))
				{
					if (peer == match->m_pHostPeer && !player.m_host)
					{
						Add(eNetNotifications_NewHost, peer->m_players[0].m_name, peer->m_id, player.m_slot);
					}
					break;
				}
			}
		}
	}

	// the peers with a name, for the next update
	void NetNotifications::UpdateStatus(NetMatch* match)
	{
		m_numPlayers = 0;
		for (int i = 0; i < match->m_numPeers; ++i)
		{
			NetMatchPeer* const peer = match->m_pPeers[i];
			if (peer->m_numPlayers <= 0 || strlen(peer->m_players[0].m_name) == 0)
			{
				continue;
			}
			m_players[m_numPlayers].m_id = peer->m_id;
			m_players[m_numPlayers].m_left = peer->m_flags.m_lobbyReturn;
			m_players[m_numPlayers].m_inSetup = match->m_setupState.IsPeerPlayerPresent(peer);
			m_players[m_numPlayers].m_host = match->m_pHostPeer == peer;
			if (m_players[m_numPlayers].m_inSetup)
			{
				int slot;
				int index;
				match->m_setupState.IsPlayer(peer->m_id, slot, index);
				m_players[m_numPlayers].m_slot = slot;
			}
			strncpy_s(m_players[m_numPlayers].m_name, sizeof(m_players[m_numPlayers].m_name), peer->m_players[0].m_name, sizeof(m_players[m_numPlayers].m_name));
			++m_numPlayers;
		}
	}

	void NetNotifications::Update()
	{
		for (int i = 0; i < MAX_NOTIFICATIONS; ++i)
		{
			if (m_notifications[i].m_timer != 0)
			{
				--m_notifications[i].m_timer;
			}
		}
		NetMatch* const match = SumoNet::g_NetManager.GetMatch();
		if (match == 0)
		{
			return;
		}
		if (!match->IsRunning())
		{
			return;
		}
		RemovePlayers(match);
		AddPlayers(match);
		CheckHost(match);
		UpdateStatus(match);
	}

	// the oldest dropped, the new one last
	void NetNotifications::Add(eNetNotifications type, const char* name, const NetId& id, unsigned char slot)
	{
		memcpy(&m_notifications[0], &m_notifications[1], sizeof(sNotification) * (MAX_NOTIFICATIONS - 1));
		++m_lastId;
		sNotification& added = m_notifications[MAX_NOTIFICATIONS - 1];
		added.m_id = m_lastId;
		added.m_type = type;
		added.m_timer = SHOW_TIME;
		added.m_playerId = id;
		added.m_slot = slot;
		strncpy_s(added.m_name, sizeof(added.m_name), name, sizeof(added.m_name));
		if (m_callback != 0)
		{
			m_callback(m_pCallbackData, &added);
		}
	}

	void NetNotifications::RegisterCallback(Callback callback, void* data)
	{
		m_callback = callback;
		m_pCallbackData = data;
	}
}
