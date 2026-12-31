#pragma once
#include "list"
#include "steam_api.h"
#include "steam_gameserver.h"
#include "SteamAuthEntry.h"

struct GSPolicyResponse_t;
struct P2PSessionConnectFail_t;
struct P2PSessionRequest_t;
struct SteamServerConnectFailure_t;
struct SteamServersConnected_t;
struct SteamServersDisconnected_t;
struct ValidateAuthTicketResponse_t;
namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetMatch; }
namespace SumoNet { class NetMessage; }

namespace SumoNet
{
class NetSteamServer
{
public:
	// Guessed: the names. The Steam game server, in m_state.
	enum StateType { StateType_Off = 0, StateType_LoggingOn = 1, StateType_Connected = 2, StateType_Failed = 3 };
	NetSteamServer();  // 0x00480CA0
	~NetSteamServer();  // 0x00480EA0
	void Init(SumoNet::NetMatch* match);  // 0x00481010
	void ReceiveMessages();  // 0x004810B0
	void Update();  // 0x00481200
	static unsigned long long GetSteamID();  // 0x004812A0
	void OnConnected(SteamServersConnected_t*);  // 0x004812D0
	void OnServersDisconnected(SteamServersDisconnected_t*);  // 0x004812F0
	void OnConnectFailure(SteamServerConnectFailure_t*);  // 0x00481310
	void OnPolicyResponse(GSPolicyResponse_t*);  // 0x00481330
	void OnValidateAuthTicketResponse(ValidateAuthTicketResponse_t* response);  // 0x004813B0
	void OnP2PSessionRequest(P2PSessionRequest_t* request);  // 0x00481580
	void OnP2PSessionConnectFail(P2PSessionConnectFail_t*);
	bool SendToClient(const SumoNet::NetMessage& message, unsigned long long user);  // 0x004815E0
	void OnClientConnect(unsigned long long user);  // 0x00481710
	void OnClientBeginAuth(SumoNet::NetInPacket& packet, unsigned long long user);  // 0x004817E0

	StateType m_state; // +0x0
	SumoNet::NetMatch* m_pMatch; // +0x4
	std::list<SumoNet::SteamAuthEntry*> m_authorised; // +0x8
	std::list<SumoNet::SteamAuthEntry*> m_pending; // +0x14
	CCallback<SumoNet::NetSteamServer, SteamServersConnected_t, true> m_serversConnected; // +0x20
	CCallback<SumoNet::NetSteamServer, SteamServerConnectFailure_t, true> m_connectFailure; // +0x34
	CCallback<SumoNet::NetSteamServer, SteamServersDisconnected_t, true> m_serversDisconnected; // +0x48
	CCallback<SumoNet::NetSteamServer, GSPolicyResponse_t, true> m_policyResponse; // +0x5C
	CCallback<SumoNet::NetSteamServer, ValidateAuthTicketResponse_t, true> m_validateAuthTicket; // +0x70
	CCallback<SumoNet::NetSteamServer, P2PSessionRequest_t, true> m_sessionRequest; // +0x84
	CCallback<SumoNet::NetSteamServer, P2PSessionConnectFail_t, true> m_connectFail; // +0x98
};
}
