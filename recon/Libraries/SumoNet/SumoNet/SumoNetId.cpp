// Identifiers that are not from the matched symbols
// (m_uData, the k* masks, locals, parameter names) are descriptive guesses. The id word is
// (peer number << 3) | user number.
#include "SlMemory/Common/SlMemory.h"
#include "NetId.h"
#include "NetInPacket.h"
#include "NetOutPacket.h"

namespace SumoNet
{
	namespace
	{
		const unsigned short kUserNumMask = 7;
	}

	NetId::NetId()
	{
		m_uData = 0;
	}

	bool NetId::IsInitialised() const
	{
		return m_uData != 0;
	}

	// the same id with the user number cleared
	NetId NetId::GetPeerId() const
	{
		const unsigned short peerData = m_uData & kPeerIdMask;
		return NetId(peerData);
	}

	int NetId::GetUserNum() const
	{
		return m_uData & kUserNumMask;
	}

	NetId::operator unsigned short() const
	{
		return m_uData;
	}

	// reads the 16-bit id.
	void NetId::Read(NetInPacket* packet)
	{
		m_uData = static_cast<unsigned short>(packet->Read(16));
	}

	// writes the 16-bit id.
	void NetId::Write(NetOutPacket* packet) const
	{
		packet->Write(m_uData, 16);
	}

	void NetId::Reset()
	{
		m_uData = 0;
	}
}
