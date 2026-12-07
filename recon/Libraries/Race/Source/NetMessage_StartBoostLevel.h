#pragma once
#include "Libraries/SumoNet/SumoNet/NetMessage.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_StartBoostLevel : public SumoNet::NetMessage
{
public:
    virtual ~NetMessage_StartBoostLevel(); // 0x00852DC0
    virtual void Write(SumoNet::NetOutPacket&) const override; // 0x00707050
    virtual void Read(SumoNet::NetInPacket&) override; // 0x00707080

    NetMessage_StartBoostLevel();  // 0x00707030
    void SetBoostLevel(int);  // 0x007070B0

    int m_racerId; // +0x8
    int m_levelPlusOne; // +0xC
};
