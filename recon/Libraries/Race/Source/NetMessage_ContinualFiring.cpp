#include "SlMemory/Common/SlMemory.h"
#include "NetMessage_ContinualFiring.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "RaceNetMessageFactory.h"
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
