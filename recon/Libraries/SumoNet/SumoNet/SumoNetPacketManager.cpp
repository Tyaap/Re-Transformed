// A peer registered gets the manager's channels (their settings and callbacks); the reliable
// channel 0 is never used, the unreliable channel 0 carries the reliable acknowledgements. A
// packet goes out with one bit in front: 0 reliable, 1 unreliable.
#include "SlMemory/Common/SlMemory.h"
#include "NetMatchPeer.h"
#include "SumoNetPacketManagerClasses.h"
#include <malloc.h>
#include <new>
#include <string.h>
#include "Libraries/Race/Source/NetworkLogFileEvent.h"

namespace SumoNet
{
	void NetPacketManager::Init(NetPacketSendCallback send, void* data, NetPacketHeaderSizeCallback headerSize)
	{
		m_send = send;
		m_pSendData = data;
		m_headerSize = headerSize;
		for (int i = 0; i < NUM_CHANNELS; ++i)
		{
			m_reliableChannels[i].m_initialised = 0;
		}
		for (int i = 0; i < NUM_CHANNELS; ++i)
		{
			m_unreliableChannels[i].m_initialised = 0;
		}
		InitChannel(DeliveryType_Unreliable, 0, false, false);
		RegisterCallback(DeliveryType_Unreliable, 0, &RecvReliableAck, this);
	}

	NetPacketManager::Peer::~Peer()
	{
		NetReliableInManager::Release();
		NetReliableOutManager::Release();
		NetUnreliableInManager::Release();
		NetUnreliableOutManager::Release();
	}

	// a reliable packet of some peer did not fit its queue
	bool NetPacketManager::IsError() const
	{
		if (IsInitialised())
		{
			for (int i = 0; i < m_peers.GetCount(); ++i)
			{
				if (m_peers[i].NetReliableOutManager::IsError())
				{
					return true;
				}
			}
		}
		return false;
	}

	void NetPacketManager::InitChannel(DeliveryType type, int channel, bool ordered, bool fragmented)
	{
		Channel& own = type != DeliveryType_Reliable ? m_unreliableChannels[channel] : m_reliableChannels[channel];
		own.m_callback = 0;
		own.m_initialised = 1;
		own.m_ordered = ordered;
		own.m_fragmented = fragmented;
		const int count = m_peers.GetCount();
		NetSortedPool<Peer, MAX_PEERS>& peers = m_peers;
		for (int i = 0; i < count; ++i)
		{
			Peer& peer = peers[i];
			if (type == DeliveryType_Reliable)
			{
				peer.NetReliableInManager::InitChannel(channel, ordered, fragmented);
				peer.NetReliableOutManager::InitChannel(channel, ordered, fragmented);
			}
			else
			{
				peer.NetUnreliableInManager::InitChannel(channel, ordered);
				peer.NetUnreliableOutManager::InitChannel(channel, ordered);
			}
		}
	}

	void NetPacketManager::RegisterCallback(DeliveryType type, int channel, NetPacketCallback callback, void* data)
	{
		RaceNetDebugPrintf("NetPacketManager::RegisterCallback ch=%d\n", channel);
		Channel& own = type != DeliveryType_Reliable ? m_unreliableChannels[channel] : m_reliableChannels[channel];
		own.m_callback = callback;
		own.m_pData = data;
		const int count = m_peers.GetCount();
		NetSortedPool<Peer, MAX_PEERS>& peers = m_peers;
		for (int i = 0; i < count; ++i)
		{
			Peer& peer = peers[i];
			if (type == DeliveryType_Reliable)
			{
				peer.NetReliableInManager::RegisterCallback(channel, callback, data);
			}
			else
			{
				peer.NetUnreliableInManager::RegisterCallback(channel, callback, data);
			}
		}
	}

	void NetPacketManager::UnregisterCallback(DeliveryType type, int channel)
	{
		RaceNetDebugPrintf("NetPacketManager::UnregisterCallback ch=%d\n", channel);
		Channel& own = type != DeliveryType_Reliable ? m_unreliableChannels[channel] : m_reliableChannels[channel];
		own.m_callback = 0;
		own.m_pData = 0;
		for (int i = 0; i < m_peers.GetCount(); ++i)
		{
			Peer& peer = m_peers[i];
			if (type == DeliveryType_Reliable)
			{
				peer.NetReliableInManager::UnregisterCallback(channel);
			}
			else
			{
				peer.NetUnreliableInManager::UnregisterCallback(channel);
			}
		}
	}

