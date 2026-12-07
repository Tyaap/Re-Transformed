#pragma once

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

namespace SumoNet {
class NetMessage
{
public:
    virtual ~NetMessage() {} // 0x00488AB0
    virtual void Write(SumoNet::NetOutPacket&) const {} // 0x0068CB30
    virtual void Read(SumoNet::NetInPacket&) {} // 0x0068CB30

    NetMessage(unsigned char);  // 0x0048B130 [callgraph3]

    unsigned char m_type; // +0x4
};
}
