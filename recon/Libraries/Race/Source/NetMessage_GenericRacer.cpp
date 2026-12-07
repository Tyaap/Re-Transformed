// The destructor is a deleting destructor that belongs to another file, so it is not defined here.
// Identifiers that are not from the matched symbols
// (m_racerId) are descriptive guesses.
// The constructor's parameter is RaceNetMessageFactory::EMessageType (the matched symbols).
#include "SlMemory/Common/SlMemory.h"
#include "NetMessage_GenericRacer.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

NetMessage_GenericRacer::NetMessage_GenericRacer(RaceNetMessageFactory::EMessageType messageType)
	: SumoNet::NetMessage(static_cast<unsigned char>(messageType))
{
	m_racerId = 0;
}

// No address of its own on the PC: it is the same code as SlAsyncFileJob::SetMaxProcessSize,
// which callers call.
void NetMessage_GenericRacer::SetRacerIndex(int index)
{
	m_racerId = index;
}

// no address of its own on the PC: folded with SeNodeBase::GetFileClassSize 0x00707470 (identical code)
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
