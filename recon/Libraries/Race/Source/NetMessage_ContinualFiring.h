#pragma once
#include "Libraries/SumoNet/SumoNet/NetMessage.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_ContinualFiring : public SumoNet::NetMessage
{
public:
    virtual ~NetMessage_ContinualFiring(); // 0x00852DC0
    virtual void Write(SumoNet::NetOutPacket&) const override; // 0x007FB520
    virtual void Read(SumoNet::NetInPacket&) override; // 0x007FB570

    void GetParameters(int &weaponType, int &racer, int &firing) const;
    int GetCount() const;

    NetMessage_ContinualFiring();  // 0x007FB4F0 [vtable-ref]

    int m_weaponType; // +0x8
    int m_racer; // +0xC
    int m_firing; // +0x10
    int m_count; // +0x14
};
