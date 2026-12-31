#pragma once
#include "NetCompressedVector.h"
#include "Libraries/Race/Source/RacingGame/SlowdownSeverity.h"
#include "status_type.h"
#include "Libraries/SumoNet/SumoNet/NetMessage.h"

namespace SlSimdMath { class SlVector4; }
namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_WeaponEffect : public SumoNet::NetMessage
{
public:
	virtual ~NetMessage_WeaponEffect(); // 0x00707830
	virtual void Write(SumoNet::NetOutPacket&) const override; // 0x00707760
	virtual void Read(SumoNet::NetInPacket&) override; // 0x007077D0

	NetMessage_WeaponEffect();  // 0x00707690
	int GetRacerIndex();  // 0x00707470 folded into SeNodeBase::GetFileClassSize on PC
	void GetEffectParameters(status_type& type, SlSimdMath::SlVector4& position, SlSimdMath::SlVector4& velocity, unsigned int& effectFlag,
		SlowdownSeverity& severity);  // 0x007078D0

	int m_racerIndex; // +0x8
	int m_variant; // +0xC
	NetCompressedVector m_position; // +0x10
	NetCompressedVector m_velocity; // +0x4C
	unsigned int m_effectFlag; // +0x88
	int m_severity; // +0x8C
};
