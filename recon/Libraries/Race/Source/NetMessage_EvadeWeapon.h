#pragma once
#include "NetMessage_RacerCollision.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_EvadeWeapon : public ::NetMessage_RacerCollision
{
public:
    virtual ~NetMessage_EvadeWeapon(); // 0x007FB3E0
    virtual void Write(SumoNet::NetOutPacket&) const override; // 0x007FB370
    virtual void Read(SumoNet::NetInPacket&) override; // 0x007FB3B0

    unsigned int GetDestroyWeapon() const;
    unsigned int GetEvaded() const;

    NetMessage_EvadeWeapon();  // 0x007FB350

    unsigned int m_destroyWeapon; // +0x10
    unsigned int m_evaded; // +0x14
};
