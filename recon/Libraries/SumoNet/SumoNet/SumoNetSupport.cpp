// Small helpers, written here as free functions with the object as an argument. The match setup state
// flags its ten players (bit 0 present) and their human pads (a short each).
#include "SlMemory/Common/SlMemory.h"
#include "SumoNetSupport.h"
#include "SumoNetBoardsRankings.h"
#include "SlCore/Common/MemAllocNew.h"
#include "BitPacker.h"
#include "NetCallback.h"
#include "NetId.h"
#include "NetInPacket.h"
#include "NetLocals.h"
#include "NetManager.h"
#include "NetMatch.h"
#include "NetMatchPeer.h"
#include "NetMatchPlayer.h"
#include "NetMatchSetupState.h"
#include "NetMatchState.h"
#include "NetSteamServer.h"
#include "SumoNetTime.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "SumoNetCoalescePacket.h"
#include "SumoNetVoicePeer.h"
#include "SumoNetVoiceSteam.h"
#include "steam_api.h"
#include "SumoNetBoardsRecord.h"
#include "NetEvents.h"
#include "NetOutPacket.h"
#include "NetParty.h"
#include "NetPartyPeer.h"
#include "NetTestBedCounters.h"
#include "Libraries/Race/Source/SumoNetMatchSearch.h"
#include "NetQuickMatch.h"
#include "SumoNetMatchId.h"
#include "NetMatchesBlocked.h"
#include "SumoNetSizedOutPacket.h"
#include "SumoNetPacketManagerClasses.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "SlCore/Common/SlMemoryFunctions.h"
#include "SumoNetMatchPeer.h"
#include "Game/PcDx9/RaceApp_Platform.h"
#include <windows.h>
#include <new>
#include <string.h>
#include <stdio.h>

class CSteamID;
struct LobbyDataUpdate_t;
struct LobbyMatchList_t;
namespace SumoNet { class NetPlay; }

NetBoardsRankingsData g_SumoNet_RankingsData;  // 0x00EC0778
SumoPlatform* g_SumoPlatform_Instance;  // 0x00E9A968
char g_SumoNet_Base64Alphabet[64] =
{
	65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80,
	81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 97, 98, 99, 100, 101, 102,
	103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114, 115, 116, 117, 118,
	119, 120, 121, 122, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 43, 47,
}; // 0x00BC0618

signed char g_SumoNet_Base64Values[256] = {
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, 62, -1, -1, -1, 63,
	52, 53, 54, 55, 56, 57, 58, 59,
	60, 61, -1, -1, -1, -1, -1, -1,
	-1, 0, 1, 2, 3, 4, 5, 6,
	7, 8, 9, 10, 11, 12, 13, 14,
	15, 16, 17, 18, 19, 20, 21, 22,
	23, 24, 25, -1, -1, -1, -1, -1,
	-1, 26, 27, 28, 29, 30, 31, 32,
	33, 34, 35, 36, 37, 38, 39, 40,
	41, 42, 43, 44, 45, 46, 47, 48,
	49, 50, 51, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1
};  // 0x00BC0658

// a net error: state 5, and error 4 for a presence that was refused (7)
void SumoNetMatch_OnNetError(SumoNet::NetMatch* match, const char* message)
{
	RaceNetDebugPrintf("NetError: (%s)\n", message);
	match->m_state = SumoNet::NetMatch::StateType_Error;
	if (match->m_presence.m_state == SumoNet::NetMatchPresence::StateType_Refused)
	{
		match->m_errorCode = 4;
	}
}

// the rankings started for a ranked match in match mode 0
namespace SumoNet
{
	void NetMatch::InitRankings()
	{
		if (m_optionsState.m_options.m_matchMode == 0 && m_optionsState.m_options.m_ranked != 0)
		{
			SumoNet::g_NetManager.m_pRankings->Init(this, &g_SumoNet_RankingsData);
		}
	}

	// a peer's data packet read; its voice set up again when it is new (status 1) or its player
	// count changed
	void NetMatch::PeerDataCB(int, SumoNet::NetInPacket& packet, void* peerData, void*)
	{
		SumoNet::NetMatchPeer* const peer = static_cast<SumoNet::NetMatchPeer*>(peerData);
		const int previous = peer->m_numPlayers;
		peer->ReadPeerData(&packet);
		if (peer->m_status == SumoNet::NetMatchPeer::kStatus_Joining || previous != peer->m_numPlayers)
		{
			NetMatchPeer_UpdateVoice(peer);
		}
	}

