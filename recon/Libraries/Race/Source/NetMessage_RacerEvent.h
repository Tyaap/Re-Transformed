#pragma once
#include "Libraries/SumoNet/SumoNet/NetMessage.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_RacerEvent : public SumoNet::NetMessage
{
public:
    virtual ~NetMessage_RacerEvent(); // 0x00852DC0
    virtual void Write(SumoNet::NetOutPacket&) const override; // 0x00707B70
    virtual void Read(SumoNet::NetInPacket&) override; // 0x00707BD0

    NetMessage_RacerEvent();  // 0x007079F0 [vtable-ref]
    int ConvertEventToIndex(int) const;  // 0x00707A30
    int ConvertIndexToEvent(int) const;  // 0x00707AE0

    int m_racerId; // +0x8
    int m_event; // +0xC
    int m_otherRacerId; // +0x10
};
