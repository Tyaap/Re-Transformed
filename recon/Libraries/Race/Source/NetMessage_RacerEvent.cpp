// The destructor is NetMessage_ChangeNavLine's, which is defined elsewhere, so it is not defined here.
// ConvertEventToIndex and ConvertIndexToEvent are static here (the matched symbols give `ConvertEventToIndex(int) const`).
// Identifiers that are not from the matched symbols (ConvertIndexToEvent, m_racerId, m_event, m_otherRacerId, locals,
// the k* constants) are descriptive guesses.
#include "SlMemory/Common/SlMemory.h"
#include "NetMessage_RacerEvent.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/Race/Source/eRacerEvent.h"
#include "Libraries/Race/Source/RaceNetMessageFactory.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	// highest event index sent on the wire
	const int kEventIndex_Max = 8;
}

NetMessage_RacerEvent::NetMessage_RacerEvent()
	: SumoNet::NetMessage(RaceNetMessageFactory::kMessage_RacerEvent)
{
	m_racerId = 0;
	m_event = 0;
	// m_otherRacerId is left uninitialised.
}

// event bit -> compact index for the packet; unknown events (including bit 3, value 8) give 0
int NetMessage_RacerEvent::ConvertEventToIndex(int event) const
{
	switch (event)
	{
	case ::eRacerEvent_TransformBoat: return 0;
	case ::eRacerEvent_TransformCar: return 1;
	case ::eRacerEvent_TransformPlane: return 2;
	case ::eRacerEvent_Respot: return 3;
	case ::eRacerEvent_Ghost: return 4;
	case ::eRacerEvent_GhostHittable: return 5;
	case ::eRacerEvent_Eliminated: return 6;
	case ::eRacerEvent_LoseLife: return 7;
	case ::eRacerEvent_GainLife: return 8;
	default:    return 0;
	}
}

// packet index -> event bit. Index 0 gives event 1, which ConvertEventToIndex maps back to 0.
int NetMessage_RacerEvent::ConvertIndexToEvent(int index) const
{
	switch (index)
	{
	case 0:  return ::eRacerEvent_TransformBoat;
	case 1:  return ::eRacerEvent_TransformCar;
	case 2:  return ::eRacerEvent_TransformPlane;
	case 3:  return ::eRacerEvent_Respot;
	case 4:  return ::eRacerEvent_Ghost;
	case 5:  return ::eRacerEvent_GhostHittable;
	case 6:  return ::eRacerEvent_Eliminated;
	case 7:  return ::eRacerEvent_LoseLife;
	case 8:  return ::eRacerEvent_GainLife;
	default: return 0;
	}
}

void NetMessage_RacerEvent::Write(SumoNet::NetOutPacket& packet) const
{
	int racerId = m_racerId;
	if (racerId == -1)
	{
		racerId = RaceHandler::kMaxRacers;
	}

	int otherRacerId = m_otherRacerId;
	if (otherRacerId == -1)
	{
		otherRacerId = RaceHandler::kMaxRacers;
	}

	packet.Write(racerId, 0, RaceHandler::kMaxRacers);
	packet.Write(otherRacerId, 0, RaceHandler::kMaxRacers);
	packet.Write(ConvertEventToIndex(m_event), 0, kEventIndex_Max);
}

void NetMessage_RacerEvent::Read(SumoNet::NetInPacket& packet)
{
	int racerId = packet.Read(0, RaceHandler::kMaxRacers);
	int otherRacerId = packet.Read(0, RaceHandler::kMaxRacers);

	if (racerId == RaceHandler::kMaxRacers)
	{
		racerId = -1;
	}
	m_racerId = racerId;

	if (otherRacerId == RaceHandler::kMaxRacers)
	{
		otherRacerId = -1;
	}
	m_otherRacerId = otherRacerId;

	m_event = ConvertIndexToEvent(packet.Read(0, kEventIndex_Max));
}

NetMessage_RacerEvent::~NetMessage_RacerEvent()
{
}
