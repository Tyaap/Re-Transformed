// The destructor belongs to another file; it is not defined here.
// The four fields keep their offset names; only their wire formats are known from this file:
// m_weaponType   ranged value 0..0x28
// m_racer   ranged value 0..10 (the range racer ids use in the other messages)
// m_firing  1 bit
// m_count  8 bits
// Identifiers that are not from the matched symbols (the k* constants) are descriptive guesses.
#include "SlMemory/Common/SlMemory.h"
#include "NetMessage_ContinualFiring.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/Race/Source/RaceNetMessageFactory.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"

namespace
{
	const int kNetField8_Max = kWPN_MAX_TYPES;
	const int kNetFieldC_Max = 10;
	const int kField10Bits = 1;
	const int kField14Bits = 8;
}

NetMessage_ContinualFiring::NetMessage_ContinualFiring()
	: SumoNet::NetMessage(RaceNetMessageFactory::kMessage_ContinualFiring)
{
	m_weaponType = 0;
	m_racer = 0;
	m_firing = 0;
	m_count = 0;
}

void NetMessage_ContinualFiring::Write(SumoNet::NetOutPacket& packet) const
{
	packet.Write(m_weaponType, 0, kNetField8_Max);
	packet.Write(m_racer, 0, kNetFieldC_Max);
	packet.Write(static_cast<unsigned int>(m_firing), kField10Bits);
	packet.Write(static_cast<unsigned int>(m_count), kField14Bits);
}

void NetMessage_ContinualFiring::Read(SumoNet::NetInPacket& packet)
{
	m_weaponType = packet.Read(0, kNetField8_Max);
	m_racer = packet.Read(0, kNetFieldC_Max);
	m_firing = packet.Read(kField10Bits);
	m_count = packet.Read(kField14Bits);
}

// the weapon, the racer and whether it fires
void NetMessage_ContinualFiring::GetParameters(int& weaponType, int& racer, int& firing) const
{
	weaponType = m_weaponType;
	racer = m_racer;
	firing = m_firing;
}

// folded on PC with SumoNet::NetManager::GetMatchSearch (0x007FB5C0)
int NetMessage_ContinualFiring::GetCount() const
{
	return m_count;
}

NetMessage_ContinualFiring::~NetMessage_ContinualFiring()
{
}
