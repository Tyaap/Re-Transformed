#pragma once
#include "Libraries/SumoNet/SumoNet/NetMessage.h"
#include "RaceNetMessageFactory.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_GenericRacer : public SumoNet::NetMessage
{
public:
	virtual ~NetMessage_GenericRacer(); // 0x00852DC0
	virtual void Write(SumoNet::NetOutPacket&) const override; // 0x00707C50
	virtual void Read(SumoNet::NetInPacket&) override; // 0x00707C70

	NetMessage_GenericRacer(RaceNetMessageFactory::EMessageType messageType);  // 0x00707C30
	void SetRacerIndex(int index);
	int GetRacerIndex();  // 0x00707470 folded into SeNodeBase::GetFileClassSize on PC

	int m_racerIndex; // +0x8
};