	// my peer's data changed: sent to every peer on channel 1
	void NetMatch::LocalPeerDataChangedCB(const SumoNet::NetOutPacket& packet, void* match)
	{
		static_cast<SumoNet::NetMatch*>(match)->m_packetManager.BroadcastReliable(packet, 1, SumoNet::NetReliable::PriorityType_Default, 0, 0);
	}
}

int SumoNet_GetMessageType8()
{
	return 8;
}

// Steam's callback entry (CCallbackBase::Run(void*)): the handler called on its object with the data
namespace SumoNet
{
	void NetCallback::Call(void* data)
	{
		m_pfnHandler(m_pObject, data);
	}
}

// equal when the initialised flags agree and the player ids are equal
bool SumoNet::NetCharacter::operator==(const SumoNet::NetCharacter& other) const
{
	if (m_initialised == other.m_initialised)
	{
		return m_playerId == other.m_playerId;
	}
	return false;
}

// no locals to start with
namespace SumoNet
{
	NetLocals::NetLocals()
	{
		m_count = 0;
	}

	const SumoNet::NetCharacter& NetMatchPlayer::GetCharacter() const
	{
		return m_character;
	}

	bool NetMatchPlayer::IsReady() const
	{
		return m_character.IsInitialised();
	}

	int NetMatchPlayer::get_vote() const
	{
		return m_iVote - 1;
	}

	// the players (ten, one local each) with a character
	int NetMatchSetupState::GetTotalPlayerNumber() const
	{
		int count = 0;
		for (int i = 0; i < 10; ++i)
		{
			for (int j = 0; j < 1; ++j)
			{
				if (m_characters[i][j].IsInitialised())
				{
					++count;
				}
			}
		}
		return count;
	}

	int NetMatchSetupState::GetHumanPlayerNumber() const
	{
		int count = 0;
		for (int i = 0; i < 10; ++i)
		{
			for (int j = 0; j < 1; ++j)
			{
				if (m_characters[i][j].IsInitialised() && m_playerIds[i][j].m_uData != 0)
				{
					++count;
				}
			}
		}
		return count;
	}

	void ResetNetTime()
	{
		g_uNetStartTime = GetNetUtcTime();
	}

	NetBoardsRankingsData* NetManager::GetRankingsData()
	{
		return &g_SumoNet_RankingsData;
	}
}

// a voice peer: a free channel when one of PEER's part user flags and one of the users' own flags for PEER are both
// clear
bool SumoNetVoice_HasFreeChannel(const SumoNet::NetVoicePeer* voice, int peer)
{
	const int count = voice->m_numUsers;
	for (int i = 0; i < count; ++i)
	{
		if ((voice->m_parts[peer].m_users[i] & SumoNet::NetVoicePeer::kVoice_Silent) == 0)
		{
			for (int j = 0; j < count; ++j)
			{
				if ((voice->m_users[j].m_flags[peer] & SumoNet::NetVoicePeer::kVoice_Silent) == 0)
				{
					return true;
				}
			}
			return false;
		}
	}
	return false;
}

// the {user, part} voice flag headers to the end of the packet: a known user's flag
// byte for the part is stored, and the part's pending voice dropped when no channel is free for
// it any more; an unknown user is an error unless the header is the empty one (1)
namespace SumoNet
{
	bool NetVoicePeer::ReadVoiceFlags(SumoNet::NetInPacket& packet)
	{
		bool ok = true;
		while (packet.GetBitsLeft() >= 16)  // the original goes on until exactly the end, which an odd size steps over
		{
			unsigned short header;
			packet.ReadBytes(reinterpret_cast<unsigned char*>(&header), sizeof(header));
			const int user = (header >> 12) & 3;
			const unsigned int part = header >> 14;
			if (user < m_numUsers)
			{
				m_users[user].m_flags[part] = static_cast<unsigned char>(header);
				if (m_parts[part].m_numBytes != 0 && !SumoNetVoice_HasFreeChannel(this, part))
				{
					m_parts[part].m_numBytes = 0;
				}
			}
			else if ((header & 0xFFF) != 1)
			{
				ok = false;
			}
		}
		return ok;
	}
}

// a received packet: the 16-bit length of the game data, the game data, then the voice data
SumoNet::NetInCoalescePacket::NetInCoalescePacket(const unsigned char* data, int size) : SumoNet::NetInPacket(data, size, true)
{
	// not in the original: the limits, a packet that is too short or says it holds more than it does
	const int most = size > 2 ? size - 2 : 0;
	int header = Read(16);
	if (header > most)
	{
		header = most;
	}
	const int voice = most - header;
	DiscardBits(GetBitsLeft());
	Reset();
	Init(data + 2, header, true);
	m_voice.Init(data + 2 + header, voice, true);
}

