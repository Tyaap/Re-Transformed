// The Steam lobby of a match (in its presence): created by the host, joined by the others, and left
// when done. The host names the lobby after its persona and tags it with the match mode, its id and
// the build's internal id, so the lobby browser can find it, and advertises it through its rich
// presence ("connect"). The member and chat updates are only logged.
#include "SlMemory/Common/SlMemory.h"
#include "NetMatch.h"
#include "NetMatchOptionsState.h"
#include "NetSteamLobby.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "Game/PcDx9/RaceApp_Platform.h"
#include <stdio.h>
#include <steam_api.h>

class CSteamID;
struct LobbyChatUpdate_t;
struct LobbyCreated_t;
struct LobbyDataUpdate_t;
struct LobbyEnter_t;

namespace
{
	const int kMaxMembers = 10;
	const unsigned int kLobbyTypeBase = 0x600;
}

namespace SumoNet
{
	NetSteamLobby::NetSteamLobby()
		: m_dataUpdate(this, &NetSteamLobby::OnLobbyDataUpdate),
		m_chatUpdate(this, &NetSteamLobby::OnLobbyChatUpdate)
	{
		m_pMatch = 0;
		m_state = StateType_Idle;
	}

	NetSteamLobby::~NetSteamLobby()
	{
		Leave();
	}

	// A public lobby for the match (unless one is being created already), and the rich presence saying so.
	void NetSteamLobby::Create(SumoNet::NetMatch* match)
	{
		m_pMatch = match;
		if (!m_createResult.IsActive())
		{
			const SteamAPICall_t call = SteamMatchmaking()->CreateLobby(k_ELobbyTypePublic, kMaxMembers);
			m_createResult.Set(call, this, &NetSteamLobby::OnLobbyCreated);
			m_state = StateType_Creating;
		}
		else
		{
			m_state = StateType_InLobby;
		}
		SteamFriends()->SetRichPresence("status", "Creating a lobby");
	}

	// The lobby joined; one already in only takes the new id.
	void NetSteamLobby::Join(CSteamID lobby)
	{
		if (m_state == StateType_InLobby)
		{
			RaceNetDebugPrintf("Moving from %llu to %llu\n", m_lobbyId, lobby.ConvertToUint64());
			m_lobbyId = lobby.ConvertToUint64();
			return;
		}
		const SteamAPICall_t call = SteamMatchmaking()->JoinLobby(lobby);
		m_enterResult.Set(call, this, &NetSteamLobby::OnLobbyEntered);
		m_state = StateType_Joining;
	}

	void NetSteamLobby::Leave()
	{
		if (m_state == StateType_InLobby)
		{
			SteamMatchmaking()->LeaveLobby(CSteamID(m_lobbyId));
			m_state = StateType_Idle;
		}
	}

	// The lobby created: its data set (name, match type, id, internal build), and the rich presence
	// that lets friends join it.
	void NetSteamLobby::OnLobbyCreated(LobbyCreated_t* result, bool ioFailure)
	{
		if (ioFailure || m_state != StateType_Creating || result->m_eResult != k_EResultOK)
		{
			m_state = StateType_Failed;
			return;
		}
		m_lobbyId = result->m_ulSteamIDLobby;
		m_state = StateType_InLobby;

		char value[256];
		_snprintf(value, sizeof(value), "%s's lobby", SteamFriends()->GetPersonaName());
		SteamMatchmaking()->SetLobbyData(CSteamID(m_lobbyId), "name", value);
		RaceNetDebugPrintf("Lobby Name:%s\n", value);
		_snprintf(value, sizeof(value), "%d", m_pMatch->GetOptionsState()->GetMatchMode() + kLobbyTypeBase);
		SteamMatchmaking()->SetLobbyData(CSteamID(m_lobbyId), "type", value);
		RaceNetDebugPrintf("Lobby Type:%s\n", value);
		_snprintf(value, sizeof(value), "%llu", m_lobbyId);
		SteamMatchmaking()->SetLobbyData(CSteamID(m_lobbyId), "lobbyid", value);
		RaceNetDebugPrintf("Lobby ID:%s\n", value);
		SteamMatchmaking()->SetLobbyData(CSteamID(m_lobbyId), "internal", g_RaceApp_InternalId[0] != 0 ? g_RaceApp_InternalId : "live");

		const int members = SteamMatchmaking()->GetNumLobbyMembers(CSteamID(m_lobbyId));
		for (int index = 0; index < members; ++index)
		{
			const CSteamID member = SteamMatchmaking()->GetLobbyMemberByIndex(CSteamID(m_lobbyId), index);
			SteamFriends()->GetFriendPersonaName(member);
		}

		char connect[128];
		_snprintf(connect, sizeof(connect), "+connect_lobby %llu", m_lobbyId);
		SteamFriends()->SetRichPresence("connect", connect);
	}

