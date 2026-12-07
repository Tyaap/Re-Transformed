#pragma once
#include "Libraries/SumoNet/SumoNet/NetMessage.h"
#include "Libraries/Race/Source/RaceNetMessageFactory.h"

namespace NetCollidable { class NetCollidableObject; }
namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_RacerCollision : public SumoNet::NetMessage
{
public:
    virtual ~NetMessage_RacerCollision(); // 0x00852DC0
    virtual void Write(SumoNet::NetOutPacket&) const override; // 0x007B00C0
    virtual void Read(SumoNet::NetInPacket&) override; // 0x007B0120

    NetMessage_RacerCollision(RaceNetMessageFactory::EMessageType messageType);

    // NetMessage_RacerCollision(RaceNetMessageFactory::EMessageType);  // 0x007B0050 [vtable-ref]
    void SetParameters(int, NetCollidable::NetCollidableObject*);  // 0x007B0080 [scored]
    void GetParameters(int&, NetCollidable::NetCollidableObject*&);  // 0x007B00A0 [file-fp]

    int m_racerId; // +0x8
    NetCollidable::NetCollidableObject * m_pCollidable; // +0xC
};
