// The client (state: 1 connecting, 2 authorised, 3 failed, 4 refused) sends the server a connect
// message, answers its details with an auth ticket and waits for the verdict. The server (state:
// 1 logging on, 2 connected, 3 failed, 0 off) logs on anonymously, keeps the users it has
// authorised and those it is checking, and checks each client's ticket. Messages are one byte of
// type followed by the message's own data, sent reliably over Steam P2P.
//
// Several functions take their object in a register;
// they are written as ordinary members.
#include "SlMemory/Common/SlMemory.h"
#include "BitPacker.h"
#include "NetInPacket.h"
#include "NetMessage.h"
#include "NetOutPacket.h"
#include "NetSteamClient.h"
#include "NetSteamClientBeginAuth.h"
#include "NetSteamClientConnect.h"
#include "NetSteamClientLeaveServer.h"
#include "NetSteamServer.h"
#include "NetSteamServerAuthFailed.h"
#include "NetSteamServerAuthPass.h"
#include "NetSteamServerDetails.h"
#include "SteamAuthEntry.h"
#include "SumoNetTime.h"
#include "steam_api.h"
#include "steam_gameserver.h"
#include <list>
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "SlCore/Common/SlMemoryFunctions.h"

class CSteamID;
struct GSPolicyResponse_t;
struct P2PSessionConnectFail_t;
struct P2PSessionRequest_t;
struct SteamServerConnectFailure_t;
struct SteamServersConnected_t;
struct SteamServersDisconnected_t;
struct ValidateAuthTicketResponse_t;
namespace SumoNet { class NetMatch; }

namespace
{
	typedef std::list<SumoNet::SteamAuthEntry*> AuthList;

	// Guessed: the names.
	enum
	{
		kMessage_ServerDetails = 3,
		kMessage_AuthFailed = 4,
		kMessage_AuthPass = 5,
		kMessage_ClientConnect = 0,
		kMessage_ClientBeginAuth = 1
	};

	const unsigned int kMaxMessageSize = 0x100;
	const int kMaxPlayers = 10;

	// a message into a packet: its type byte, then its own data; its size in bytes
	unsigned int WriteMessage(const SumoNet::NetMessage& message, unsigned char* buffer)
	{
		SumoNet::NetOutPacket packet(buffer, kMaxMessageSize);
		const unsigned int type = message.m_type;
		SumoNet::BitPacker::PackBits(type, 8, buffer, 0);
		packet.m_bitPos += 8;
		message.Write(packet);
		const unsigned int bits = packet.m_bitPos;
		return (bits >> 3) + ((bits & 7) != 0);
	}
}

template class std::list<SumoNet::SteamAuthEntry*>;

SumoNet::NetSteamClient::NetSteamClient()
	: m_connectFail(this, &NetSteamClient::OnP2PSessionConnectFail)
{
	m_state = StateType_Idle;
	m_ticket = 0;
}

SumoNet::NetSteamClient::~NetSteamClient()
{
	Disconnect();
}

// a connect message to the server
void SumoNet::NetSteamClient::Connect(unsigned long long server)
{
	m_serverId = server;
	m_connectTime = SumoNet::GetNetTime();
	m_state = StateType_Connecting;
	const SumoNet::NetSteamClientConnect message;
	if (!SendToServer(message))
	{
		RaceNetDebugPrintf("Failed to init\n");
		m_state = StateType_Failed;
	}
}

// the server's messages: its details, or its verdict on the ticket
void SumoNet::NetSteamClient::ReceiveMessages()
{
	unsigned int size;
	CSteamID sender;
	unsigned char data[kMaxMessageSize];
	while (SteamNetworking()->IsP2PPacketAvailable(&size, 0))
	{
		if (size < 1)
		{
			RaceNetDebugPrintf("Malformed messages - Ignoring\n");
		}
		else if (size > kMaxMessageSize)
		{
			RaceNetDebugPrintf("Message size to large\n");
		}
		else
		{
			if (!SteamNetworking()->ReadP2PPacket(data, size, &size, &sender, 0))
			{
				RaceNetDebugPrintf("Failed to read message\n");
				return;
			}
			RaceNetDebugPrintf("Got Message %d bytes from client %016llx\n", size, sender.ConvertToUint64());
			SumoNet::NetInPacket packet(data, size, true);
			unsigned int type;
			SumoNet::BitPacker::UnPackBits(&type, 8, data, 0);
			packet.m_bitPos = 8;
			switch (static_cast<unsigned char>(type))
			{
			case kMessage_ServerDetails:
				RaceNetDebugPrintf("NetSteamMessages::eSteamServerMessage_Details");
				OnServerDetails(packet);
				break;
			case kMessage_AuthFailed:
				RaceNetDebugPrintf("NetSteamMessages::eSteamServerMessage_AuthFailed");
				RaceNetDebugPrintf("Client: Auth Fail %016llx - %016llx\n", sender.ConvertToUint64(), m_serverId);
				if (m_ticket != 0)
				{
					SteamUser()->CancelAuthTicket(m_ticket);
				}
				m_ticket = 0;
				m_state = StateType_Refused;
				break;
			case kMessage_AuthPass:
				RaceNetDebugPrintf("NetSteamMessages::eSteamServerMessage_AuthPass");
				RaceNetDebugPrintf("Client: Auth Pass %016llx - %016llx\n", sender.ConvertToUint64(), m_serverId);
				m_state = StateType_Authorised;
				break;
			default:
				RaceNetDebugPrintf("Unknown message %d\n", static_cast<unsigned char>(type));
				break;
			}
		}
	}
}

