#pragma once
#include "Libraries/SumoNet/SumoNet/NetMessage.h"
#include "RaceNetMessageFactory.h"

namespace NetCollidable { class NetCollidableObject; }
namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_GenericCollidable : public SumoNet::NetMessage
{
public:
	virtual ~NetMessage_GenericCollidable(); // 0x00852DC0
	virtual void Write(SumoNet::NetOutPacket&) const override; // 0x007B0310
	virtual void Read(SumoNet::NetInPacket&) override; // 0x007B0350

	NetMessage_GenericCollidable(RaceNetMessageFactory::EMessageType messageType);  // 0x007B02F0
	void SetObject(NetCollidable::NetCollidableObject* object);
	NetCollidable::NetCollidableObject* GetObject();

	NetCollidable::NetCollidableObject* m_pCollidable; // +0x8
};
