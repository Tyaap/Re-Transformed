#pragma once

class SlBody;
class SlBodyTimeStep;
class SlCollisionPoint;
namespace SlSimdMath { class SlVector4; }

class RacerCollisionResponseVehicleVehicle
{
public:
    void Reset();  // 0x0075B850 (folded empty body)
    ~RacerCollisionResponseVehicleVehicle();  // 0x0075B850 (folded empty body)
    void Update(float);  // 0x0068CB30 folded into SumoNet::NetSteamServer::OnP2PSessionConnectFail on PC (empty; called by RacerCollisionResponseCar/Boat/Plane::Update)
    RacerCollisionResponseVehicleVehicle(unsigned int);
    unsigned int Process(SlCollisionPoint*, const SlSimdMath::SlVector4&, SlBody*, const SlBodyTimeStep&);  // 0x008D4E50

    unsigned int m_keepLevel; // +0x0
};
