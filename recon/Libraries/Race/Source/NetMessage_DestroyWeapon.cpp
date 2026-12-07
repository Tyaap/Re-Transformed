// Identifiers that are not from the matched symbols are
// descriptive guesses: GetRacer, m_pRacer, the k* constants and the locals.
#include "NetMessage_DestroyWeapon.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/Race/Source/RaceNetMessageFactory.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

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

// The index is compared with 10 unsigned and then the body of RaceHandler::GetCar is repeated
// (m_ppCar non-null, index >= 0, index < m_iNumCarsInRace). GetCar is not written inline in the
// generated header, so this calls it instead.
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

Racer* NetMessage_DestroyWeapon::GetRacer() const
{
	return m_pRacer;
}

NetMessage_DestroyWeapon::~NetMessage_DestroyWeapon()
{
}
