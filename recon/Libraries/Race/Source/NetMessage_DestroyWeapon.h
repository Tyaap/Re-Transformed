#pragma once
#include "NetMessage_GenericCollidable.h"

class Racer;
namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_DestroyWeapon : public ::NetMessage_GenericCollidable
{
public:
    virtual ~NetMessage_DestroyWeapon(); // 0x007FB310
    virtual void Write(SumoNet::NetOutPacket&) const override; // 0x007FB270
    virtual void Read(SumoNet::NetInPacket&) override; // 0x007FB2B0

    NetMessage_DestroyWeapon();  // 0x007FB250
    Racer * GetRacer() const;  // 0x007FB300

    Racer * m_pRacer; // +0xC
};
