#pragma once
#include "Libraries/SumoNet/SumoNet/NetMessage.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_RaceModeEvent0 : public SumoNet::NetMessage
{
public:
    virtual ~NetMessage_RaceModeEvent0(); // 0x00852DC0
    virtual void Write(SumoNet::NetOutPacket&) const override; // 0x00852E00
    virtual void Read(SumoNet::NetInPacket&) override; // 0x00852E40
    virtual void SetParameters(int, int); // 0x00852680
    virtual void GetParameters(int&, int&); // 0x007AFE60

    NetMessage_RaceModeEvent0();  // 0x00852660 [vtable-ref]
    static int ConvertEventToIndex(int);  // 0x008526A0 [callgraph3]
    static int ConvertIndexToEvent(unsigned int);  // 0x00852750

    int m_racer; // +0x8
    int m_event; // +0xC
};
