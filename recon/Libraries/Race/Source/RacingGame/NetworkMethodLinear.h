#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/NetCompressedVector.h"
#include "Libraries/Race/Source/RacerCompressedPosition.h"
#include "Libraries/Race/Source/NetworkMethodBase.h"

class Racer;
class RacerNetworkService;
namespace SlSimdMath { class SlVector4; }
namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetMatchPeer; }
namespace SumoNet { class NetOutPacket; }

class NetworkMethodLinear : public NetworkMethodBase
{
public:
    virtual ~NetworkMethodLinear(); // 0x008A9070
    virtual void UpdateLocal(float) override; // 0x0068CB30
    virtual void UpdateRemote(float) override; // 0x008A9110
    virtual void WritePacket(SumoNet::NetOutPacket&) override; // 0x008A9B00
    virtual void ReadPacket(SumoNet::NetInPacket&, SumoNet::NetMatchPeer*, bool) override; // 0x008A8F60
    virtual int GetPacketDataSize() override; // 0x008A9040
    virtual int IsValidData() override; // 0x008A9060
    virtual void ResetMethod() override; // 0x008A9E90

    NetworkMethodLinear(Racer*, RacerNetworkService*);  // 0x008A9EB0 [scored]

    unsigned int m_time; // +0xC
    SlSimdMath::SlVector4 m_position; // +0x10
    SlSimdMath::SlVector4 m_velocity; // +0x20
    SlSimdMath::SlVector4 m_orientation; // +0x30
    RacerCompressedPosition m_compressedPosition; // +0x40
    NetCompressedVector m_compressedVelocity; // +0xC8
};

// bits an orientation takes in a packet
const unsigned int kOrientationBits = 0x1D;
