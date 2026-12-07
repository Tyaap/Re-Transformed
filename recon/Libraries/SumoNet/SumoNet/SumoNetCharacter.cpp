// Identifiers that are not from the matched symbols
// (m_data, kInitialisedBit, parameter names) are descriptive guesses. The byte holds the
// player id in bits 1-7; bit 0 is set by SetPlayerId and cleared by the constructor, so it is
// taken to be the "initialised" flag (the console build has NetCharacter::IsInitialised).
#include "SlMemory/Common/SlMemory.h"
#include "SumoNetCharacter.h"
#include "NetInPacket.h"
#include "NetOutPacket.h"

namespace SumoNet
{
	namespace
	{
		const unsigned char kInitialisedBit = 1;
	}

	NetCharacter::NetCharacter()
	{
		m_data = 0;
	}

	int NetCharacter::GetPlayerId() const
	{
		return m_data >> 1;
	}

	void NetCharacter::SetPlayerId(int playerId)
	{
		m_data = static_cast<unsigned char>((playerId << 1) | kInitialisedBit);
	}

	// the initialised bit, then (only when it is set) the seven bits of the player id
	void NetCharacter::Read(NetInPacket* packet)
	{
		m_initialised = packet->Read(1);
		if (m_initialised)
		{
			m_playerId = packet->Read(7);
		}
	}

	// the initialised bit, then (only when it is set) the seven bits of the player id
	void NetCharacter::Write(NetOutPacket* packet) const
	{
		packet->Write(m_initialised, 1);
		if (m_initialised)
		{
			packet->Write(m_playerId, 7);
		}
	}
}
