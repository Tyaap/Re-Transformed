#pragma once
#include "VecLinearLeastSquares.h"
#include "Libraries/Race/Source/NetCompressedVector.h"
#include "Libraries/Race/Source/RacerCompressedPosition.h"
#include "Libraries/Race/Source/NetworkMethodBase.h"

class Racer;
class RacerNetworkService;
namespace SlSimdMath { class SlVector4; }
namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetMatchPeer; }
namespace SumoNet { class NetOutPacket; }

class NetworkMethodLinearLeastSquares : public NetworkMethodBase
{
public:
    virtual ~NetworkMethodLinearLeastSquares(); // 0x008A81D0
    virtual void Init() override; // 0x008A7EC0
    virtual void UpdateLocal(float) override; // 0x008A8270
    virtual void UpdateRemote(float) override; // 0x008A85D0
    virtual void WritePacket(SumoNet::NetOutPacket&) override; // 0x008A8E20
    virtual void ReadPacket(SumoNet::NetInPacket&, SumoNet::NetMatchPeer*, bool) override; // 0x008A8EC0
    virtual int GetPacketDataSize() override; // 0x008A7F10
    virtual int IsValidData() override; // 0x008A7F30
    virtual void ResetMethod() override; // 0x008A7EF0

    void ExtrapolateAndCompress();  // 0x008A7F60
    void DecompressAndInterpolate(SumoNet::NetMatchPeer*);  // 0x008A8020
    NetworkMethodLinearLeastSquares(Racer*, RacerNetworkService*);  // 0x008A8120

    float m_time; // +0xC
    VecLinearLeastSquares m_positionFit; // +0x10
    VecLinearLeastSquares m_velocityFit; // +0xC0
    SlSimdMath::SlVector4 m_orientation; // +0x170
    int m_packedOrientation; // +0x180
    RacerCompressedPosition m_position; // +0x184
    NetCompressedVector m_velocity; // +0x20C
};
