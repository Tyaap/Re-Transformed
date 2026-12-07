// The state is a list of up to 13 peers: an address (a 16-byte record whose first byte is a
// "valid" flag and whose last 8 bytes travel in the packets) and a 16-bit peer id, 0x18 bytes
// each. The host changes the list (AddPeer, RemovePeer) and its host manager sends the
// change to the others, who apply it in ReadProperty. Helpers: AddPeerToList, RemovePeerFromList, FindPeerIndex;
// the addresses are read by NetAddr::Read. The state notifies its owner through two cdecl
// callbacks after it has changed (peer added: address, id, context; peer removed: id, context).
// On the other peers a callback is called even when the peer was already in the list / not in it.
// Identifiers that are not from the matched symbols are
// descriptive guesses: m_uPeerCount, m_peers, m_pfnPeerAdded, m_pPeerAddedContext,
// m_pfnPeerRemoved, m_pPeerRemovedContext, m_pHostManager, NetPeerListEntry,
// the k* constants and every
// local and parameter name.
#include "SlMemory/Common/SlMemory.h"
#include "HostManager.h"
#include "SumoNetAddr.h"
#include "NetId.h"
#include "NetInPacket.h"
#include "NetOutPacket.h"
#include "NetPeerListState.h"
#include "SumoNetSizedOutPacket.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"

namespace SumoNet
{
	// an empty entry: no address, peer id 0
	NetPeerListEntry::NetPeerListEntry()
	{
	}

	// nothing to release (the arrays of entries are destroyed with __vec_delete).
	NetPeerListEntry::~NetPeerListEntry()
	{
	}

	namespace
	{
		const int kCountBits = 4;
		const int kPeerIdBits = 16;
		const int kPropertyBits = 1;
	}

	// index of the peer with this id, or -1
	int NetPeerListState::FindPeerIndex(const NetId& id)
	{
		for (unsigned int i = 0; i < m_uPeerCount; ++i)
		{
			if (m_peers[i].m_peerId == id)
			{
				return static_cast<int>(i);
			}
		}
		return -1;
	}

	// nothing happens when the id is already there
	void NetPeerListState::AddPeerToList(const NetAddr& address, const NetId& id)
	{
		if (FindPeerIndex(id) != -1)
		{
			return;
		}
		m_peers[m_uPeerCount].m_address = address;
		m_peers[m_uPeerCount].m_peerId = id;
		++m_uPeerCount;
	}

	// the last peer moves into the freed place
	void NetPeerListState::RemovePeerFromList(const NetId& id)
	{
		const int index = FindPeerIndex(id);
		if (index == -1)
		{
			return;
		}
		--m_uPeerCount;
		m_peers[index] = m_peers[m_uPeerCount];
		m_peers[m_uPeerCount].m_address.Reset();
		m_peers[m_uPeerCount].m_peerId.Reset();
	}

	NetPeerListState::~NetPeerListState()
	{
	}

	void NetPeerListState::Write(NetOutPacket& packet) const
	{
		packet.Write(m_uPeerCount, kCountBits);

		for (unsigned int i = 0; i < m_uPeerCount; ++i)
		{
			m_peers[i].m_address.Write(&packet);
			m_peers[i].m_peerId.Write(&packet);
		}
	}

	void NetPeerListState::Read(NetInPacket& packet)
	{
		int remaining = packet.Read(kCountBits);

		for (; remaining != 0; --remaining)
		{
			NetAddr address;
			address.Read(&packet);
			const NetId peerId(static_cast<unsigned short>(packet.Read(kPeerIdBits)));

			AddPeerToList(address, peerId);

			m_pfnPeerAdded(address, peerId, m_pPeerAddedContext);
		}
	}

	// Only the property number is written; the sender appends what ReadProperty expects.
	void NetPeerListState::WriteProperty(unsigned int property, NetOutPacket& packet) const
	{
		packet.Write(property, kPropertyBits);
	}

	void NetPeerListState::ReadProperty(NetInPacket& packet)
	{
		switch (packet.Read(kPropertyBits))
		{
		case kProperty_AddPeer:
		{
			NetAddr address;
			address.Read(&packet);
			const NetId peerId(static_cast<unsigned short>(packet.Read(kPeerIdBits)));

			AddPeerToList(address, peerId);

			m_pfnPeerAdded(address, peerId, m_pPeerAddedContext);
			break;
		}
		case kProperty_RemovePeer:
		{
			const NetId peerId(static_cast<unsigned short>(packet.Read(kPeerIdBits)));

			RemovePeerFromList(peerId);

			m_pfnPeerRemoved(peerId, m_pPeerRemovedContext);
			break;
		}
		}
	}

	int NetPeerListState::CalculateChecksum() const
	{
		int checksum = 0;
		for (unsigned int i = 0; i < m_uPeerCount; ++i)
		{
			checksum += m_peers[i].m_peerId;
		}
		return checksum;
	}

	// The host adds a peer (unless it is there already) and sends the others its address and id.
	void NetPeerListState::AddPeer(const NetId& id, const NetAddr& address)
	{
		if (FindPeerIndex(id) != -1)
		{
			return;
		}
		AddPeerToList(address, id);
		SumoNet::NetSizedOutPacket<256> packet;
		address.Write(&packet);
		id.Write(&packet);
		RaceNetDebugPrintf("Peer List State Changed: Add Peer.\n");
		m_pHostManager->StateChanged(kSlot, kProperty_AddPeer, &packet);
		m_pfnPeerAdded(address, id, m_pPeerAddedContext);
	}

	// The host removes a peer (when it is there) and sends the others its id.
	void NetPeerListState::RemovePeer(const NetId& id)
	{
		if (FindPeerIndex(id) == -1)
		{
			return;
		}
		RemovePeerFromList(id);
		SumoNet::NetSizedOutPacket<256> packet;
		id.Write(&packet);
		RaceNetDebugPrintf("Peer List State Changed: Remove Peer.\n");
		m_pHostManager->StateChanged(kSlot, kProperty_RemovePeer, &packet);
		m_pfnPeerRemoved(id, m_pPeerRemovedContext);
	}
}
