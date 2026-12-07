// The destructor calls the non-deleting ~NetMessage, which only stores the
// SumoNet::NetMessage vtable.
// m_detonated is a 32-bit value that travels as one bit ("is it 1?"); its meaning is not known
// from this file, so it keeps its offset name.
// Identifiers that are not from the matched symbols
// (the k* constant) are descriptive guesses.
#include "SlMemory/Common/SlMemory.h"
#include "NetMessage_DetonateWeapon.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/Race/Source/RaceNetMessageFactory.h"

NetMessage_DetonateWeapon::NetMessage_DetonateWeapon()
	: NetMessage_GenericCollidable(RaceNetMessageFactory::kMessage_DetonateWeapon)
{
	m_detonated = 0;
}

void NetMessage_DetonateWeapon::Write(SumoNet::NetOutPacket& packet) const
{
	NetMessage_GenericCollidable::Write(packet);
	packet.WriteBool(m_detonated == 1);
}

void NetMessage_DetonateWeapon::Read(SumoNet::NetInPacket& packet)
{
	NetMessage_GenericCollidable::Read(packet);
	// Reading the returned byte as a bool gives the same value for 0 and 1.
	m_detonated = (packet.ReadBool() == true);
}

NetMessage_DetonateWeapon::~NetMessage_DetonateWeapon()
{
}
