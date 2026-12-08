#include "SlMemory/Common/SlMemory.h"
#include "NetMessage_GenericRacer.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "VehicleAudioTweaks.h"

NetMessage_GenericRacer::NetMessage_GenericRacer(RaceNetMessageFactory::EMessageType messageType)
	: SumoNet::NetMessage(static_cast<unsigned char>(messageType))
{
	m_racerId = 0;
}

void NetMessage_GenericRacer::SetRacerIndex(int index)
{
	m_racerId = index;
}

int NetMessage_GenericRacer::GetRacerIndex()
{
	return m_racerId;
}

void NetMessage_GenericRacer::Write(SumoNet::NetOutPacket& packet) const
{
	packet.Write(m_racerId, 0, RaceHandler::kMaxRacers);
}

void NetMessage_GenericRacer::Read(SumoNet::NetInPacket& packet)
{
	m_racerId = packet.Read(0, RaceHandler::kMaxRacers);
}

NetMessage_GenericRacer::~NetMessage_GenericRacer()
{
}
