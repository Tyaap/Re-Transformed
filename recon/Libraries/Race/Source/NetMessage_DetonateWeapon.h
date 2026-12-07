#pragma once
#include "NetMessage_GenericCollidable.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_DetonateWeapon : public ::NetMessage_GenericCollidable
{
public:
    virtual ~NetMessage_DetonateWeapon(); // 0x007FB4B0
    virtual void Write(SumoNet::NetOutPacket&) const override; // 0x007FB440
    virtual void Read(SumoNet::NetInPacket&) override; // 0x007FB470

    NetMessage_DetonateWeapon();  // 0x007FB420

    unsigned int m_detonated; // +0xC
};
