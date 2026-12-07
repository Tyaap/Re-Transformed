// Identifiers that are not from the matched symbols
// (m_startRound, m_endRound, m_lenientTimeouts, the k* constants, locals, parameter names) are
// descriptive guesses: the first two are the round counters NetMatch::StartRound and EndRound move;
// what the third means is not known. The original has NetInPacket::Read(int), NetInPacket::ReadBool()
// and NetOutPacket::WriteBool(bool); they are written as calls here.
#include "SlMemory/Common/SlMemory.h"
#include "HostManager.h"
#include "NetMatchState.h"
#include "NetInPacket.h"
#include "NetOutPacket.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"

namespace SumoNet
{
	namespace
	{
		const int kPropertyIdBits = 2;      // bits the property number takes in a packet
		const int kByteBits = 8;            // bits each of the two byte properties takes
	}

	void NetMatchState::Write(NetOutPacket& packet) const
	{
		packet.Write(m_startRound, kByteBits);
		packet.Write(m_endRound, kByteBits);
		packet.WriteBool(m_lenientTimeouts);
	}

	void NetMatchState::Read(NetInPacket& packet)
	{
		m_startRound = static_cast<unsigned char>(packet.Read(kByteBits));
		m_endRound = static_cast<unsigned char>(packet.Read(kByteBits));
		m_lenientTimeouts = packet.ReadBool();
	}

	void NetMatchState::WriteProperty(unsigned int property, NetOutPacket& packet) const
	{
		packet.Write(property, kPropertyIdBits);

		switch (property)
		{
		case kProperty_StartRound:
			packet.Write(m_startRound, kByteBits);
			break;
		case kProperty_EndRound:
			packet.Write(m_endRound, kByteBits);
			break;
		case kProperty_LenientTimeouts:
			packet.WriteBool(m_lenientTimeouts);
			break;
		}
	}

	void NetMatchState::ReadProperty(NetInPacket& packet)
	{
		const unsigned int property = packet.Read(kPropertyIdBits);

		switch (property)
		{
		case kProperty_StartRound:
			m_startRound = static_cast<unsigned char>(packet.Read(kByteBits));
			break;
		case kProperty_EndRound:
			m_endRound = static_cast<unsigned char>(packet.Read(kByteBits));
			break;
		case kProperty_LenientTimeouts:
			m_lenientTimeouts = packet.ReadBool();
			break;
		}
	}

	// the next round: printed and sent to the other hosts
	void NetMatchState::StartRound()
	{
		++m_startRound;
		RaceNetDebugPrintf("Match State Changed: Start Round %d\n", m_startRound);
		m_pHostManager->StateChanged(kSlot, kProperty_StartRound, 0);
	}

	// the current round ended: printed and sent to the other hosts
	void NetMatchState::EndRound()
	{
		m_endRound = m_startRound;
		RaceNetDebugPrintf("Match State Changed: End Round %d\n", m_endRound);
		m_pHostManager->StateChanged(kSlot, kProperty_EndRound, 0);
	}

	// a change is printed and goes to the other hosts
	void NetMatchState::SetLenientTimeouts(bool lenient)
	{
		const bool changed = m_lenientTimeouts != lenient;
		m_lenientTimeouts = lenient;
		if (changed)
		{
			RaceNetDebugPrintf("Match State Changed: Set Lenient Timeouts %s\n", lenient ? "true" : "false");
			m_pHostManager->StateChanged(kSlot, kProperty_LenientTimeouts, 0);
		}
	}

	bool NetMatchState::GetLenientTimeouts() const
	{
		return m_lenientTimeouts;
	}

	int NetMatchState::CalculateChecksum() const
	{
		return m_startRound + m_endRound + m_lenientTimeouts;
	}
}
