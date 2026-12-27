// A reliable packet received is acknowledged (its id is kept until the peer acknowledges the
// acknowledgement) and handed to its channel's callback at once, or kept (sorted by id) when the
// channel is ordered or fragmented or has no callback yet: an ordered one waits for every older
// id, a fragmented one for all its fragments, which are joined.
#include "SlMemory/Common/SlMemory.h"
#include "SumoNetHelpers.h"
#include "SumoNetPacketManagerClasses.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include <malloc.h>

namespace SumoNet
{
	// the kept packets handed to their callbacks where they may go now; the handled ones dropped
	void NetReliableInManager::UpdateCallbacks()
	{
		bool removing = false;
		int kept = 0;
		for (int i = 0; i < m_numPackets; ++i)
		{
			Packet& packet = m_packets[i];
			const Channel& channel = m_channels[packet.m_channel];
			if (!packet.m_handled && channel.m_initialised != 0 && channel.m_callback != 0
				&& (!channel.m_ordered || LoopingNumbersSubtract(packet.m_id, m_nextOrderedId, 12) < 0))
			{
				if (!channel.m_fragmented)
				{
					NetInPacket data(packet.m_packet);
					channel.m_callback(packet.m_channel, data, m_pPeer, channel.m_pData);
					packet.m_handled = 1;
				}
				else
				{
					RecvFragmentedPacket(i);
				}
			}
			if (!removing)
			{
				if (packet.m_handled)
				{
					removing = true;
					kept = i;
				}
			}
			else if (!packet.m_handled)
			{
				m_packets[kept] = packet;
				++kept;
			}
		}
		if (removing)
		{
			m_numPackets = kept;
		}
	}

	// the ids not acknowledged yet, 12 bits each
	void NetReliableInManager::SendAcks()
	{
		NetSizedOutPacket<256> acks;
		for (int i = 0; i < m_numReceivedIds; ++i)
		{
			ReceivedId& received = m_receivedIds[i];
			if (!received.m_acked)
			{
				acks.Write(received.m_id, 12);
				received.m_acked = 1;
			}
		}
		if (acks.m_bitPos != 0)
		{
			m_send(acks, m_pPeer, m_pSendData);
		}
	}

	// the peer has our acknowledgements up to an id: the older ids are forgotten
	void NetReliableInManager::ReadAckAck(NetInPacket& packet)
	{
		const unsigned int id = packet.Read(12);
		if (LoopingNumbersSubtract(m_ackAckId, id, 12) < 0)
		{
			m_ackAckId = id;
			for (int i = 0; i < m_numReceivedIds; ++i)
			{
				if (LoopingNumbersSubtract(m_receivedIds[i].m_id, id, 12) < 0)
				{
					--m_numReceivedIds;
					if (i != m_numReceivedIds)
					{
						m_receivedIds[i] = m_receivedIds[m_numReceivedIds];
					}
					--i;
				}
			}
		}
	}