// the next sub-packet: a 6 bit type, a 2 bit size class, the length in that class's bits (plus the class's minimum),
// then the data, which the sub-packet covers
bool SumoNet::NetInCoalescePacket::RemovePacket(int& type, SumoNet::NetInPacket& packet)
{
	if (GetBitsLeft() >= 8)
	{
		type = Read(6);
		const int sizeClass = Read(2);
		const int length = Read(SumoNet::NetCoalescePacket::SIZE_BITS[sizeClass]);
		int minimum = 0;
		if (sizeClass != 0)
		{
			minimum = SumoNet::NetCoalescePacket::GetMaxSize(sizeClass - 1) + 1;
		}
		if (length + minimum > GetBitsLeft())  // not in the original: the test
		{
			DiscardBits(GetBitsLeft());
			return false;
		}
		packet.Init(*this, length + minimum);
		DiscardBits(length + minimum);
		return true;
	}
	return false;
}

// whether the platform reports the user online, the platform made on first use
void SumoNet_UpdatePlatformOnline(SumoNet::NetManager* manager)
{
	if (g_SumoPlatform_Instance == 0)
	{
		g_SumoPlatform_Instance = new SumoPlatform();
	}
	manager->m_platformOnline = g_SumoPlatform_Instance->m_pPlatform->m_online == 1;
}

// the data as base64 text, in memory from MemAlloc
char* SumoNet_Base64Encode(const unsigned char* data, unsigned int length)
{
	const int textLength = ((length + 2) / 3) * 4;
	char* const text = static_cast<char*>(MemAlloc(textLength + 1));
	if (text == 0)
	{
		return 0;
	}
	char* out = text;
	for (unsigned int i = 0; i < length;)
	{
		const unsigned int a = data[i++];
		const unsigned int b = i < length ? data[i++] : 0;
		const unsigned int c = i < length ? data[i++] : 0;
		const unsigned int triple = (a << 16) | (b << 8) | c;
		out[0] = g_SumoNet_Base64Alphabet[triple >> 18];
		out[1] = g_SumoNet_Base64Alphabet[(triple >> 12) & 0x3F];
		out[2] = g_SumoNet_Base64Alphabet[(triple >> 6) & 0x3F];
		out[3] = g_SumoNet_Base64Alphabet[triple & 0x3F];
		out += 4;
	}
	if (length % 3 != 0)
	{
		for (int pad = 3 - length % 3; pad != 0; --pad)
		{
			text[textLength - (3 - length % 3) + pad - 1] = '=';
		}
	}
	text[textLength] = '\0';
	return text;
}

// base64 text as bytes (their count left in LENGTH), in memory from MemAlloc; none when the
// text's length is not a multiple of 4
unsigned char* SumoNet_Base64Decode(const char* text, unsigned int* length)
{
	const unsigned int textLength = static_cast<unsigned int>(strlen(text));
	if ((textLength & 3) != 0 || textLength == 0)  // not in the original: the test for no text
	{
		*length = 0;
		return 0;
	}
	*length = textLength * 3 >> 2;
	if (text[textLength - 1] == '=')
	{
		--*length;
	}
	if (text[textLength - 2] == '=')
	{
		--*length;
	}
	unsigned char* const data = static_cast<unsigned char*>(MemAlloc(*length));
	if (data == 0)
	{
		return 0;
	}
	unsigned int out = 0;
	// (the original indexes the table with the plain char, which is before it for one above 0x7F)
	for (unsigned int i = 0; i < textLength;)
	{
		const int a = text[i] == '=' ? 0 : g_SumoNet_Base64Values[static_cast<unsigned char>(text[i])];
		++i;
		const int b = text[i] == '=' ? 0 : g_SumoNet_Base64Values[static_cast<unsigned char>(text[i])];
		++i;
		const int c = text[i] == '=' ? 0 : g_SumoNet_Base64Values[static_cast<unsigned char>(text[i])];
		++i;
		const int d = text[i] == '=' ? 0 : g_SumoNet_Base64Values[static_cast<unsigned char>(text[i])];
		++i;
		const unsigned int quad = (((((a << 6) + b) << 6) + c) << 6) + d;
		if (out < *length)
		{
			data[out++] = static_cast<unsigned char>(quad >> 16);
			if (out < *length)
			{
				data[out++] = static_cast<unsigned char>(quad >> 8);
				if (out < *length)
				{
					data[out++] = static_cast<unsigned char>(quad);
				}
			}
		}
	}
	return data;
}

