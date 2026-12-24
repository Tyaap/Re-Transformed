// m_destroyWeapon and m_evaded are the two unsigned int arguments that WeaponManager::OnNetMessage_EvadeWeapon hands
// to NotifyWeaponTypeOfEvadeMessage (third and fourth argument); each travels as one bit. The constructor clears
// both (the original left m_evaded unset).
#include "SlMemory/Common/SlMemory.h"
#include "NetMessage_EvadeWeapon.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "RaceNetMessageFactory.h"

NetMessage_EvadeWeapon::NetMessage_EvadeWeapon()
	: NetMessage_RacerCollision(RaceNetMessageFactory::kMessage_EvadeWeapon)
{
	m_destroyWeapon = 0;
	m_evaded = 0;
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

// Guessed: the names.
unsigned int NetMessage_EvadeWeapon::GetDestroyWeapon() const
{
	return m_destroyWeapon;
}

unsigned int NetMessage_EvadeWeapon::GetEvaded() const
{
	return m_evaded;
}
