#include "SlMemory/Common/SlMemory.h"
#include "NetPartyPlayer.h"
#include "NetOutPacket.h"

namespace SumoNet
{
	NetPartyPlayer::NetPartyPlayer()
	{
	}

	NetPartyPlayer::~NetPartyPlayer()
	{
	}

	// the name, all 32 bytes
	void NetPartyPlayer::WritePlayerData(NetOutPacket& packet)
	{
		packet.WriteBytes(reinterpret_cast<const unsigned char*>(m_name), sizeof(m_name));
	}
}
