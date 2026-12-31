#pragma once
#include "Libraries/SumoNet/SumoNet/NetMessage.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_RaceModeEvent1 : public SumoNet::NetMessage
{
public:
	virtual ~NetMessage_RaceModeEvent1(); // 0x00852DC0
	virtual void Write(SumoNet::NetOutPacket&) const override; // 0x00852800
	virtual void Read(SumoNet::NetInPacket&) override; // 0x00852870
	virtual void SetParameters(int racer, int event, int parameter); // 0x008528D0
	virtual void GetParameters(int& racer, int& event, int& parameter); // 0x00707A10

	NetMessage_RaceModeEvent1();  // 0x008527E0

	int m_racer; // +0x8
	int m_event; // +0xC
	int m_parameter; // +0x10
};
