#pragma once
#include "Libraries/SumoNet/SumoNet/NetMessage.h"
#include "RaceNetMessageFactory.h"

namespace NetCollidable { class NetCollidableObject; }
namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_HandleCollision : public SumoNet::NetMessage
{
public:
	virtual ~NetMessage_HandleCollision(); // 0x00852DC0
	virtual void Write(SumoNet::NetOutPacket&) const override; // 0x007AFE80
	virtual void Read(SumoNet::NetInPacket&) override; // 0x007AFF40

	NetMessage_HandleCollision(RaceNetMessageFactory::EMessageType messageType);  // 0x007AFE30
	void SetObjects(NetCollidable::NetCollidableObject* objectA, NetCollidable::NetCollidableObject* objectB);
	void GetObjects(NetCollidable::NetCollidableObject*& a, NetCollidable::NetCollidableObject*& b);

	NetCollidable::NetCollidableObject* m_pCollidableA; // +0x8
	NetCollidable::NetCollidableObject* m_pCollidableB; // +0xC
};
