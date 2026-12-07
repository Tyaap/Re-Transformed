// The Steam server details message: the server's and its owner's Steam ids (the high word first on
// the wire), whether the server is VAC secure (one bit) and the game's name (64 bytes, a byte at a
// time). Read takes the 64-bit ids as two 32-bit reads.
#include "SlMemory/Common/SlMemory.h"
#include "NetInPacket.h"
#include "NetOutPacket.h"
#include "NetSteamServerDetails.h"

namespace
{
	const int kNameSize = 0x40;
}

void SumoNet::NetSteamServerDetails::Write(SumoNet::NetOutPacket& packet) const
{
	const unsigned long long server = m_serverId;
	packet.Write(static_cast<unsigned int>(server >> 32), 0x20);
	packet.Write(static_cast<unsigned int>(server), 0x20);
	const unsigned long long owner = m_ownerId;
	packet.Write(static_cast<unsigned int>(owner >> 32), 0x20);
	packet.Write(static_cast<unsigned int>(owner), 0x20);
	packet.Write(m_secure ? 1u : 0u, 1);
	for (int i = 0; i < kNameSize; ++i)
	{
		packet.Write(static_cast<unsigned int>(static_cast<unsigned char>(m_name[i])), 8);
	}
}

void SumoNet::NetSteamServerDetails::Read(SumoNet::NetInPacket& packet)
{
	const unsigned int serverHigh = static_cast<unsigned int>(packet.Read(0x20));
	const unsigned int serverLow = static_cast<unsigned int>(packet.Read(0x20));
	m_serverId = static_cast<unsigned long long>(serverHigh) << 32 | serverLow;
	const unsigned int ownerHigh = static_cast<unsigned int>(packet.Read(0x20));
	const unsigned int ownerLow = static_cast<unsigned int>(packet.Read(0x20));
	m_ownerId = static_cast<unsigned long long>(ownerHigh) << 32 | ownerLow;
	m_secure = packet.Read(1) != 0;
	for (int i = 0; i < kNameSize; ++i)
	{
		m_name[i] = static_cast<char>(packet.Read(8));
	}
}