	void NetReliableInManager::ReadReliable(NetInPacket& packet)
	{
		const unsigned int id = packet.Read(12);
		const unsigned int channelIndex = packet.Read(4);
		if (LoopingNumbersSubtract(id, m_ackAckId, 12) < 0)
		{
			return;
		}
		for (int i = 0; i < m_numReceivedIds; ++i)
		{
			if (m_receivedIds[i].m_id == id)
			{
				// seen before: acknowledge it again
				m_receivedIds[i].m_acked = 0;
				return;
			}
		}
		if (m_numReceivedIds == RECEIVED_ID_MAX)
		{
			RaceNetDebugPrintf("NetReliableInManager warning: discarding packet due to full received ID buffer, please increase RECEIVED_ID_MAX\n");
			return;
		}
		if (m_channels[channelIndex].m_initialised == 0 || m_channels[channelIndex].m_callback == 0 || m_channels[channelIndex].m_ordered || m_channels[channelIndex].m_fragmented)
		{
			if (m_numPackets == MAX_PACKETS)
			{
				RaceNetDebugPrintf("NetReliableInManager warning: discarding packet due to full buffer, please increase MAX_PACKETS\n");
				return;
			}
			if (packet.GetBitsLeft() > m_packets[0].m_packet.m_maxBits)
			{
				// not in the original
				RaceNetDebugPrintf("NetReliableInManager warning: discarding packet too large to keep\n");
				return;
			}
			int index;
			FindPacket(id, index);
			for (int i = m_numPackets; i > index; --i)
			{
				m_packets[i] = m_packets[i - 1];
			}
			Packet& kept = m_packets[index];
			kept.m_id = id;
			kept.m_channel = channelIndex;
			kept.m_handled = 0;
			kept.m_packet.Reset();
			kept.m_packet.Write(packet);
			++m_numPackets;
		}
		else
		{
			m_channels[channelIndex].m_callback(channelIndex, packet, m_pPeer, m_channels[channelIndex].m_pData);
		}
		UpdateNextOrderedId(id);
		UpdateCallbacks();
		m_receivedIds[m_numReceivedIds].m_id = id;
		m_receivedIds[m_numReceivedIds].m_acked = 0;
		m_receivedIds[m_numReceivedIds].m_channel = channelIndex;
		++m_numReceivedIds;
	}

	// ID the next in-order id: it and every id after it already received are passed
	void NetReliableInManager::UpdateNextOrderedId(int id)
	{
		if (id != m_nextOrderedId)
		{
			return;
		}
		++m_nextOrderedId;
		for (;;)
		{
			bool received = false;
			for (int i = 0; i < m_numReceivedIds; ++i)
			{
				if (m_receivedIds[i].m_id == m_nextOrderedId)
				{
					received = true;
					break;
				}
			}
			if (!received)
			{
				break;
			}
			++m_nextOrderedId;
		}
	}

	// a binary search of the kept packets: true when found, INDEX where it is (or would go)
	bool NetReliableInManager::FindPacket(int id, int& index) const
	{
		int low = 0;
		int high = m_numPackets;
		while (low < high)
		{
			const int middle = (high - low) / 2 + low;
			index = middle;
			if (LoopingNumbersSubtract(m_packets[middle].m_id, id, 12) < 0)
			{
				low = middle + 1;
			}
			else
			{
				high = middle;
			}
		}
		index = low;
		return low < m_numPackets && m_packets[low].m_id == static_cast<unsigned int>(id);
	}

	// the first fragment of a packet (its fragment count first): once every fragment is kept
	// (consecutive ids), they are joined and handed to the channel's callback
	void NetReliableInManager::RecvFragmentedPacket(int index)
	{
		Packet& first = m_packets[index];
		const Channel& channel = m_channels[first.m_channel];
		NetInPacket header(first.m_packet);
		const int fragments = header.Read(4);
		if (fragments == 0)
		{
			return;
		}
		int bits = header.GetBitsLeft();
		unsigned int id = (first.m_id + 1) & 0xFFF;
		for (int i = 1; i < fragments; ++i)
		{
			const int next = index + i;
			if (next == m_numPackets || m_packets[next].m_id != id)
			{
				return;
			}
			NetInPacket part(m_packets[next].m_packet);
			part.DiscardBits(4);
			bits += part.GetBitsLeft();
			id = (id + 1) & 0xFFF;
		}
		const int bytes = (bits + 7) / 8;
		NetOutPacket whole(static_cast<unsigned char*>(_alloca(bytes)), bytes);
		for (int i = index; i <= index + fragments - 1; ++i)
		{
			NetInPacket part(m_packets[i].m_packet);
			part.DiscardBits(4);
			whole.Write(part);
			m_packets[i].m_handled = 1;
		}
		NetInPacket joined(whole);
		channel.m_callback(first.m_channel, joined, m_pPeer, channel.m_pData);
	}
}