namespace
{
	// the rest of a packet as a value (none when it is empty) added to a statistics entry
	void RecordStatistic(NetTestBedCounters& counters, SumoNet::NetInPacket& packet)
	{
		const int bits = packet.GetBitsLeft();
		int value = 0;
		if (bits != 0)
		{
			unsigned int read;
			SumoNet::BitPacker::UnPackBits(&read, bits, packet.m_pData, packet.m_bitStart + packet.m_bitPos);
			packet.m_bitPos += bits;
			value = static_cast<int>(read);
		}
		++counters.m_received;
		if (counters.m_id)
		{
			counters.m_in += counters.m_received * value;
			return;
		}
		counters.m_in += value;
	}
}

// the invite is for another match than the one joined
namespace SumoNet
{
	bool NetEvents::IsMatchInviteIdChanged() const
	{
		bool changed = true;
		if (SumoNet::g_NetManager.GetMatch()->IsRunning())
		{
			const SumoNet::NetMatchId invite = m_inviteMatchId;
			const SumoNet::NetMatchId current = SumoNet::g_NetManager.GetMatch()->m_presence.m_hostId;
			changed = !(invite == current);
		}
		return changed;
	}

	// the reset event was handled
	void NetEvents::ClearResetEvent()
	{
		m_resetEvent = 0;
	}
}

void SumoNetStats_RecordReceived(int type, SumoNet::NetInPacket& packet, void*, void*)
{
	RecordStatistic(g_NetTestBed_Reliable[type], packet);
}

void SumoNetStats_RecordSent(int type, SumoNet::NetInPacket& packet, void*, void*)
{
	RecordStatistic(g_NetTestBed_Unreliable[type - 1], packet);
}

// the search stopped: the sockets closed, the lobby list freed and the matches found forgotten
namespace SumoNet
{
	void NetMatchSearch::Reset()
	{
		m_flags &= ~1;
		m_socket0.Clear();
		m_socket1.Clear();
		m_lobbyBrowser.Clear();
		m_foundCount = 0;
		m_state = State_Idle;
		m_searchState = 0;
	}

	// the lobby browser's progress: lobbies are read as they arrive, then the found matches' quality of
	// service follows their lobbies' data. State 4 is the end, a browser failure goes there at once.
	void NetMatchSearch::Update()
	{
		if (m_lobbyBrowser.m_state == SumoNet::NetSteamLobbyBrowser::State_Failed)
		{
			m_state = State_Done;
		}
		const int state = m_state;
		if (state == State_Done || state <= State_Idle)
		{
			return;
		}
		if (state > State_Reading)
		{
			if (state == State_Qos)
			{
				UpdateFoundQos();
			}
			return;
		}
		if (m_lobbyBrowser.m_lobbies.size() > 0)
		{
			m_state = State_Reading;
			ReadLobbies();
			return;
		}
		if (m_lobbyBrowser.m_state == SumoNet::NetSteamLobbyBrowser::State_Done)
		{
			m_state = State_Qos;
			m_flags &= ~1;
			m_socket0.Clear();
			m_socket1.Clear();
		}
		ReadLobbies();
	}

	void NetMatchSearch::ReadLobbies()
	{
		for (unsigned int i = m_lobbiesRead; i < m_lobbyBrowser.m_lobbies.size(); ++i)
		{
			const SumoNet::NetSteamLobbyBrowser::Lobby* const lobby = m_lobbyBrowser.m_lobbies[i];
			SumoNet::NetMatchFound found;
			if (lobby->m_pData != 0)
			{
				SumoNet::NetInPacket packet;
				packet.m_numBits = lobby->m_dataSize * 8;
				packet.m_bitStart = 0;
				packet.m_bitPos = 0;
				packet.m_pData = lobby->m_pData;
				ReadQosPacket(packet, found);
			}
			found.m_matchId.m_lobbyId = lobby->m_id.ConvertToUint64();
			AddMatchFound(found);
			++m_lobbiesRead;
		}
	}

	void NetMatchSearch::UpdateFoundQos()
	{
		for (unsigned int i = 0; i < m_lobbyBrowser.m_lobbies.size(); ++i)
		{
			const SumoNet::NetSteamLobbyBrowser::Lobby* const lobby = m_lobbyBrowser.m_lobbies[i];
			for (int j = 0; j < static_cast<int>(m_foundCount); ++j)
			{
				SumoNet::NetMatchFound& found = m_found[j];
				if (found.m_matchId.m_lobbyId == lobby->m_id.ConvertToUint64() && lobby->m_pData != 0)
				{
					SumoNet::NetInPacket packet;
					packet.m_numBits = lobby->m_dataSize * 8;
					packet.m_bitStart = 0;
					packet.m_bitPos = 0;
					packet.m_pData = lobby->m_pData;
					ReadQosPacket(packet, found);
				}
			}
		}
	}

