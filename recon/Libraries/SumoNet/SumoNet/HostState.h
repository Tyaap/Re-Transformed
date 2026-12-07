#pragma once

namespace SumoNet { class HostManager; }
namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

namespace SumoNet {
class HostState
{
public:
    virtual ~HostState() {} // 0x0047DA10
    virtual void Write(SumoNet::NetOutPacket&) const = 0;
    virtual void Read(SumoNet::NetInPacket&) = 0;
    virtual void WriteProperty(unsigned int, SumoNet::NetOutPacket&) const = 0;
    virtual void ReadProperty(SumoNet::NetInPacket&) = 0;
    virtual int CalculateChecksum() const = 0;

    HostState() : m_pHostManager(0) {}

    SumoNet::HostManager * m_pHostManager; // +0x4
};
}
