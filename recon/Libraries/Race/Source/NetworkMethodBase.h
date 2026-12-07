#pragma once

class Racer;
class RacerNetworkService;
namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetMatchPeer; }
namespace SumoNet { class NetOutPacket; }

class NetworkMethodBase
{
public:
    virtual ~NetworkMethodBase(); // 0x008D95B0
    virtual void Init(); // 0x0075B850
    virtual void UpdateLocal(float) = 0;
    virtual void UpdateRemote(float) = 0;
    virtual void WritePacket(SumoNet::NetOutPacket&) = 0;
    virtual void ReadPacket(SumoNet::NetInPacket&, SumoNet::NetMatchPeer*, bool) = 0;
    virtual int GetPacketDataSize() = 0;
    virtual int IsValidData() = 0;
    virtual void ResetMethod() {} // 0x0075B850

    NetworkMethodBase(Racer*, RacerNetworkService*);  // 0x008D9580

    Racer * m_pRacer; // +0x4
    RacerNetworkService * m_pService; // +0x8
};