	// searching: past the idle state and before the lobbies are read
	bool NetMatchSearch::IsSearching() const
	{
		return m_state > State_Idle && m_state < State_Reading;
	}

	//  resets the search and the match it was in (unless idle or done)
	void NetQuickMatch::Reset()
	{
		m_search.Reset();
		const StateType state = m_state;
		if (state != StateType_Idle && state != StateType_Done && m_pMatch != 0)
		{
			m_pMatch->Reset();
		}
		m_state = StateType_Idle;
	}

	//  hosting ends when the match does (failed) or runs (done)
	void NetQuickMatch::UpdateHosting()
	{
		if (m_pMatch->m_state == SumoNet::NetMatch::StateType_Idle)
		{
			RaceNetDebugPrintf("NetQuickMatch::UpdateHosting error 1\n");
			m_state = StateType_Failed;
			return;
		}
		const SumoNet::NetMatch::StateType state = m_pMatch->m_state;
		if (state == SumoNet::NetMatch::StateType_Error || state == SumoNet::NetMatch::StateType_Failed)
		{
			RaceNetDebugPrintf("NetQuickMatch::UpdateHosting error 2\n");
			m_state = StateType_Failed;
			return;
		}
		if (state == SumoNet::NetMatch::StateType_Running)
		{
			m_state = StateType_Done;
		}
	}

	// a lobby's data freed
	inline void NetSteamLobbyBrowser::Lobby::FreeData()
	{
		if (m_pData != 0)
		{
			MemFree(m_pData);
			m_pData = 0;
			m_dataSize = 0;
		}
	}

	//  every listed lobby freed, and the list emptied
	void NetSteamLobbyBrowser::FreeLobbies()
	{
		for (unsigned int i = 0; i < m_lobbies.size(); ++i)
		{
			m_lobbies[i]->FreeData();
			MemFree(m_lobbies[i]);
		}
		// not in the original: the list keeps the freed lobbies until the next answer from Steam, so the next search frees
		// them again and a search or a lobby's data arriving before that answer reads them
		m_lobbies.clear();
	}

	//  no list yet; lobby data updates arrive at OnLobbyDataUpdate
	NetSteamLobbyBrowser::NetSteamLobbyBrowser()
		: m_dataUpdateCallback(this, &NetSteamLobbyBrowser::OnLobbyDataUpdate)
	{
		m_state = 0;
	}

	// the listed lobbies freed (the Steam callbacks unregister themselves)
	NetSteamLobbyBrowser::~NetSteamLobbyBrowser()
	{
		FreeLobbies();
	}

	// the lobbies of the match mode; the result arrives at OnLobbyMatchList
	void NetSteamLobbyBrowser::RequestLobbies(const NetMatchOptionsState& options)
	{
		if (m_state == State_Requesting)
		{
			return;
		}
		m_state = State_Requesting;
		FreeLobbies();
		SteamMatchmaking()->AddRequestLobbyListNumericalFilter("type", options.m_options.m_matchMode + 0x600, k_ELobbyComparisonEqual);
		if (g_RaceApp_InternalId[0] != '\0')
		{
			SteamMatchmaking()->AddRequestLobbyListStringFilter("internal", g_RaceApp_InternalId, k_ELobbyComparisonEqual);
		}
		else
		{
			SteamMatchmaking()->AddRequestLobbyListStringFilter("internal", "live", k_ELobbyComparisonEqual);
		}
		SteamMatchmaking()->AddRequestLobbyListDistanceFilter(k_ELobbyDistanceFilterDefault);
		m_matchListResult.Set(SteamMatchmaking()->RequestLobbyList(), this, &NetSteamLobbyBrowser::OnLobbyMatchList);
	}

	// the one lobby of the match id, anywhere in the world
	void NetSteamLobbyBrowser::RequestLobby(const NetMatchId& id)
	{
		if (m_state == State_Requesting)
		{
			return;
		}
		m_state = State_Requesting;
		FreeLobbies();
		if (g_RaceApp_InternalId[0] != '\0')
		{
			SteamMatchmaking()->AddRequestLobbyListStringFilter("internal", g_RaceApp_InternalId, k_ELobbyComparisonEqual);
		}
		char text[256];
		_snprintf(text, sizeof(text), "%llu", id.m_lobbyId);
		SteamMatchmaking()->AddRequestLobbyListStringFilter("lobbyid", text, k_ELobbyComparisonEqual);
		SteamMatchmaking()->AddRequestLobbyListDistanceFilter(k_ELobbyDistanceFilterWorldwide);
		m_matchListResult.Set(SteamMatchmaking()->RequestLobbyList(), this, &NetSteamLobbyBrowser::OnLobbyMatchList);
	}

