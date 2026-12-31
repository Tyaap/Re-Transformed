#include "SlMemory/Common/SlMemory.h"
#include "NetMessage_GenericRacer.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "VehicleAudioTweaks.h"

NetMessage_GenericRacer::NetMessage_GenericRacer(RaceNetMessageFactory::EMessageType messageType)
	: SumoNet::NetMessage(static_cast<unsigned char>(messageType))
{
	m_racerIndex = 0;
}

void NetMessage_GenericRacer::SetRacerIndex(int index)
{
	m_racerIndex = index;
}

int NetMessage_GenericRacer::GetRacerIndex()
{
	return m_racerIndex;
}

void NetMessage_GenericRacer::Write(SumoNet::NetOutPacket& packet) const
{
	packet.Write(m_racerIndex, 0, RaceHandler::kMaxRacers);
}

void NetMessage_GenericRacer::Read(SumoNet::NetInPacket& packet)
{
	m_racerIndex = packet.Read(0, RaceHandler::kMaxRacers);
}

NetMessage_GenericRacer::~NetMessage_GenericRacer()
{
}
