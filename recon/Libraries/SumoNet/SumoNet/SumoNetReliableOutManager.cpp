// On the wire a reliable packet is its id (12 bits), its channel (4), on a fragmented channel
// the first fragment's fragment count (4), then the data. Each send round starts with the
// oldest id still unacknowledged (12 bits, a packet of its own).
#include "SlMemory/Common/SlMemory.h"
#include "SumoNetHelpers.h"
#include "SumoNetPacketManagerClasses.h"

namespace SumoNet
{
	// a send round within so many bits: the packets by score (each score grows by the packet's
	// priority every round), until one does not fit; the bits used
	int NetReliableOutManager::Send(int bits)
	{
		if (m_numPackets == 0)
		{
			return 0;
		}
		NetSizedOutPacket<4> oldest;
		oldest.Write(GetOldestPacketId(), 12);
		m_send(oldest, m_pPeer, m_pSendData);
		for (int i = 0; i < m_numPackets; ++i)
		{
			m_packets[i].m_score += m_packets[i].m_priority;
		}
		int left = bits;
		for (Packet* packet = GetNextPacketToSend(); packet->m_score != 0; packet = GetNextPacketToSend())
		{
			int size = packet->m_packet.m_bitPos + 16;
			if (m_channels[packet->m_channel].m_fragmented)
			{
				size = packet->m_packet.m_bitPos + 20;
			}
			if (m_headerSize != 0)
			{
				size += m_headerSize(size, m_pSendData);
			}
			if (left < size)
			{
				break;
			}
			NetSizedOutPacket<131> out;
			out.Write(packet->m_id, 12);
			out.Write(packet->m_channel, 4);
			if (m_channels[packet->m_channel].m_fragmented)
			{
				out.Write(packet->m_numFragments, 4);
			}
			NetInPacket data(packet->m_packet);
			out.Write(data);
			m_send(out, m_pPeer, m_pSendData);
			packet->m_score = 0;
			left -= packet->m_packet.m_bitPos;
		}
		return bits - left;
	}

	// the peer's acknowledgements (12 bit ids): each acknowledged packet is dropped, its callback
	// told (for a fragmented one, when its last fragment goes)
	void NetReliableOutManager::ReadAcks(NetInPacket& packet)
	{
		while (packet.GetBitsLeft() >= 12)  // the original goes on until exactly the end, which an uneven size steps over
		{
			const unsigned int id = packet.Read(12);
			for (int i = 0; i < m_numPackets; ++i)
			{
				if (id != m_packets[i].m_id)
				{
					continue;
				}
				Packet& acked = m_packets[i];
				if (acked.m_onAck != 0)
				{
					bool last = true;
					const unsigned int firstId = acked.m_firstId;
					if (m_channels[acked.m_channel].m_fragmented)
					{
						for (int j = 0; j < m_numPackets; ++j)
						{
							if (i != j && m_packets[j].m_firstId == firstId)
							{
								last = false;
								break;
							}
						}
					}
					if (last)
					{
						NetInPacket data(acked.m_packet);
						acked.m_onAck(acked.m_channel, data, m_pPeer, acked.m_pAckData);
					}
				}
				--m_numPackets;
				if (i != m_numPackets)
				{
					m_packets[i] = m_packets[m_numPackets];
				}
				break;
			}
		}
	}

	// a packet cut into fragments of up to 0x400 bits (at most 15, and all must fit the queue)
	void NetReliableOutManager::SendFragmented(const NetOutPacket* packet, int channel, NetReliable::PriorityType priority,
		NetPacketCallback onAck, void* ackData)
	{
		int bytes = static_cast<unsigned int>(packet->m_bitPos) >> 3;
		if ((packet->m_bitPos & 7) != 0)
		{
			++bytes;
		}
		int fragments = 1;
		if (bytes != 0)
		{
			fragments = bytes / 128;
			if (bytes % 128 != 0)
			{
				++fragments;
			}
			if (fragments > 15)
			{
				m_error = true;
				return;
			}
		}
		if (m_numPackets + fragments > MAX_PACKETS)
		{
			m_error = true;
			return;
		}
		NetInPacket whole(*packet);
		NetSizedOutPacket<128> fragment;
		bool first = true;
		unsigned int firstId = 0;
		while (!whole.EndOfBits() || first)
		{
			int bits = whole.GetBitsLeft();
			if (bits > FRAGMENT_BITS)
			{
				bits = FRAGMENT_BITS;
			}
			NetInPacket part;
			part.Init(whole, bits);
			whole.DiscardBits(bits);
			fragment.Reset();
			fragment.Write(part);
			Packet* const added = AddPacket(&fragment, channel, priority, onAck, ackData);
			if (first)
			{
				first = false;
				added->m_numFragments = fragments;
				firstId = added->m_id;
			}
			added->m_firstId = firstId;
		}
	}

	// a packet queued with the next id; the queued ones age, and on an ordered channel none may
	// have a lower priority than the new one
	NetReliableOutManager::Packet* NetReliableOutManager::AddPacket(const NetOutPacket* packet, int channel, NetReliable::PriorityType priority,
		NetPacketCallback onAck, void* ackData)
	{
		Packet& added = m_packets[m_numPackets];
		added.m_channel = channel;
		added.m_id = m_nextId;
		added.m_packet.Reset();
		NetInPacket data(*packet);
		added.m_packet.Write(data);
		added.m_score = priority;
		added.m_priority = priority;
		added.m_onAck = onAck;
		added.m_pAckData = ackData;
		for (int i = 0; i < m_numPackets; ++i)
		{
			Packet& queued = m_packets[i];
			++queued.m_priority;
			if (m_channels[channel].m_ordered && static_cast<int>(queued.m_priority) < static_cast<int>(priority))
			{
				queued.m_priority = priority;
			}
		}
		++m_numPackets;
		++m_nextId;
		return &added;
	}

	NetReliableOutManager::Packet* NetReliableOutManager::GetNextPacketToSend()
	{
		int best = 0;
		unsigned int score = m_packets[0].m_score;
		for (int i = 1; i < m_numPackets; ++i)
		{
			if (score < m_packets[i].m_score)
			{
				score = m_packets[i].m_score;
				best = i;
			}
		}
		return &m_packets[best];
	}

	unsigned int NetReliableOutManager::GetOldestPacketId() const
	{
		unsigned int oldest = m_packets[0].m_id;
		for (int i = 1; i < m_numPackets; ++i)
		{
			if (LoopingNumbersSubtract(m_packets[i].m_id, oldest, 12) < 0)
			{
				oldest = m_packets[i].m_id;
			}
		}
		return oldest;
	}
}