	// every lobby of the answer is listed; one without its data yet gets it at OnLobbyDataUpdate
	void NetSteamLobbyBrowser::OnLobbyMatchList(LobbyMatchList_t* list, bool ioFailure)
	{
		m_lobbies.clear();
		if (ioFailure || m_state != State_Requesting)
		{
			m_state = State_Failed;
			return;
		}
		for (unsigned int i = 0; i < list->m_nLobbiesMatching; ++i)
		{
			const CSteamID id = SteamMatchmaking()->GetLobbyByIndex(i);
			Lobby* lobby = new (kMemAlloc) Lobby(id);
			const char* const name = SteamMatchmaking()->GetLobbyData(id, "name");
			if (name != 0 && *name != '\0')
			{
				RaceNetDebugPrintf("Adding Lobby %s\n", name);
				_snprintf(lobby->m_name, sizeof(lobby->m_name), "%s", name);
			}
			else
			{
				SteamMatchmaking()->RequestLobbyData(id);
			}
			const char* const data = SteamMatchmaking()->GetLobbyData(id, "lobbydata");
			if (data != 0 && *data != '\0')
			{
				lobby->FreeData();
				lobby->m_pData = SumoNet_Base64Decode(data, &lobby->m_dataSize);
			}
			m_lobbies.push_back(lobby);
		}
		m_state = State_Done;
	}

	// a listed lobby's name and data have arrived
	void NetSteamLobbyBrowser::OnLobbyDataUpdate(LobbyDataUpdate_t* update)
	{
		const unsigned int count = static_cast<unsigned int>(m_lobbies.size());
		for (unsigned int i = 0; i < count; ++i)
		{
			Lobby* const lobby = m_lobbies[i];
			if (lobby->m_id.ConvertToUint64() != update->m_ulSteamIDLobby)
			{
				continue;
			}
			const char* const name = SteamMatchmaking()->GetLobbyData(lobby->GetId(), "name");
			const char* const data = SteamMatchmaking()->GetLobbyData(lobby->GetId(), "lobbydata");
			if (name != 0 && *name != '\0')
			{
				_snprintf(lobby->m_name, sizeof(lobby->m_name), "%s", name);
			}
			if (data != 0 && *data != '\0')
			{
				lobby->FreeData();
				lobby->m_pData = SumoNet_Base64Decode(data, &lobby->m_dataSize);
			}
			return;
		}
	}

	void NetMatchSearch::Search(const SumoNet::NetMatchFilters& filters, const SumoNet::NetMatchOptionsState& options,
		const SumoNet::NetLocals& locals, const SumoNet::NetMatchesBlocked* pBlocked, bool primary)
	{
		const int state = m_state;
		if ((state <= State_Idle || state >= State_Reading) && locals.GetNumLocals() != 0 && !locals.IsGuest(0))
		{
			if (state == State_Done)
			{
				return;
			}
			m_flags |= kSearch_SocketOpen;
			InitCommon(filters, options, locals, pBlocked, primary);
			m_socket0.m_channel = 0xBEEF;
			m_socket0.m_pOpen = &m_flags;
			m_searchStartMs = SumoNet::GetNetTime();
			m_hasResults = 0;
			memset(m_results, 0, sizeof(m_results));
			m_state = State_Searching;
			m_lobbiesRead = 0;
			m_lobbyBrowser.RequestLobbies(options);
			return;
		}
		RaceNetDebugPrintf("NetMatchSearch: Search error (1)\n");
		m_state = State_Done;
		m_flags &= ~1;
		m_socket0.Clear();
		m_socket1.Clear();
	}

	void NetMatchSearch::Search(const SumoNet::NetMatchId& id, const SumoNet::NetLocals& locals)
	{
		const int state = m_state;
		if ((state <= State_Idle || state >= State_Reading) && locals.GetNumLocals() != 0 && !locals.IsGuest(0))
		{
			if (state == State_Done)
			{
				return;
			}
			m_flags |= kSearch_SocketOpen;
			InitDefaults(locals);
			m_socket0.m_channel = 0xBEEF;
			m_socket0.m_pOpen = &m_flags;
			m_searchStartMs = SumoNet::GetNetTime();
			m_hasResults = 0;
			memset(m_results, 0, sizeof(m_results));
			m_state = State_Searching;
			m_lobbiesRead = 0;
			m_lobbyBrowser.RequestLobby(id);
			return;
		}
		RaceNetDebugPrintf("NetMatchSearch: Search error (1)\n");
		m_state = State_Done;
		m_flags &= ~1;
		m_socket0.Clear();
		m_socket1.Clear();
	}

