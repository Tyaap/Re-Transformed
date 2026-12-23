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
	int GetStunt() const;  // 0x00707130
	void SetStunt(int);  // 0x007070B0 folded with NetMessage_StartBoostLevel::SetBoostLevel on PC

	int m_stuntPlusOne; // +0xC
};
