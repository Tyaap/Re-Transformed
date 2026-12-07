// The destructor calls the non-deleting ~NetMessage, which only stores the
// SumoNet::NetMessage vtable.
// m_destroyWeapon and m_evaded are the two unsigned int arguments that
// WeaponManager::OnNetMessage_EvadeWeapon hands to NotifyWeaponTypeOfEvadeMessage (third and
// fourth argument); each travels as one bit. The constructor only clears m_destroyWeapon;
// m_evaded is left uninitialised.
// Identifiers that are not from the matched symbols
// (the k* constant) are descriptive guesses.
#include "SlMemory/Common/SlMemory.h"
#include "NetMessage_EvadeWeapon.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/Race/Source/RaceNetMessageFactory.h"

NetMessage_EvadeWeapon::NetMessage_EvadeWeapon()
	: NetMessage_RacerCollision(RaceNetMessageFactory::kMessage_EvadeWeapon)
{
	m_destroyWeapon = 0;
}

void NetMessage_EvadeWeapon::Write(SumoNet::NetOutPacket& packet) const
{
	NetMessage_RacerCollision::Write(packet);
	packet.WriteBool(m_destroyWeapon == 1);
	packet.WriteBool(m_evaded == 1);
}

void NetMessage_EvadeWeapon::Read(SumoNet::NetInPacket& packet)
{
	NetMessage_RacerCollision::Read(packet);
	m_destroyWeapon = packet.ReadBool();
	m_evaded = packet.ReadBool();
}

NetMessage_EvadeWeapon::~NetMessage_EvadeWeapon()
{
}

// Out of line (the weapon manager calls them). Guessed: the names.
unsigned int NetMessage_EvadeWeapon::GetDestroyWeapon() const
{
	return m_destroyWeapon;
}

unsigned int NetMessage_EvadeWeapon::GetEvaded() const
{
	return m_evaded;
}