	// a peer (a match peer) added: its managers send through this manager and get its channels
	void NetPacketManager::RegisterPeer(const void* id)
	{
		RaceNetDebugPrintf("Adding Peer %016llx (currently %d)\n", static_cast<const NetMatchPeer*>(id)->m_address.m_id.m_steamId, m_peers.GetCount());
		const int slot = m_peers.GetFreeSlot();
		NetSortedPool<Peer, MAX_PEERS>& peers = m_peers;
		Peer* const peer = new (&peers.GetSlot(slot)) Peer;
		peers.m_ids[slot] = id;
		peers.Insert();
		void* const owner = const_cast<void*>(id);
		peer->NetReliableInManager::Init(&SendReliableAck, owner, this);
		peer->NetReliableOutManager::Init(&SendReliable, owner, this, &SizeOfHeader);
		peer->NetUnreliableInManager::Init(owner);
		peer->NetUnreliableOutManager::Init(&SendUnreliable, owner, this, &SizeOfHeader);
		for (int i = 0; i < NUM_CHANNELS; ++i)
		{
			const Channel& channel = m_reliableChannels[i];
			if (channel.m_initialised)
			{
				peer->NetReliableInManager::InitChannel(i, channel.m_ordered != 0, channel.m_fragmented != 0);
				peer->NetReliableOutManager::InitChannel(i, channel.m_ordered != 0, channel.m_fragmented != 0);
				if (channel.m_callback != 0)
				{
					peer->NetReliableInManager::RegisterCallback(i, channel.m_callback, channel.m_pData);
				}
			}
		}
		for (int i = 0; i < NUM_CHANNELS; ++i)
		{
			const Channel& channel = m_unreliableChannels[i];
			if (channel.m_initialised)
			{
				peer->NetUnreliableInManager::InitChannel(i, channel.m_ordered != 0);
				peer->NetUnreliableOutManager::InitChannel(i, channel.m_ordered != 0);
				if (channel.m_callback != 0)
				{
					peer->NetUnreliableInManager::RegisterCallback(i, channel.m_callback, channel.m_pData);
				}
			}
		}
	}

	void NetPacketManager::UpdateCallbacks()
	{
		const int count = m_peers.GetCount();
		for (int i = 0; i < count; ++i)
		{
			m_peers[i].NetReliableInManager::UpdateCallbacks();
		}
	}

	void NetPacketManager::ReliableSend(const void* peer, const NetOutPacket& packet, int channel, NetReliable::PriorityType priority,
		NetPacketCallback onAck, void* ackData)
	{
		FindPeer(peer)->NetReliableOutManager::Send(&packet, channel, priority, onAck, ackData);
	}

	void NetPacketManager::BroadcastReliable(const NetOutPacket& packet, int channel, NetReliable::PriorityType priority,
		NetPacketCallback onAck, void* ackData)
	{
		const int count = m_peers.GetCount();
		NetSortedPool<Peer, MAX_PEERS>& peers = m_peers;
		for (int i = 0; i < count; ++i)
		{
			NetReliableOutManager* const out = &peers[i];
			out->Send(&packet, channel, priority, onAck, ackData);
		}
	}

	// a send round for a peer within so many bits: the acknowledgements, the high priority
	// unreliable packets (up to half), the reliable ones, then the rest of the unreliable ones
	void NetPacketManager::Send(const void* id, int bits)
	{
		int index;
		if (m_peers.Find(id, index))
		{
			Peer& peer = m_peers[index];
			peer.NetReliableInManager::SendAcks();
			const int high = peer.NetUnreliableOutManager::Send(bits / 2, NetUnreliable::PriorityType_High);
			const int reliable = peer.NetReliableOutManager::Send(bits - high);
			peer.NetUnreliableOutManager::Send(bits - (reliable + high), NetUnreliable::PriorityType_Low);
		}
	}

