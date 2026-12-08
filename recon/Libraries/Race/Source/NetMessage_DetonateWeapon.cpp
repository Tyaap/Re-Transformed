// m_detonated is sent as one bit: whether it is 1.
#include "SlMemory/Common/SlMemory.h"
#include "NetMessage_DetonateWeapon.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "RaceNetMessageFactory.h"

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