	// The lobby entered: its id taken and its members logged.
	void NetSteamLobby::OnLobbyEntered(LobbyEnter_t* result, bool ioFailure)
	{
		if (ioFailure || m_state != StateType_Joining || result->m_EChatRoomEnterResponse != k_EChatRoomEnterResponseSuccess)
		{
			m_state = StateType_Failed;
			return;
		}
		m_lobbyId = result->m_ulSteamIDLobby;
		m_state = StateType_InLobby;
		const int members = SteamMatchmaking()->GetNumLobbyMembers(CSteamID(m_lobbyId));
		for (int index = 0; index < members; ++index)
		{
			const CSteamID member = SteamMatchmaking()->GetLobbyMemberByIndex(CSteamID(m_lobbyId), index);
			const char* const name = SteamFriends()->GetFriendPersonaName(member);
			RaceNetDebugPrintf("MEMBER: %s (%016llx)\n", name, member.ConvertToUint64());
		}
	}

	void NetSteamLobby::OnLobbyDataUpdate(LobbyDataUpdate_t* update)
	{
		if (m_lobbyId == update->m_ulSteamIDLobby)
		{
			RaceNetDebugPrintf("Data Updated\n");
		}
	}

	// A member's change in this lobby logged: who made it, to whom, and what.
	void NetSteamLobby::OnLobbyChatUpdate(LobbyChatUpdate_t* update)
	{
		if (update->m_ulSteamIDLobby != m_lobbyId)
		{
			return;
		}
		const char* const changed = SteamFriends()->GetFriendPersonaName(CSteamID(update->m_ulSteamIDUserChanged));
		const char* const maker = SteamFriends()->GetFriendPersonaName(CSteamID(update->m_ulSteamIDMakingChange));
		if (update->m_rgfChatMemberStateChange & k_EChatMemberStateChangeEntered)
		{
			RaceNetDebugPrintf("%s (%016llx): %s (%016llx) has entered\n", maker, update->m_ulSteamIDMakingChange, changed, update->m_ulSteamIDUserChanged);
		}
		if (update->m_rgfChatMemberStateChange & k_EChatMemberStateChangeLeft)
		{
			RaceNetDebugPrintf("%s (%016llx): %s (%016llx) has left\n", maker, update->m_ulSteamIDMakingChange, changed, update->m_ulSteamIDUserChanged);
		}
		if (update->m_rgfChatMemberStateChange & k_EChatMemberStateChangeDisconnected)
		{
			RaceNetDebugPrintf("%s (%016llx): %s (%016llx) has disconnected\n", maker, update->m_ulSteamIDMakingChange, changed, update->m_ulSteamIDUserChanged);
		}
		if (update->m_rgfChatMemberStateChange & k_EChatMemberStateChangeKicked)
		{
			RaceNetDebugPrintf("%s (%016llx): %s (%016llx) has kicked\n", maker, update->m_ulSteamIDMakingChange, changed, update->m_ulSteamIDUserChanged);
		}
		if (update->m_rgfChatMemberStateChange & k_EChatMemberStateChangeBanned)
		{
			RaceNetDebugPrintf("%s (%016llx): %s (%016llx) has banned\n", maker, update->m_ulSteamIDMakingChange, changed, update->m_ulSteamIDUserChanged);
		}
	}
}
