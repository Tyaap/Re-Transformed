#pragma once
// SumoNet::NetNotifications (hand-written; the generator includes it for the class): the match's
// player notifications (a player joined, left, went back to the lobby, became the host) shown by
// the front end. Layout from the code; names from the original's symbols.
#include "NetId.h"
#include <string.h>

namespace SumoNet
{
	class NetMatch;

	// what a notification reports (the kind of the enum guessed: only ever passed by value)
	enum eNetNotifications
	{
		eNetNotifications_Joined = 0x1,
		eNetNotifications_LeftPlaying = 0x2,   // left while playing in the setup
		eNetNotifications_Left = 0x4,
		eNetNotifications_ReturnedToLobby = 0x10,
		eNetNotifications_NewHost = 0x20
	};

	struct sNotification
	{
		int m_id;                                               // numbered from 0
		eNetNotifications m_type;                               // +0x04
		char m_name[0x20];                                      // +0x08: the player's
		int m_timer;                                            // +0x28: updates left to show it
		NetId m_playerId;                                       // +0x2C
		unsigned char m_slot;                                   // +0x2E: 0xFF for none
	};

	class NetNotifications
	{
	public:
		enum
		{
			MAX_NOTIFICATIONS = 16,
			MAX_PLAYERS = 13,
			SHOW_TIME = 200
		};

		typedef void (*Callback)(void* data, sNotification* notification);

		// a player of the last update: whether they were leaving, playing in the setup (and
		// their slot), the host
		struct Player
		{
			char m_name[0x20];
			NetId m_id;                                         // +0x20
			unsigned char m_left : 1;                           // +0x22
			unsigned char m_inSetup : 1;
			unsigned char m_slot : 2;
			unsigned char m_host : 1;
			unsigned char _pad[0x1];
		};

		NetNotifications();                                     // 0x0047AD90
		~NetNotifications() {}

		void Clear()
		{
			m_lastId = -1;
			m_reserved = 0;
			m_numPlayers = 0;
			memset(m_notifications, 0, sizeof(m_notifications));
			memset(m_players, 0, sizeof(m_players));
			m_callback = 0;
			m_pCallbackData = 0;
		}
		void Update();                                          // 0x0047B2C0
		void Add(eNetNotifications type, const char* name, const NetId& id, unsigned char slot);   // 0x0047B340
		void RegisterCallback(Callback callback, void* data);   // 0x0047B3C0

		void RemovePlayers(NetMatch* match);                    // 0x0047AE00
		void AddPlayers(NetMatch* match);                       // 0x0047AF50
		void CheckHost(NetMatch* match);                        // 0x0047B080
		void UpdateStatus(NetMatch* match);                     // 0x0047B140

		int m_lastId;
		int m_reserved;                                           // +0x04: cleared only
		sNotification m_notifications[MAX_NOTIFICATIONS];       // +0x08: the newest last
		unsigned int m_numPlayers;                              // +0x308
		Player m_players[MAX_PLAYERS];                          // +0x30C
		Callback m_callback;                                    // +0x4E0: told of each new one
		void* m_pCallbackData;                                  // +0x4E4
	};
}
