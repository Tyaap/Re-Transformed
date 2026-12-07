// A party peer's destruction: its four players (m_players, NetPartyPlayer, destroyed with __vec_delete)
// and its coalesce packet (the two packets are reset). The idle and heartbeat
// times are the net clock (SumoNet::GetNetTime: milliseconds since g_SumoNet_StartTime).
// The member names are descriptive.
#include "SlMemory/Common/SlMemory.h"
#include "NetManager.h"
#include "NetParty.h"
#include "NetPartyPeer.h"
#include "SumoNetSizedOutPacket.h"
#include "SumoNetTime.h"
#include <string.h>
#include <windows.h>
#include "Libraries/Race/Source/NetworkLogFileEvent.h"

SumoNet::NetPartyPeer::NetPartyPeer()
{
	Reset();
}

SumoNet::NetPartyPeer::~NetPartyPeer()
{
}

void SumoNet::NetPartyPeer::ResetIdleTime()
{
	m_idleTime = SumoNet::GetNetTime();
}

void SumoNet::NetPartyPeer::ResetHeartBeatTime()
{
	m_heartBeatTime = SumoNet::GetNetTime();
}

void SumoNet::NetPartyPeer::Reset()
{
	m_outPacket.Reset();
	for (int i = 0; i < 4; ++i)
	{
		m_players[i].m_name[0] = 0;
	}
	m_idleTime = 0;
	m_heartBeatTime = 0;
	m_visible = false;
	m_lastPingTime = 0;
	m_active = kStatus_None;
	m_numPlayers = 0;
	m_addr.m_valid = 0;
	m_pDataChangedCallback = 0;
	m_pDataChangedData = 0;
	m_id = -1;
}

// each player takes the name their local player goes by
void SumoNet::NetPartyPeer::SetupLocals(const SumoNet::NetLocals& locals)
{
	m_numPlayers = locals.m_count;
	for (unsigned int i = 0; i < m_numPlayers; ++i)
	{
		const SumoNet::NetLocalPlayer& local = locals.m_players[i];
		const char* const name = (local.m_flags & SumoNet::NetLocalPlayer::kFlag_Guest) != 0 ? local.m_data.m_guestName : local.m_data.m_name;
		strncpy_s(m_players[i].m_name, 0x20, name, 0x20);
		m_players[i].m_name[0x1F] = 0;
	}
}

// the gathered packets go out as one datagram: everything but the voice data and the 28 bytes of
// the datagram's own headers comes off the party's bandwidth credit
void SumoNet::NetPartyPeer::FlushPackets()
{
	if (m_outPacket.m_payload.m_bitPos == 0)
	{
		return;
	}
	SumoNet::NetParty* const party = SumoNet::g_NetManager.m_pParty;
	party->m_socket.Send(m_addr, m_outPacket.m_buffer, m_outPacket.m_payload.GetByteSize() + SumoNet::NetOutCoalescePacket::HEADER_BYTES);
	const int bytes = (m_outPacket.GetPayloadBitSize() + 7) / 8 - m_outPacket.GetVoiceByteSize();
	party->m_flowControl.m_credit -= bytes * 8 + 0xE0;
	m_outPacket.Reset();
}

int SumoNet::NetPartyPeer::GetStatus() const
{
	return m_active;
}

// a new status; the listeners hear of it only when it differs from the old one
void SumoNet::NetPartyPeer::SetStatus(int status)
{
	const bool changed = m_active != status;
	m_active = status;
	if (changed)
	{
		StatusChanged();
	}
}

// tells whoever listens that this peer's status changed: data type 0, then the status
void SumoNet::NetPartyPeer::StatusChanged()
{
	SumoNet::NetSizedOutPacket<0x100> packet;
	if (m_pDataChangedCallback != 0 && m_pDataChangedData != 0)
	{
		WritePeerData(kPeerData_Status, packet);
		m_pDataChangedCallback(packet, m_pDataChangedData);
	}
}

// an empty packet of type 7, five times a second at most
void SumoNet::NetPartyPeer::SendPing()
{
	const unsigned int now = SumoNet::GetNetTime();
	if (now - m_lastPingTime > 200)
	{
		RaceNetDebugPrintf("Sending ping...\n");
		SumoNet::NetSizedOutPacket<0x100> packet;
		SendPacket(7, packet);
		m_lastPingTime = now;
	}
}

// data type 0 is the status, 1 the player count, 2 the names and 3 all of them
// the type, then what it names (the status, the player count, the players; 3 is all of them)
void SumoNet::NetPartyPeer::WritePeerData(EPeerDataType type, SumoNet::NetOutPacket& packet)
{
	packet.Write(type, 2);
	if (type == kPeerData_Status || type == kPeerData_All)
	{
		packet.Write(m_active, 3);
	}
	if (type == kPeerData_NumPlayers || type == kPeerData_All)
	{
		packet.Write(m_numPlayers, 2);
	}
	if (type == kPeerData_Players || type == kPeerData_All)
	{
		for (unsigned int i = 0; i < m_numPlayers; ++i)
		{
			m_players[i].WritePlayerData(packet);
		}
	}
}

void SumoNet::NetPartyPeer::ReadPeerData(SumoNet::NetInPacket& packet)
{
	const int type = packet.Read(2);
	if (type == 0 || type == 3)
	{
		m_active = packet.Read(3);
	}
	if (type == 1 || type == 3)
	{
		m_numPlayers = packet.Read(2);
	}
	if (type == 2 || type == 3)
	{
		for (unsigned int i = 0; i < m_numPlayers; ++i)
		{
			packet.PeekString(m_players[i].m_name, 0x20);
			packet.DiscardBits(0x100);
		}
	}
}