bool SumoNet::NetSteamClient::IsAuthorised() const
{
	if (m_state != StateType_Failed && m_state != StateType_Refused && m_state == StateType_Authorised)
	{
		return true;
	}
	return false;
}

bool SumoNet::NetSteamClient::IsFailed() const
{
	if (m_state == StateType_Failed || m_state == StateType_Refused)
	{
		return true;
	}
	return false;
}

// the ticket cancelled, the server told and the P2P session closed
void SumoNet::NetSteamClient::Disconnect()
{
	const CSteamID server(m_serverId);
	if (m_ticket != 0)
	{
		SteamUser()->CancelAuthTicket(m_ticket);
	}
	const SumoNet::NetSteamClientLeaveServer message;
	SendToServer(message);
	if (server.IsValid())
	{
		SteamNetworking()->CloseP2PSessionWithUser(server);
	}
	m_state = StateType_Idle;
}

// a message to the server, unless the connection has failed or ended
bool SumoNet::NetSteamClient::SendToServer(const SumoNet::NetMessage& message)
{
	const int state = m_state;
	if (state != StateType_Failed && state != StateType_Refused && state != StateType_Idle)
	{
		unsigned char buffer[kMaxMessageSize];
		const unsigned int bytes = WriteMessage(message, buffer);
		RaceNetDebugPrintf("Sending %d bytes to server %016llx - (%d)\n", bytes, m_serverId, 1);
		if (SteamNetworking()->SendP2PPacket(CSteamID(m_serverId), buffer, bytes, k_EP2PSendReliable, 0))
		{
			return true;
		}
		RaceNetDebugPrintf("Failed to send data to server\n");
		m_state = StateType_Failed;
	}
	return false;
}

// the P2P session with the server failed
void SumoNet::NetSteamClient::OnP2PSessionConnectFail(P2PSessionConnectFail_t* failure)
{
	if (failure->m_steamIDRemote.ConvertToUint64() == m_serverId)
	{
		RaceNetDebugPrintf("P2P Failed with server\n");
		m_state = StateType_Failed;
	}
}

// the server's details kept; an auth ticket sent back, the server's address advertised as the
// rich presence's connect string
void SumoNet::NetSteamClient::OnServerDetails(SumoNet::NetInPacket& packet)
{
	SumoNet::NetSteamServerDetails details;
	details.Read(packet);
	m_serverId = details.m_serverId;
	m_ownerId = details.m_ownerId;
	SumoNet::NetSteamClientBeginAuth beginAuth;
	unsigned char ticket[sizeof(beginAuth.m_ticket)];
	uint32 ticketSize;
	m_ticket = SteamUser()->GetAuthSessionTicket(ticket, sizeof(ticket), &ticketSize);
	memcpy(beginAuth.m_ticket, ticket, ticketSize);
	beginAuth.m_ticketLength = static_cast<int>(ticketSize);
	P2PSessionState_t session;
	SteamNetworking()->GetP2PSessionState(CSteamID(m_serverId), &session);
	m_serverIP = session.m_nRemoteIP;
	m_serverPort = session.m_nRemotePort;
	char connect[0x80];
	_snprintf(connect, sizeof(connect), "+connect %d:%d", session.m_nRemoteIP, static_cast<unsigned int>(session.m_nRemotePort));
	SteamFriends()->SetRichPresence("connect", connect);
	if (!SendToServer(beginAuth))
	{
		RaceNetDebugPrintf("Client: Send To Server Failed\n");
		m_state = StateType_Failed;
	}
}

SumoNet::NetSteamServer::NetSteamServer()
	: m_serversConnected(this, &NetSteamServer::OnConnected),
	m_connectFailure(this, &NetSteamServer::OnConnectFailure),
	m_serversDisconnected(this, &NetSteamServer::OnServersDisconnected),
	m_policyResponse(this, &NetSteamServer::OnPolicyResponse),
	m_validateAuthTicket(this, &NetSteamServer::OnValidateAuthTicketResponse),
	m_sessionRequest(this, &NetSteamServer::OnP2PSessionRequest),
	m_connectFail(this, &NetSteamServer::OnP2PSessionConnectFail)
{
	m_pMatch = 0;
	m_state = StateType_Off;
}

