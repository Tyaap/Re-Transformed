#pragma once

namespace SumoNet { class NetOutPacket; }

namespace SumoNet {
class NetPartyPlayer
{
public:
    virtual ~NetPartyPlayer(); // 0x0048B330

    NetPartyPlayer();
    void WritePlayerData(SumoNet::NetOutPacket&);  // in line only (console build: NetPartyPlayer::WritePlayerData)

    // NetPartyPlayer();  // 0x0048B320
    // ~NetPartyPlayer();  // 0x0048B370

    char m_name[32]; // +0x4
};
}