	// a packet from a peer: reliable (12 bits left: an acknowledgement of our acknowledgements)
	// or unreliable
	void NetPacketManager::Read(const void* id, NetInPacket& packet)
	{
		const int unreliable = packet.Read(1);
		int index;
		if (m_peers.Find(id, index))
		{
			if (unreliable == 0)
			{
				if (packet.GetBitsLeft() == 12)
				{
					m_peers[index].NetReliableInManager::ReadAckAck(packet);
				}
				else
				{
					m_peers[index].NetReliableInManager::ReadReliable(packet);
				}
			}
			else
			{
				m_peers[index].NetUnreliableInManager::Read(packet);
			}
		}
	}

	// the bit in front, and the transport's header
	int NetPacketManager::SizeOfHeader(int bits, void* manager)
	{
		const NetPacketManager* const self = static_cast<const NetPacketManager*>(manager);
		int size = 1;
		if (self->m_headerSize != 0)
		{
			size = self->m_headerSize(bits + 1, self->m_pSendData) + 1;
		}
		return size;
	}

	// the reliable acknowledgements go out as a high priority unreliable packet on channel 0
	void NetPacketManager::SendReliableAck(const NetOutPacket& packet, void* peer, void* manager)
	{
		static_cast<NetPacketManager*>(manager)->FindPeer(peer)->NetUnreliableOutManager::Send(&packet, 0, NetUnreliable::PriorityType_High, 0);
	}

	void NetPacketManager::SendReliable(const NetOutPacket& packet, void* peer, void* manager)
	{
		const NetPacketManager* const self = static_cast<const NetPacketManager*>(manager);
		const int bytes = (packet.m_bitPos + 8) / 8;
		NetOutPacket out(static_cast<unsigned char*>(_alloca(bytes)), bytes);
		out.Write(0, 1);
		NetInPacket in(packet);
		out.Write(in);
		self->m_send(out, peer, self->m_pSendData);
	}

	void NetPacketManager::SendUnreliable(const NetOutPacket& packet, void* peer, void* manager)
	{
		const NetPacketManager* const self = static_cast<const NetPacketManager*>(manager);
		const int bytes = (packet.m_bitPos + 8) / 8;
		NetOutPacket out(static_cast<unsigned char*>(_alloca(bytes)), bytes);
		out.Write(1, 1);
		NetInPacket in(packet);
		out.Write(in);
		self->m_send(out, peer, self->m_pSendData);
	}

	void NetPacketManager::RecvReliableAck(int, NetInPacket& packet, void* peer, void* manager)
	{
		static_cast<NetPacketManager*>(manager)->FindPeer(peer)->NetReliableOutManager::ReadAcks(packet);
	}

	// the object just put in the first free slot (its id set) sorted into the used ones
	template <typename T, int N>
	int NetSortedPool<T, N>::Insert()
	{
		const int count = m_count;
		const unsigned char slot = m_slots[count];
		int index;
		Find(m_ids[slot], index);
		memmove(&m_slots[index + 1], &m_slots[index], count - index);
		m_slots[index] = slot;
		++m_count;
		return index;
	}

	template <typename T, int N>
	void NetSortedPool<T, N>::RemoveAt(int index)
	{
		const unsigned char slot = m_slots[index];
		GetSlot(slot).~T();
		--m_count;
		memmove(&m_slots[index], &m_slots[index + 1], m_count - index);
		m_slots[m_count] = slot;
	}

	NetPacketManager::Peer::Peer()
	{
	}

	// a binary search: true when found, INDEX where it is (or would go)
	template <typename T, int N>
	bool NetSortedPool<T, N>::Find(const void* const& id, int& index) const
	{
		int low = 0;
		int high = m_count;
		while (low < high)
		{
			const int middle = (high - low) / 2 + low;
			index = middle;
			if (m_ids[m_slots[middle]] < id)
			{
				low = middle + 1;
			}
			else
			{
				high = middle;
			}
		}
		index = low;
		return low < m_count && !(id < m_ids[m_slots[low]]);
	}

	template <typename T, int N>
	NetSortedPool<T, N>::~NetSortedPool()
	{
		for (int i = 0; i < m_count; ++i)
		{
			GetSlot(m_slots[i]).~T();
		}
	}

	template class NetSortedPool<NetPacketManager::Peer, NetPacketManager::MAX_PEERS>;
}
