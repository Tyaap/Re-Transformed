#pragma once
#include "Libraries/SumoNet/SumoNet/NetMessage.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_StartBoostLevel : public SumoNet::NetMessage
{
public:
	virtual ~NetMessage_StartBoostLevel(); // 0x00852DC0
	virtual void Write(SumoNet::NetOutPacket&) const override; // 0x00707050
	virtual void Read(SumoNet::NetInPacket&) override; // 0x00707080

	NetMessage_StartBoostLevel();  // 0x00707030
	void SetRacerIndex(int index);
	int GetRacerIndex();  // 0x00707470 folded into SeNodeBase::GetFileClassSize on PC
	void SetBoostLevel(int level);  // 0x007070B0
	int GetBoostLevel() const;  // 0x00707130 folded into NetMessage_PerformStunt::GetDirection on PC

	int m_racerId; // +0x8
	int m_levelPlusOne; // +0xC
};
