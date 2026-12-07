#pragma once
#include "eGameResult.h"
#include "Libraries/SumoNet/SumoNet/NetMessage.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_RaceComplete : public SumoNet::NetMessage
{
public:
    virtual ~NetMessage_RaceComplete(); // 0x00852DC0
    virtual void Write(SumoNet::NetOutPacket&) const override; // 0x0075EC30
    virtual void Read(SumoNet::NetInPacket&) override; // 0x0075EC60

    void SetParameters(::eGameResult result, unsigned int all);
    void GetParameters(::eGameResult &result, unsigned int &all);  // 0x007AFE60 folded into NetMessage_RaceModeEvent0::GetParameters on PC

    NetMessage_RaceComplete();  // 0x0075EC10 [vtable-ref]

    int m_gameResult; // +0x8
    unsigned int m_forceRacersToFinish; // +0xC
};
