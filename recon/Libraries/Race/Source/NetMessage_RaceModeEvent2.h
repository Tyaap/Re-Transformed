#pragma once
#include "Libraries/SumoNet/SumoNet/NetMessage.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_RaceModeEvent2 : public SumoNet::NetMessage
{
public:
	virtual ~NetMessage_RaceModeEvent2(); // 0x00852DC0
	virtual void Write(SumoNet::NetOutPacket&) const override; // 0x00852920
	virtual void Read(SumoNet::NetInPacket&) override; // 0x00852980
	virtual void SetParameters(int racer, int event, int first, int second); // 0x008529E0
	virtual void GetParameters(int& racer, int& event, int& first, int& second); // 0x00852A00

	NetMessage_RaceModeEvent2();  // 0x008528F0

	int m_racer; // +0x8
	int m_event; // +0xC
	int m_first; // +0x10
	int m_second; // +0x14
};
