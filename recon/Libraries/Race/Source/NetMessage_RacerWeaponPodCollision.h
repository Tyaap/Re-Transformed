#pragma once
#include "NetMessage_RacerCollision.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_RacerWeaponPodCollision : public ::NetMessage_RacerCollision
{
public:
    virtual ~NetMessage_RacerWeaponPodCollision(); // 0x007B02B0
    virtual void Write(SumoNet::NetOutPacket&) const override; // 0x007B0220
    virtual void Read(SumoNet::NetInPacket&) override; // 0x007B0260

    void SetWeaponType(unsigned int);
    void SetWeaponCount(unsigned int);

    NetMessage_RacerWeaponPodCollision();  // 0x007B01F0
    int GetWeaponType() const;  // 0x007B02A0

    int m_weaponType; // +0x10
    int m_weaponCount; // +0x14
};
