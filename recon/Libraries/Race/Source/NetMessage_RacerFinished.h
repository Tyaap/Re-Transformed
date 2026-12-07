#pragma once
#include "Libraries/Race/Source/RacingGame/eFinishReason.h"
#include "NetMessage_GenericRacer.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_RacerFinished : public ::NetMessage_GenericRacer
{
public:
    virtual ~NetMessage_RacerFinished(); // 0x0075EBD0
    virtual void Write(SumoNet::NetOutPacket&) const override; // 0x0075EB50
    virtual void Read(SumoNet::NetInPacket&) override; // 0x0075EB80

    ::eFinishReason GetReason();  // 0x007B02A0 folded into NetMessage_RacerWeaponPodCollision::GetWeaponType on PC

    void SetReason(::eFinishReason);  // 0x00609E80
    NetMessage_RacerFinished();  // 0x0075EB30
    void SetFinishTime(float);  // 0x0075EBB0
    float GetFinishTime();  // 0x0075EBC0

    float m_finishTime; // +0xC
    int m_reason; // +0x10
};
