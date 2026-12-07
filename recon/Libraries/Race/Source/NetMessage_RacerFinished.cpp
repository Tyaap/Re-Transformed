#include "SlMemory/Common/SlMemory.h"
#include "NetMessage_RacerFinished.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/Race/Source/RaceNetMessageFactory.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// Tells the other machines that a racer has finished: after the generic racer part, four bytes
// (the race time, sent as its bits) and a value of the range 0..5 (five bits).
// m_finishTime is a descriptive name for the word
// which SetFinishTime fills with the argument's bits (the write below treats the same member as an
// integer range value, so it holds a value of both kinds in
// different paths).

namespace
{
	const int kBytesLength = 4;
	const int kRangeMin = 0;
	const int kRangeMax = 5;
}

void NetMessage_RacerFinished::SetReason(::eFinishReason reason)
{
	m_reason = static_cast<int>(reason);
}

// message type 0x14: no finish time or position yet
NetMessage_RacerFinished::NetMessage_RacerFinished() : ::NetMessage_GenericRacer(RaceNetMessageFactory::kMessage_RacerFinished)
{
	m_finishTime = 0.0f;
	m_reason = 0;
}

void NetMessage_RacerFinished::Write(SumoNet::NetOutPacket& packet) const
{
	NetMessage_GenericRacer::Write(packet);
	packet.WriteBytes(reinterpret_cast<const unsigned char*>(&m_finishTime), kBytesLength);
	packet.Write(m_reason, kRangeMin, kRangeMax);
}

void NetMessage_RacerFinished::Read(SumoNet::NetInPacket& packet)
{
	NetMessage_GenericRacer::Read(packet);
	packet.ReadBytes(reinterpret_cast<unsigned char*>(&m_finishTime), kBytesLength);
	m_reason = packet.Read(kRangeMin, kRangeMax);
}

void NetMessage_RacerFinished::SetFinishTime(float time)
{
	m_finishTime = time;
}

float NetMessage_RacerFinished::GetFinishTime()
{
	return m_finishTime;
}

::eFinishReason NetMessage_RacerFinished::GetReason()
{
	return static_cast< ::eFinishReason>(m_reason);
}

NetMessage_RacerFinished::~NetMessage_RacerFinished()
{
}
