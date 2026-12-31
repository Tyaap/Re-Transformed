#pragma once
#include "NetMessage_GenericRacer.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_PerformStunt : public NetMessage_GenericRacer
{
public:
	virtual ~NetMessage_PerformStunt(); // 0x00707140
	virtual void Write(SumoNet::NetOutPacket&) const override; // 0x007070E0
	virtual void Read(SumoNet::NetInPacket&) override; // 0x00707110

	NetMessage_PerformStunt();  // 0x007070C0
	int GetDirection() const;  // 0x00707130
	void SetDirection(int direction);  // 0x007070B0 folded into NetMessage_StartBoostLevel::SetBoostLevel on PC

	int m_direction; // +0xC
};
