// The respot message for one racer: its id, position, forward and up directions, speed, keep-speed flag, respot
// type, line and drive mode. Write and Read send the fields in that order.
#include "NetMessage_RespotRacer.h"
#include "RacerAllStarPower.h"
#include "Racer.h"
#include "ServiceList.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlSimd.h"
#include "NetVecCompress.h"
#include "RaceNetMessageFactory.h"
#include "Libraries/SumoNet/SumoNet/SumoNetFloatCompress.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "VehicleAudioTweaks.h"

using SlSimdMath::SlVector4;

namespace
{
	const int kRespotType_Max = 12;

	// bit counts of the packed fields
	const unsigned int kDirectionBits = 24;
	const unsigned char kSpeedBits = 16;
	const int kLineBits = 3;

	// range the speed is packed into
	const float kSpeed_Min = 0.0f;
	const float kSpeed_Max = 256.0f;
}

// A new message: nothing to respot yet, driving mode eDriveMode_Any.
NetMessage_RespotRacer::NetMessage_RespotRacer()
	: SumoNet::NetMessage(RaceNetMessageFactory::kMessage_RespotRacer), m_racerIndex(0), m_position(0)
{
	m_compressedForward = 0;
	m_compressedUp = 0;
	m_compressedSpeed = 0;
	m_keepSpeed = false;
	m_respotType = 0;
	m_lineEncoded = 0;
	m_driveMode = eDriveMode_Any;
}

void NetMessage_RespotRacer::Write(SumoNet::NetOutPacket& packet) const
{
	packet.Write(m_racerIndex, 0, RaceHandler::kMaxRacers - 1);
	m_position.Write(packet);
	packet.Write(static_cast<unsigned int>(m_compressedForward), static_cast<int>(kDirectionBits));
	packet.Write(static_cast<unsigned int>(m_compressedUp), static_cast<int>(kDirectionBits));
	packet.Write(m_compressedSpeed, static_cast<int>(kSpeedBits));
	packet.WriteBool(m_keepSpeed);
	packet.Write(static_cast<int>(m_respotType), 0, kRespotType_Max);
	packet.Write(static_cast<unsigned int>(m_lineEncoded), kLineBits);
	packet.Write(static_cast<int>(m_driveMode), 0, eDriveMode_Any);
}

void NetMessage_RespotRacer::Read(SumoNet::NetInPacket& packet)
{
	m_racerIndex = packet.Read(0, RaceHandler::kMaxRacers - 1);
	m_position.Read(packet);
	m_compressedForward = packet.Read(static_cast<int>(kDirectionBits));
	m_compressedUp = packet.Read(static_cast<int>(kDirectionBits));
	m_compressedSpeed = packet.Read(static_cast<int>(kSpeedBits));
	m_keepSpeed = packet.ReadBool();
	m_respotType = packet.Read(0, kRespotType_Max);
	m_lineEncoded = packet.Read(kLineBits);
	m_driveMode = packet.Read(0, eDriveMode_Any);
}

void NetMessage_RespotRacer::SetRacerIndex(unsigned int index)
{
	m_racerIndex = index;
}

int NetMessage_RespotRacer::GetRacerIndex()
{
	return m_racerIndex;
}

void NetMessage_RespotRacer::SetParameters(const SlVector4& position, const SlVector4& forward, const SlVector4& up,
	float speed, bool flag, unsigned int respotType, int value,
	unsigned int driveMode)
{
	m_position.SetVector(position);
	Net3DVectorCompress(kDirectionBits, forward, m_compressedForward);
	Net3DVectorCompress(kDirectionBits, up, m_compressedUp);
	m_compressedSpeed = SumoNet::NetFloatCompress(kSpeedBits, speed, kSpeed_Min, kSpeed_Max);
	m_keepSpeed = flag;
	m_respotType = respotType;
	m_lineEncoded = value + 1;         // sent unsigned in 3 bits, so -1 travels as 0
	m_driveMode = driveMode;
}

void NetMessage_RespotRacer::GetParameters(SlVector4& position, SlVector4& forward, SlVector4& up, float& speed,
	bool& flag, unsigned int& respotType, int& value,
	unsigned int& driveMode)
{
	position = m_position.GetVector();
	Net3DVectorDecompress(kDirectionBits, m_compressedForward, forward);
	Net3DVectorDecompress(kDirectionBits, m_compressedUp, up);
	speed = SumoNet::NetFloatDecompress(kSpeedBits, m_compressedSpeed, kSpeed_Min, kSpeed_Max);
	flag = m_keepSpeed;
	respotType = m_respotType;
	value = m_lineEncoded - 1;
	driveMode = m_driveMode;
}

NetMessage_RespotRacer::~NetMessage_RespotRacer()
{
}
