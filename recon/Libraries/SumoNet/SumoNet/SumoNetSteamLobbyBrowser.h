#pragma once
// SumoNet::NetSteamLobbyBrowser (hand-written; the generator includes it for the class): the Steam lobby list a match
// search asks for (NetMatchSearch's, 0x50 bytes). The class name is from its Steam callbacks
// (CCallResult<NetSteamLobbyBrowser, LobbyMatchList_t>, CCallback<NetSteamLobbyBrowser, LobbyDataUpdate_t>); the member
// names are descriptive. Its functions (FreeLobbies and the others) are written as members.
#include "steam_api.h"
#include <vector>

class CSteamID;
struct LobbyDataUpdate_t;
struct LobbyMatchList_t;

namespace SumoNet
{
	class NetMatchOptionsState;
	class NetMatchId;
}

namespace SumoNet
{
	class NetSteamLobbyBrowser
	{
	public:
		enum State
		{
			State_Idle = 0,
			State_Requesting = 1,
			State_Done = 2,
			State_Failed = 3
		};

		// a listed lobby (0x50 bytes, from MemAlloc): its id, its name and its data (decoded).
		struct Lobby
		{
			CSteamID m_id;                                  // +0x00
			char m_name[0x40];                              // +0x08
			unsigned char* m_pData;                         // +0x48
			unsigned int m_dataSize;                        // +0x4C

			Lobby(const CSteamID& id) : m_pData(0), m_dataSize(0) { m_id = id; m_name[0] = 0; }
			CSteamID GetId() const { return m_id; }
			void FreeData();
		};

		NetSteamLobbyBrowser();                             // 0x0048A010
		~NetSteamLobbyBrowser();                            // 0x0048A080

		void FreeLobbies();                                 // 0x0048A310
		void Clear() { FreeLobbies(); m_state = State_Idle; }
		void RequestLobbies(const NetMatchOptionsState& options);   // 0x0048A140
		void RequestLobby(const NetMatchId& id);             // 0x0048A220
		void OnLobbyMatchList(LobbyMatchList_t* list, bool ioFailure);  // 0x0048A360
		void OnLobbyDataUpdate(LobbyDataUpdate_t* update);  // 0x0048A570

		int m_state;                                        // +0x00
		std::vector<Lobby*> m_lobbies;                     // +0x04
		CCallResult<NetSteamLobbyBrowser, LobbyMatchList_t> m_matchListResult;              // +0x18
		CCallback<NetSteamLobbyBrowser, LobbyDataUpdate_t, false> m_dataUpdateCallback;     // +0x38
	};
}
