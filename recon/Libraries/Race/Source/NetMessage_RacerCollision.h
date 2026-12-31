#pragma once
#include "Libraries/SumoNet/SumoNet/NetMessage.h"
#include "RaceNetMessageFactory.h"

namespace NetCollidable { class NetCollidableObject; }
namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_RacerCollision : public SumoNet::NetMessage
{
public:
	virtual ~NetMessage_RacerCollision(); // 0x00852DC0
	virtual void Write(SumoNet::NetOutPacket&) const override; // 0x007B00C0
	virtual void Read(SumoNet::NetInPacket&) override; // 0x007B0120

	NetMessage_RacerCollision(RaceNetMessageFactory::EMessageType messageType);  // 0x007B0050

	void SetParameters(int racerId, NetCollidable::NetCollidableObject* pCollidable);  // 0x007B0080
	void GetParameters(int& racerId, NetCollidable::NetCollidableObject*& pCollidable);  // 0x007B00A0

	int m_racerId; // +0x8
	NetCollidable::NetCollidableObject* m_pCollidable; // +0xC
};