// the game server shut down
SumoNet::NetSteamServer::~NetSteamServer()
{
	if (m_state != StateType_Off)
	{
		SteamGameServer()->EnableHeartbeats(false);
		SteamGameServer()->LogOff();
		SteamGameServer_Shutdown();
		m_state = StateType_Off;
	}
}

// the game server started on the game's ports for the match
void SumoNet::NetSteamServer::Init(SumoNet::NetMatch* match)
{
	m_pMatch = match;
	if (!SteamGameServer_Init(0, 0x223E, 0x6987, 0x6988, eServerModeAuthenticationAndSecure, "6.0.0.0"))
	{
		m_state = StateType_Failed;
		return;
	}
	if (SteamGameServer() == 0)
	{
		m_state = StateType_Failed;
		return;
	}
	SteamGameServer()->SetModDir("sasrt");
	SteamGameServer()->SetProduct("Sonic & All Stars Racing Transformed");
	SteamGameServer()->SetGameDescription("Sonic & All Stars Racing Transformed");
	SteamGameServer()->LogOnAnonymous();
	SteamGameServer()->EnableHeartbeats(true);
	m_state = StateType_LoggingOn;
}

// the clients' messages: a connect (0) or the start of authentication (1)
void SumoNet::NetSteamServer::ReceiveMessages()
{
	unsigned int size;
	CSteamID sender;
	unsigned char data[kMaxMessageSize];
	while (SteamGameServerNetworking()->IsP2PPacketAvailable(&size, 0))
	{
		if (size == 0)
		{
			RaceNetDebugPrintf("Malformed messages - Ignoring\n");
		}
		else if (size <= kMaxMessageSize)
		{
			if (!SteamGameServerNetworking()->ReadP2PPacket(data, size, &size, &sender, 0))
			{
				RaceNetDebugPrintf("Failed to read message\n");
				return;
			}
			RaceNetDebugPrintf("Got Message %d bytes from client %016llx\n", size, sender.ConvertToUint64());
			SumoNet::NetInPacket packet(data, size, true);
			unsigned int type;
			SumoNet::BitPacker::UnPackBits(&type, 8, data, 0);
			packet.m_bitPos = 8;
			if (static_cast<unsigned char>(type) == kMessage_ClientConnect)
			{
				OnClientConnect(sender.ConvertToUint64());
			}
			else if (static_cast<unsigned char>(type) == kMessage_ClientBeginAuth)
			{
				OnClientBeginAuth(packet, sender.ConvertToUint64());
			}
			else
			{
				RaceNetDebugPrintf("Unknown message %d\n", static_cast<unsigned char>(type));
			}
		}
		else
		{
			RaceNetDebugPrintf("Message size to large\n");
		}
	}
}

// the server's listing: its player count and name, and each authorised user as a player
void SumoNet::NetSteamServer::Update()
{
	if (SteamGameServer() == 0)
	{
		return;
	}
	SteamGameServer()->SetMaxPlayerCount(kMaxPlayers);
	SteamGameServer()->SetPasswordProtected(false);
	SteamGameServer()->SetServerName("SASRT");
	SteamGameServer()->SetBotPlayerCount(0);
	SteamGameServer()->SetMapName("");
	for (AuthList::const_iterator it = m_authorised.begin(); it != m_authorised.end(); ++it)
	{
		const SumoNet::SteamAuthEntry* const entry = *it;
		SteamGameServer()->BUpdateUserData(entry->m_user, "A Player", 0);
	}
}

unsigned long long SumoNet::NetSteamServer::GetSteamID()
{
	return SteamGameServer()->GetSteamID().ConvertToUint64();
}

void SumoNet::NetSteamServer::OnConnected(SteamServersConnected_t*)
{
	m_state = StateType_Connected;
	RaceNetDebugPrintf("Connected to Steam successfully\n");
	Update();
}

void SumoNet::NetSteamServer::OnServersDisconnected(SteamServersDisconnected_t*)
{
	m_state = StateType_Off;
	RaceNetDebugPrintf("Got logged out of Steam\n");
}

void SumoNet::NetSteamServer::OnConnectFailure(SteamServerConnectFailure_t*)
{
	m_state = StateType_Failed;
	OutputDebugStringA("Failed to connect to Steam\n");
}

void SumoNet::NetSteamServer::OnP2PSessionConnectFail(P2PSessionConnectFail_t*)
{
}

