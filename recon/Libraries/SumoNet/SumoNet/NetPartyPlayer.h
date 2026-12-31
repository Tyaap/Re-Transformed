#pragma once

namespace SumoNet { class NetOutPacket; }

namespace SumoNet
{
class NetPartyPlayer
{
public:
	virtual ~NetPartyPlayer(); // 0x0048B330

	NetPartyPlayer();  // 0x0048B320
	void WritePlayerData(SumoNet::NetOutPacket& packet);

	char m_name[32]; // +0x4
};
}
