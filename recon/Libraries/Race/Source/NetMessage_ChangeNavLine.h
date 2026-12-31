#pragma once
#include "NetCollidableObject.h"
#include "Libraries/SumoNet/SumoNet/NetMessage.h"
#include "RaceNetMessageFactory.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_ChangeNavLine : public SumoNet::NetMessage
{
public:
	virtual void Write(SumoNet::NetOutPacket&) const override; // 0x007071B0
	virtual void Read(SumoNet::NetInPacket&) override; // 0x00707220

	NetMessage_ChangeNavLine(RaceNetMessageFactory::EMessageType messageType);  // 0x00707180
	void SetRacerIndex(int index);
	int GetRacerIndex();  // 0x00707470 folded into SeNodeBase::GetFileClassSize on PC
	int GetNavLineIndex();  // 0x007FB300
	NetCollidable::NetCollidableObject* GetWeapon();  // 0x007FB5C0
	int GetLinePoint();  // 0x007B02A0

	void SetNavLineIndex(int navLineIndex);  // 0x007FB4A0

	int m_racerIndex; // +0x8
	int m_navLineIndex; // +0xC
	int m_linePoint; // +0x10
	NetCollidable::NetCollidableObject* m_pCollidable; // +0x14
};
