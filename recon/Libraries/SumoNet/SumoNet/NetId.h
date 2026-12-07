#pragma once

namespace SumoNet { class NetInPacket; class NetOutPacket; }

namespace SumoNet {
class NetId
{
public:
    NetId(const unsigned short &data) { m_uData = data; }
    operator unsigned short() const;
    NetId();  // 0x0047ECE0
    bool IsInitialised() const;  // 0x0047ECF0
    void Read(SumoNet::NetInPacket*);  // 0x0047ED00
    void Write(SumoNet::NetOutPacket*) const;  // in line only (console build: NetId::Write)
    void Reset();  // in line only (console build: NetId::Reset)
    SumoNet::NetId GetPeerId() const;  // 0x0047ED30
    int GetUserNum() const;  // 0x0047ED50
    // operator unsigned short() const;  // 0x0047ED60

    unsigned short m_uData; // +0x0
};
}

// the machine's id (bits 3 and up)
const unsigned short kPeerIdMask = 0xFFF8;
