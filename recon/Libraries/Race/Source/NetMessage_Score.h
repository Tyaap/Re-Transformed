#pragma once
#include "Libraries/SumoNet/SumoNet/NetMessage.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_Score : public SumoNet::NetMessage
{
public:
    virtual ~NetMessage_Score(); // 0x00852DC0
    virtual void Write(SumoNet::NetOutPacket&) const override; // 0x00707980
    virtual void Read(SumoNet::NetInPacket&) override; // 0x007079C0

    NetMessage_Score();  // 0x00707960 [vtable-ref]

    int m_racerId; // +0x8
    int m_score; // +0xC
};
