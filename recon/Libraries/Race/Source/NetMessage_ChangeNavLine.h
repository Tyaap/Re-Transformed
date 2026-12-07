#pragma once
#include "NetCollidableObject.h"
#include "Libraries/SumoNet/SumoNet/NetMessage.h"
#include "Libraries/Race/Source/RaceNetMessageFactory.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_ChangeNavLine : public SumoNet::NetMessage
{
public:
    virtual void Write(SumoNet::NetOutPacket&) const override; // 0x007071B0
    virtual void Read(SumoNet::NetInPacket&) override; // 0x00707220

    NetMessage_ChangeNavLine(RaceNetMessageFactory::EMessageType messageType);
    int GetNavLineIndex();  // 0x007FB300 +0xC, called out of line (the shared +0xC getter)
    NetCollidable::NetCollidableObject *GetWeapon();  // 0x007FB5C0 +0x14, called out of line (the shared +0x14 getter)
    int GetLinePoint();  // 0x007B02A0 +0x10, called out of line (the shared +0x10 getter; descriptive name)

    // NetMessage_ChangeNavLine(RaceNetMessageFactory::EMessageType);  // 0x00707180 [vtable-ref]
    void SetNavLineIndex(int);  // 0x007FB4A0

    int m_racerId; // +0x8
    int m_navLineIndex; // +0xC
    int m_linePoint; // +0x10
    NetCollidable::NetCollidableObject * m_pCollidable; // +0x14
};
