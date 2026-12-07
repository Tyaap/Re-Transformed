#pragma once
#include "Libraries/SumoNet/SumoNet/NetMessage.h"
#include "Libraries/Race/Source/RaceNetMessageFactory.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_GenericRacer : public SumoNet::NetMessage
{
public:
    virtual ~NetMessage_GenericRacer(); // 0x00852DC0
    virtual void Write(SumoNet::NetOutPacket&) const override; // 0x00707C50
    virtual void Read(SumoNet::NetInPacket&) override; // 0x00707C70

    NetMessage_GenericRacer(RaceNetMessageFactory::EMessageType messageType);
    void SetRacerIndex(int index);
    int GetRacerIndex();  // 0x00707470 folded into SeNodeBase::GetFileClassSize on PC

    // NetMessage_GenericRacer(RaceNetMessageFactory::EMessageType);  // 0x00707C30 [vtable-ref]

    int m_racerId; // +0x8
};
