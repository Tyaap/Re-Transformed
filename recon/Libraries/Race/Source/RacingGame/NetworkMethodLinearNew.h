#pragma once
#include "Libraries/Race/Source/InterpolatePosition.h"
#include "Libraries/Race/Source/NetworkMethodBase.h"

class Racer;
class RacerNetworkService;
namespace SlSimdMath { class SlVector4; }
namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetMatchPeer; }
namespace SumoNet { class NetOutPacket; }

class NetworkMethodLinearNew : public NetworkMethodBase
{
public:
    virtual ~NetworkMethodLinearNew(); // 0x008AA0C0
    virtual void Init() override; // 0x008A9F60
    virtual void UpdateLocal(float) override; // 0x0068CB30
    virtual void UpdateRemote(float) override; // 0x008AA150
    virtual void WritePacket(SumoNet::NetOutPacket&) override; // 0x008AA990
    virtual void ReadPacket(SumoNet::NetInPacket&, SumoNet::NetMatchPeer*, bool) override; // 0x008A9F70
    virtual int GetPacketDataSize() override; // 0x008AA010
    virtual int IsValidData() override; // 0x008AA020
    virtual void ResetMethod() override; // 0x008AA030

    NetworkMethodLinearNew(Racer*, RacerNetworkService*);  // 0x008AA050 [file-fp]

    InterpolatePosition m_interpolation; // +0x10
    SlSimdMath::SlVector4 m_remoteOrientation; // +0xB0
    int m_packetsReceived; // +0xC0
};
