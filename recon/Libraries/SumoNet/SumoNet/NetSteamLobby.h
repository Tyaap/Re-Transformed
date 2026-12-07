#pragma once
#include "steam_api.h"

class CSteamID;
struct LobbyChatUpdate_t;
struct LobbyCreated_t;
struct LobbyDataUpdate_t;
struct LobbyEnter_t;
namespace SumoNet { class NetMatch; }

namespace SumoNet {
class NetSteamLobby
{
public:
    // Guessed: the names (the old file-local consts). The lobby, in m_state.
    enum StateType { StateType_Idle = 0, StateType_Creating = 1, StateType_Joining = 2, StateType_InLobby = 3, StateType_Failed = 4 };
    NetSteamLobby();  // 0x0046FBB0
    ~NetSteamLobby();  // 0x0046FC70
    void Create(SumoNet::NetMatch *);  // 0x0046FD30
    void Join(CSteamID);  // 0x0046FDE0
    void Leave();  // 0x0046FE90
    void OnLobbyCreated(LobbyCreated_t *, bool);  // 0x0046FED0
    void OnLobbyEntered(LobbyEnter_t *, bool);  // 0x00470130
    void OnLobbyDataUpdate(LobbyDataUpdate_t *);  // 0x00470210
    void OnLobbyChatUpdate(LobbyChatUpdate_t *);  // 0x00470240
    // NetSteamLobby();  // 0x0046FBB0
    // ~NetSteamLobby();  // 0x0046FC70
    // Create(SumoNet::NetMatch*);  // 0x0046FD30
    // Join(CSteamID);  // 0x0046FDE0
    // Leave();  // 0x0046FE90
    // OnLobbyCreated(LobbyCreated_t*, bool);  // 0x0046FED0
    // OnLobbyEntered(LobbyEnter_t*, bool);  // 0x00470130
    // OnLobbyDataUpdate(LobbyDataUpdate_t*);  // 0x00470210
    // OnLobbyChatUpdate(LobbyChatUpdate_t*);  // 0x00470240

    StateType m_state; // +0x0
    SumoNet::NetMatch * m_pMatch; // +0x4
    unsigned long long m_lobbyId; // +0x8
    CCallResult<SumoNet::NetSteamLobby, LobbyEnter_t> m_enterResult; // +0x10
    CCallResult<SumoNet::NetSteamLobby, LobbyCreated_t> m_createResult; // +0x30
    CCallback<SumoNet::NetSteamLobby, LobbyDataUpdate_t, false> m_dataUpdate; // +0x50
    CCallback<SumoNet::NetSteamLobby, LobbyChatUpdate_t, false> m_chatUpdate; // +0x64
};
}
