// A channel of Steam's P2P networking: unreliable packets sent to a peer's Steam id and read from
// whoever sent them, while the owner's flag (m_pOpen, bit 0; none: always) says the socket is open.
// Every session request is accepted; failed sessions are only logged.
// All names are descriptive.
#include "SlMemory/Common/SlMemory.h"
#include "SumoNetAddr.h"
#include "NetSocket.h"
#include <steam_api.h>
#include "Libraries/Race/Source/NetworkLogFileEvent.h"

class CSteamID;
struct P2PSessionConnectFail_t;
struct P2PSessionRequest_t;

namespace
{
	const int kMaxPacketSize = 0x4B0;
}

namespace SumoNet
{
	NetSocket::NetSocket()
		: m_sessionRequest(this, &NetSocket::OnP2PSessionRequest),
		m_connectFail(this, &NetSocket::OnP2PSessionConnectFail)
	{
		Clear();
	}

	NetSocket::~NetSocket()
	{
	}

	bool NetSocket::Send(const SumoNet::NetAddr& to, const void* data, unsigned int size) const
	{
		if (SteamNetworking() == 0)
		{
			return false;
		}
		RaceNetDebugPrintf("Sending %d to %016llx on Port (%d)\n", size, to.m_id.m_steamId, m_channel);
		if (!SteamNetworking()->SendP2PPacket(CSteamID(to.m_id.m_steamId), data, size, k_EP2PSendUnreliable, m_channel))
		{
			RaceNetDebugPrintf("FAILED TO SEND P2P\n");
			return false;
		}
		return true;
	}

	// The next packet on the channel into the buffer (up to kMaxPacketSize bytes), its size and sender.
	bool NetSocket::Receive(void* buffer, int* size, SumoNet::NetAddr* from) const
	{
		CSteamID sender;
		if ((m_pOpen == 0 || (*m_pOpen & 1) != 0) && SteamNetworking() != 0)
		{
			uint32 available;
			if (!SteamNetworking()->IsP2PPacketAvailable(&available, m_channel))
			{
				return false;
			}
			*size = available;
			if (*size <= kMaxPacketSize)
			{
				if (!SteamNetworking()->ReadP2PPacket(buffer, *size, &available, &sender, m_channel))
				{
					RaceNetDebugPrintf("FAILED TO READ P2P\n");
					return false;
				}
				*size = available;
				from->m_valid = 1;
				from->m_id.m_steamId = sender.ConvertToUint64();
				return true;
			}
			RaceNetDebugPrintf("Failed Socket 2\n");
			return false;
		}
		RaceNetDebugPrintf("Failed Socket 1\n");
		return false;
	}

	void NetSocket::OnP2PSessionConnectFail(P2PSessionConnectFail_t* failure)
	{
		RaceNetDebugPrintf("P2P From User %016llx\n", failure->m_steamIDRemote.ConvertToUint64());
		RaceNetDebugPrintf("P2P Failed with server %d\n", failure->m_eP2PSessionError);
	}

	void NetSocket::OnP2PSessionRequest(P2PSessionRequest_t* request)
	{
		RaceNetDebugPrintf("Accepting P2P From User %016llx\n", request->m_steamIDRemote.ConvertToUint64());
		if (SteamNetworking()->AcceptP2PSessionWithUser(request->m_steamIDRemote))
		{
			RaceNetDebugPrintf("Accepted\n");
		}
		else
		{
			RaceNetDebugPrintf("Failed\n");
		}
	}
}