// a server that is not VAC secure has failed
void SumoNet::NetSteamServer::OnPolicyResponse(GSPolicyResponse_t*)
{
	if (SteamGameServer()->BSecure())
	{
		RaceNetDebugPrintf("SteamID %016llx : VAC Secure!\n", SteamGameServer()->GetSteamID().ConvertToUint64());
		return;
	}
	RaceNetDebugPrintf("SteamID %016llx : NOT VAC Secure!\n", SteamGameServer()->GetSteamID().ConvertToUint64());
	m_state = StateType_Failed;
}

// a ticket checked: the user moves from the pending list to the authorised one (with the
// time) and is told, or its session ends and it is refused
void SumoNet::NetSteamServer::OnValidateAuthTicketResponse(ValidateAuthTicketResponse_t* response)
{
	AuthList::iterator it = m_pending.begin();
	for (; it != m_pending.end(); ++it)
	{
		if ((*it)->m_user == response->m_SteamID)
		{
			break;
		}
	}
	if (it == m_pending.end())
	{
		return;
	}
	SumoNet::SteamAuthEntry* const entry = *it;
	m_pending.erase(it);
	if (response->m_eAuthSessionResponse == k_EAuthSessionResponseOK)
	{
		RaceNetDebugPrintf("Authorised %016llx\n", entry->m_user.ConvertToUint64());
		entry->m_time = SumoNet::GetNetTime();
		m_authorised.push_back(entry);
		const SumoNet::NetSteamServerAuthPass message;
		SendToClient(message, response->m_SteamID.ConvertToUint64());
	}
	else
	{
		RaceNetDebugPrintf("Authorised FAILED: %016llx\n", entry->m_user.ConvertToUint64());
		SteamGameServer()->EndAuthSession(entry->m_user);
		const SumoNet::NetSteamServerAuthFailed message;
		SendToClient(message, response->m_SteamID.ConvertToUint64());
	}
}

void SumoNet::NetSteamServer::OnP2PSessionRequest(P2PSessionRequest_t* request)
{
	RaceNetDebugPrintf("Accepting P2P From User %016llx\n", request->m_steamIDRemote.ConvertToUint64());
	if (SteamGameServerNetworking()->AcceptP2PSessionWithUser(request->m_steamIDRemote))
	{
		RaceNetDebugPrintf("Accepted\n");
		return;
	}
	RaceNetDebugPrintf("Failed\n");
}

// a message to a user, unless the server has failed or stopped
bool SumoNet::NetSteamServer::SendToClient(const SumoNet::NetMessage& message, unsigned long long user)
{
	const int state = m_state;
	if (state != StateType_Failed && state != StateType_Off)
	{
		RaceNetDebugPrintf("Send Message %d to user %016llx\n", message.m_type, user);
		unsigned char buffer[kMaxMessageSize];
		const unsigned int bytes = WriteMessage(message, buffer);
		if (SteamGameServerNetworking()->SendP2PPacket(CSteamID(user), buffer, bytes, k_EP2PSendReliable, 0))
		{
			return true;
		}
		RaceNetDebugPrintf("Failed to send data to user %016llx\n", user);
		m_state = StateType_Failed;
	}
	return false;
}

// a client's connect answered with the server's details: its Steam id, the host's own, whether
// it is secure and the game's name
void SumoNet::NetSteamServer::OnClientConnect(unsigned long long user)
{
	SumoNet::NetSteamServerDetails details;
	details.m_serverId = SteamGameServer()->GetSteamID().ConvertToUint64();
	details.m_ownerId = SteamUser()->GetSteamID().ConvertToUint64();
	details.m_secure = SteamGameServer()->BSecure();
	strncpy(details.m_name, "SASRT", sizeof(details.m_name));
	SendToClient(details, user);
}

// a client's ticket (16 bit length, then the bytes) checked with Steam; the client is kept as
// pending (with the time) or told it failed
void SumoNet::NetSteamServer::OnClientBeginAuth(SumoNet::NetInPacket& packet, unsigned long long user)
{
	SumoNet::NetSteamClientBeginAuth beginAuth;
	const int length = packet.Read(0x10);
	beginAuth.m_ticketLength = length;
	packet.ReadBytes(beginAuth.m_ticket, length);
	const EBeginAuthSessionResult result = SteamGameServer()->BeginAuthSession(beginAuth.m_ticket, beginAuth.m_ticketLength, CSteamID(user));
	if (result == k_EBeginAuthSessionResultOK)
	{
		SumoNet::SteamAuthEntry* const entry = static_cast<SumoNet::SteamAuthEntry*>(MemAlloc(sizeof(SumoNet::SteamAuthEntry)));
		entry->m_time = SumoNet::GetNetTime();
		entry->m_user = CSteamID(user);
		m_pending.push_back(entry);
	}
	else if (result == k_EBeginAuthSessionResultInvalidTicket)
	{
		const SumoNet::NetSteamServerAuthFailed message;
		SendToClient(message, user);
	}
}
