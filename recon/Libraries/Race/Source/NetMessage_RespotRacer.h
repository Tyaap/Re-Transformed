#pragma once
#include "RacerCompressedPosition.h"
#include "Libraries/SumoNet/SumoNet/NetMessage.h"

namespace SlSimdMath { class SlVector4; }
namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_RespotRacer : public SumoNet::NetMessage
{
public:
	virtual ~NetMessage_RespotRacer(); // 0x00707600
	virtual void Write(SumoNet::NetOutPacket&) const override; // 0x00707330
	virtual void Read(SumoNet::NetInPacket&) override; // 0x007073D0

	NetMessage_RespotRacer();  // 0x007072A0
	void SetRacerIndex(unsigned int);
	int GetRacerIndex();  // 0x00707470 folded into SeNodeBase::GetFileClassSize on PC
	void SetParameters(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, float, bool, unsigned int, int, unsigned int);  // 0x00707480
	void GetParameters(SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, float&, bool&, unsigned int&, int&, unsigned int&);  // 0x00707510

	int m_racerIndex; // +0x8
	RacerCompressedPosition m_position; // +0xC
	int m_compressedForward; // +0x94
	int m_compressedUp; // +0x98
	unsigned int m_compressedSpeed; // +0x9C
	bool m_keepSpeed; // +0xA0
	unsigned int m_respotType; // +0xA4
	int m_lineEncoded; // +0xA8
	unsigned int m_driveMode; // +0xAC
};
