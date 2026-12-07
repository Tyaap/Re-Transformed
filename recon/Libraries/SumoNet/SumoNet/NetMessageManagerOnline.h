#pragma once
#include "NetMessageManager.h"

namespace SumoNet { class INetMessageFactory; }
namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetMatch; }
namespace SumoNet { class NetPlay; }

namespace SumoNet {
class NetMessageManagerOnline : public SumoNet::NetMessageManager
{
public:
    virtual ~NetMessageManagerOnline(); // 0x004EC680
    virtual void SendMessage(SumoNet::NetMessage*, int) override; // 0x004EC770

    NetMessageManagerOnline(unsigned int maxMessages, SumoNet::INetMessageFactory *factory, void (*onRecv)(const SumoNet::NetMessage *, const void *), void *recvData, int channel, SumoNet::NetMatch *match, SumoNet::NetPlay *play, void (*onSent)(const SumoNet::NetMessage *, const void *), void *sentData);

    // ~NetMessageManagerOnline();  // 0x004EC6C0
    void ReceiveMessage(SumoNet::NetInPacket&);  // 0x004ECA00

    unsigned char m_channel; // +0x220
    SumoNet::NetMatch * m_pMatch; // +0x224
    SumoNet::NetPlay * m_pPlay; // +0x228
};
}