	// the quick match: a search, then the first match found is joined, else one is hosted
	void NetQuickMatch::Init(const SumoNet::NetMatchFilters& filters, const SumoNet::NetMatchOptionsState& options,
		const SumoNet::NetLocals& locals)
	{
		if (m_state == StateType_Idle && locals.GetNumLocals() != 0 && !locals.IsGuest(0) && m_pMatch->m_state == SumoNet::NetMatch::StateType_Idle)
		{
			m_state = StateType_Searching;
			m_locals = locals;
			m_filters = filters;
			m_options = options;
			m_search.Search(m_filters, m_options, m_locals, m_pBlocked, false);
			return;
		}
		RaceNetDebugPrintf("NetQuickMatch::Init error\n");
		m_state = StateType_Failed;
	}

	void NetQuickMatch::UpdateSearching()
	{
		const int state = m_search.m_state;
		if (state == SumoNet::NetMatchSearch::State_Idle)
		{
			RaceNetDebugPrintf("NetQuickMatch::UpdateSearching error 1\n");
			m_state = StateType_Failed;
			return;
		}
		if (state == SumoNet::NetMatchSearch::State_Done)
		{
			RaceNetDebugPrintf("NetQuickMatch::UpdateSearching error 2\n");
			m_state = StateType_Failed;
			return;
		}
		if (state == SumoNet::NetMatchSearch::State_Qos || state == SumoNet::NetMatchSearch::State_Reading)
		{
			if (m_search.m_foundCount != 0)
			{
				m_pMatch->Join(m_search.m_found[0].m_matchId, m_locals, 0);
				m_state = StateType_Joining;
			}
			else
			{
				m_pMatch->Host(m_options, m_locals, 0);
				m_state = StateType_Hosting;
			}
		}
	}

	//  a join that failed turns into hosting
	void NetQuickMatch::UpdateJoining()
	{
		if (m_pMatch->m_state == SumoNet::NetMatch::StateType_Idle)
		{
			RaceNetDebugPrintf("NetQuickMatch::UpdateJoining error\n");
			m_state = StateType_Failed;
			return;
		}
		const SumoNet::NetMatch::StateType state = m_pMatch->m_state;
		if (state == SumoNet::NetMatch::StateType_Error || state == SumoNet::NetMatch::StateType_Failed)
		{
			m_pMatch->Reset();
			m_pMatch->Host(m_options, m_locals, 0);
			m_state = StateType_Hosting;
			return;
		}
		if (state == SumoNet::NetMatch::StateType_Running)
		{
			m_state = StateType_Done;
		}
	}
}

// the rankings' record written longest ago
int NetBoardsRankings_FindOldestRecord(const NetBoardsRankingsData* rankings)
{
	if (rankings->m_count <= 1)
	{
		return 0;
	}
	int oldest = 0;
	unsigned long long time = rankings->m_entries[0].m_record.m_time;
	for (int i = 1; i < rankings->m_count; ++i)
	{
		const unsigned long long other = rankings->m_entries[i].m_record.m_time;
		if (other < time)
		{
			time = other;
			oldest = i;
		}
	}
	return oldest;
}

// the rankings' record for a board (table and column) and user, its index left in INDEX
bool NetBoardsRankings_FindRecord(int* index, int table, int column, const NetBoardsUserId* user, const NetBoardsRankingsData* rankings)
{
	const int count = rankings->m_count;
	for (*index = 0; *index < count; ++*index)
	{
		const NetBoardsRankingsData::Entry& entry = rankings->m_entries[*index];
		if (entry.m_table == table && entry.m_column == column &&
			user->m_steamIdLow == entry.m_record.m_user.m_steamIdLow && user->m_steamIdHigh == entry.m_record.m_user.m_steamIdHigh)
		{
			return true;
		}
	}
	return false;
}

// the id on the blocked list
namespace SumoNet
{
	bool NetMatchesBlocked::IsBlocked(const SumoNet::NetMatchId& id) const
	{
		for (unsigned char i = 0; i < m_count; ++i)
		{
			if (memcmp(&id, &m_ids[i], sizeof(id)) == 0)
			{
				return true;
			}
		}
		return false;
	}

	// the play the manager reports to
	void NetManager::RegisterPlay(SumoNet::NetPlay* play)
	{
		m_pPlay = play;
	}

	NetQuickMatch::NetQuickMatch(SumoNet::NetMatchesBlocked* blocked, SumoNet::NetMatch* match)
		: m_pBlocked(blocked), m_pMatch(match), m_state(StateType_Idle)
	{
	}
}

