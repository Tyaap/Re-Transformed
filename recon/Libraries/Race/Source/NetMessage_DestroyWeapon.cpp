#include "NetMessage_DestroyWeapon.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Racer.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "RaceNetMessageFactory.h"
#include "VehicleAudioTweaks.h"

namespace
{
	// The racer index travels in the range 0..10; 10 is sent when there is no racer, and Read
	// treats anything that is not below 10 as "no racer".
	const int kRacerIndexMin = 0;
}

NetMessage_DestroyWeapon::NetMessage_DestroyWeapon()
	: NetMessage_GenericCollidable(RaceNetMessageFactory::kMessage_DestroyWeapon)
{
	m_pRacer = 0;
}

void NetMessage_DestroyWeapon::Write(SumoNet::NetOutPacket& packet) const
{
	NetMessage_GenericCollidable::Write(packet);

	if (m_pRacer != 0)
	{
		packet.Write(m_pRacer->m_index, kRacerIndexMin, RaceHandler::kMaxRacers);
	}
	else
	{
		packet.Write(RaceHandler::kMaxRacers, kRacerIndexMin, RaceHandler::kMaxRacers);
	}
}

void NetMessage_DestroyWeapon::Read(SumoNet::NetInPacket& packet)
{
	NetMessage_GenericCollidable::Read(packet);

	const unsigned int racerIndex = static_cast<unsigned int>(packet.Read(kRacerIndexMin, RaceHandler::kMaxRacers));
	if (racerIndex < static_cast<unsigned int>(RaceHandler::kMaxRacers))
	{
		m_pRacer = RaceHandler::GetCar(static_cast<int>(racerIndex));
	}
	else
	{
		m_pRacer = 0;
	}
}

Racer* NetMessage_DestroyWeapon::GetDestroyer() const
{
	return m_pRacer;
}

NetMessage_DestroyWeapon::~NetMessage_DestroyWeapon()
{
}
