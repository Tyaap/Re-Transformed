// The client's request to begin Steam authentication carries its ticket: the length (16 bits,
// m_ticketLength) and that many bytes (m_ticket).
#include "SlMemory/Common/SlMemory.h"
#include "NetInPacket.h"
#include "NetOutPacket.h"
#include "NetSteamClientBeginAuth.h"

void SumoNet::NetSteamClientBeginAuth::Write(SumoNet::NetOutPacket& packet) const
{
	packet.Write(static_cast<unsigned int>(m_ticketLength), 16);
	packet.WriteBytes(m_ticket, m_ticketLength);
}

void SumoNet::NetSteamClientBeginAuth::Read(SumoNet::NetInPacket& packet)
{
	const int length = packet.Read(16);
	m_ticketLength = length;
	packet.ReadBytes(m_ticket, length);
}