// A user's record for a board replaces the one the rankings hold; a new one is added, over the
// oldest when they are full.
void NetBoardsRankings_StoreRecord(NetBoardsRankingsData* rankings, int table, int column, const NetBoardsRecord* record)
{
	int index;
	if (NetBoardsRankings_FindRecord(&index, table, column, &record->m_user, rankings))
	{
		rankings->m_entries[index].m_record = *record;
		return;
	}
	const unsigned int count = rankings->m_count;
	int slot;
	if (count == 32)
	{
		slot = NetBoardsRankings_FindOldestRecord(rankings);
	}
	else
	{
		slot = static_cast<int>(count);
		rankings->m_count = static_cast<unsigned char>(count + 1);
	}
	NetBoardsRankingsData::Entry& entry = rankings->m_entries[slot];
	entry.m_record = *record;
	entry.m_table = table;
	entry.m_column = column;
}

namespace SumoNet
{
	void NetVoicePeer::WriteParts(SumoNet::NetOutPacket& packet)
	{
		struct PartHeader
		{
			unsigned short m_part : 2;
			unsigned short m_numBytes : 10;
			unsigned short m_reserved : 4;
		};
		PartHeader header;
		for (int part = 0; part < MAX_PARTS; ++part)
		{
			const int numBytes = m_parts[part].m_numBytes;
			if (numBytes != 0)
			{
				header.m_numBytes = static_cast<unsigned short>(numBytes);
				header.m_part = static_cast<unsigned short>(part);
				packet.WriteBytes(reinterpret_cast<const unsigned char*>(&header), sizeof(header));
				packet.WriteBytes(m_parts[part].m_data, numBytes);
				m_parts[part].m_numBytes = 0;
				RaceNetDebugPrintf("Writing %d voice packets\n", numBytes);
			}
		}
		m_lastWriteTime = SumoNet::GetNetTime();
	}

	void NetVoicePeer::ReadVoice(SumoNet::NetInPacket& packet)
	{
		while (packet.GetBitsLeft() >= 16)  // the original goes on until exactly the end, which an odd size steps over
		{
			unsigned short header;
			packet.ReadBytes(reinterpret_cast<unsigned char*>(&header), sizeof(header));
			const int user = header & 3;
			const int size = (header >> 2) & 0x3FF;
			if (user < m_numUsers)
			{
				User& entry = m_users[user];
				const unsigned short used = entry.m_numBytes;
				if (used + size > 1023 || size * 8 > packet.GetBitsLeft())  // not in the original: the second test
				{
					packet.DiscardBits(size * 8);
					RaceNetDebugPrintf("NetVoicePeer::ReadVoice - warning no space for voice\n");
				}
				else
				{
					packet.ReadBytes(&entry.m_data[used], size);
					entry.m_numBytes += (header >> 2) & 0x3FF;
				}
			}
			else
			{
				packet.DiscardBits(size * 8);
				RaceNetDebugPrintf("NetVoicePeer::ReadVoice - warning unknown user\n");
			}
		}
	}

	// the peer's users and their voice flags (every part on, nothing buffered)
	void NetVoicePeer::Init(const NetOnlineId* const* ids, int count)
	{
		for (int i = 0; i < count; ++i)
		{
			m_users[i].m_onlineId = *ids[i];
			for (int j = 0; j < MAX_PARTS; ++j)
			{
				m_users[i].m_flags[j] = kVoice_Unused;
				m_users[i].m_numBytes = 0;
				m_parts[j].m_users[i] = kVoice_Unused;
				m_parts[j].m_numBytes = 0;
				m_flagsChanged = 1;
			}
		}
		m_numUsers = static_cast<unsigned char>(count);
	}

	void NetVoicePeer::SendFlags()
	{
		SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
		if (match != 0 && match->IsInitialised() && m_flagsChanged != 0)
		{
			SumoNet::NetSizedOutPacket<256> packet;
			for (int part = 0; part < MAX_PARTS; ++part)
			{
				for (int user = 0; user < m_numUsers; ++user)
				{
					const unsigned short header = static_cast<unsigned short>(((user * 4 | (part & 3)) << 12) | (m_parts[part].m_users[user] & kVoice_HeaderMask));
					packet.WriteBytes(reinterpret_cast<const unsigned char*>(&header), sizeof(header));
				}
			}
			match->BroadcastReliable(packet, 3, SumoNet::NetReliable::PriorityType_Default, 0, 0);
			m_flagsChanged = 0;
		}
	}

	// 0x00484480
	bool NetEvents::IsResetEvent() const
	{
		return m_resetEvent != 0;
	}

	// 0x00747D30
	int NetEvents::GetResetEvent() const
	{
		return m_resetEvent;
	}
}
