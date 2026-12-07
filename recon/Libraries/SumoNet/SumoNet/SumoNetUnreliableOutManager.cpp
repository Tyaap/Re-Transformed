// On the wire an unreliable packet is its channel (4 bits), on an ordered channel its sequence
// (10 bits), then the data. Packets wait for a send round; one older than its lifetime is
// dropped, and a late one is reported once (low priority after 100 ms, medium after 10 ms,
// high at once).
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/SumoNet/SumoNet/SumoNetHelpers.h"
#include "SumoNetPacketManagerClasses.h"
#include "SumoNetTime.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"

namespace SumoNet
{
	void NetUnreliableOutManager::Send(const NetOutPacket* packet, int channel, NetUnreliable::PriorityType priority, int lifetime)
	{
		const unsigned int sequence = m_channels[channel].m_sequence;
		UpdateExpirations();
		if (m_channels[channel].m_ordered)
		{
			for (int i = 0; i < m_numPackets; ++i)
			{
				Packet& queued = m_packets[i];
				if (queued.m_channel == static_cast<unsigned int>(channel) && static_cast<int>(queued.m_priority) < static_cast<int>(priority))
				{
					queued.m_priority = priority;
				}
			}
		}
		if (m_numPackets >= MAX_PACKETS)
		{
			RaceNetDebugPrintf("NetUnreliableOutManager warning: discarding packet due to full buffer, please increase MAX_PACKETS\n");
			return;
		}
		Packet& added = m_packets[m_numPackets];
		if (m_channels[channel].m_ordered)
		{
			added.m_sequence = sequence;
			m_channels[channel].m_sequence = sequence + 1;
		}
		added.m_channel = channel;
		added.m_priority = priority;
		added.m_lifetime = lifetime;
		added.m_warned = 0;
		added.m_id = m_nextId;
		added.m_time = static_cast<int>(SumoNet::GetNetTime());
		added.m_packet.Reset();
		NetInPacket data(*packet);
		added.m_packet.Write(data);
		++m_nextId;
		++m_numPackets;
	}

	// a send round within so many bits: the packets of each priority down to MINPRIORITY, oldest
	// first, until one does not fit; the bits used
	int NetUnreliableOutManager::Send(int bits, NetUnreliable::PriorityType minPriority)
	{
		int used = 0;
		UpdateExpirations();
		for (int priority = NetUnreliable::PriorityType_High; priority >= minPriority; --priority)
		{
			int index = 0;
			while (FindNextSendPacket(static_cast<NetUnreliable::PriorityType>(priority), index))
			{
				Packet& packet = m_packets[index];
				const ChannelFlags& channel = m_channels[packet.m_channel];
				int size = packet.m_packet.m_bitPos + 4;
				if (channel.m_ordered)
				{
					size = packet.m_packet.m_bitPos + 14;
				}
				if (m_headerSize != 0)
				{
					size += m_headerSize(size, m_pSendData);
				}
				if (bits - used < size)
				{
					priority = NetUnreliable::PriorityType_Low;
					break;
				}
				NetSizedOutPacket<512> out;
				out.Write(packet.m_channel, 4);
				if (channel.m_ordered)
				{
					out.Write(packet.m_sequence, 10);
				}
				NetInPacket data(packet.m_packet);
				out.Write(data);
				m_send(out, m_pPeer, m_pSendData);
				--m_numPackets;
				if (index != m_numPackets)
				{
					m_packets[index] = m_packets[m_numPackets];
				}
				used += size;
			}
		}
		UpdateWarnings();
		return used;
	}

	// the oldest (lowest id) packet of a priority
	bool NetUnreliableOutManager::FindNextSendPacket(NetUnreliable::PriorityType priority, int& index)
	{
		bool found = false;
		unsigned int oldest = 0;
		for (int i = 0; i < m_numPackets; ++i)
		{
			if (m_packets[i].m_priority != static_cast<unsigned int>(priority))
			{
				continue;
			}
			if (found)
			{
				if (LoopingNumbersSubtract(m_packets[i].m_id, oldest, 16) < 0)
				{
					oldest = m_packets[i].m_id;
					index = i;
				}
			}
			else
			{
				oldest = m_packets[i].m_id;
				found = true;
				index = i;
			}
		}
		return found;
	}

	void NetUnreliableOutManager::UpdateWarnings()
	{
		const int time = static_cast<int>(SumoNet::GetNetTime());
		for (int i = 0; i < m_numPackets; ++i)
		{
			Packet& packet = m_packets[i];
			if (packet.m_warned)
			{
				continue;
			}
			const int age = time - packet.m_time;
			const char* message;
			switch (packet.m_priority)
			{
			case NetUnreliable::PriorityType_Low:
				if (age <= 100)
				{
					continue;
				}
				message = "NetUnreliableOutManager::Send delay on low priority packet (age %d)\n";
				break;
			case NetUnreliable::PriorityType_Medium:
				if (age <= 10)
				{
					continue;
				}
				message = "NetUnreliableOutManager::Send delay on medium priority packet (age %d)\n";
				break;
			default:
				message = "NetUnreliableOutManager::Send delay on high priority packet (age %d)\n";
				break;
			}
			packet.m_warned = 1;
			RaceNetDebugPrintf(message, age);
		}
	}

	void NetUnreliableOutManager::UpdateExpirations()
	{
		const unsigned int time = SumoNet::GetNetTime();
		for (int i = m_numPackets - 1; i >= 0; --i)
		{
			const Packet& packet = m_packets[i];
			if (packet.m_lifetime != 0 && time - packet.m_time >= packet.m_lifetime)
			{
				RaceNetDebugPrintf("NetUnreliableOutManager warning: packet expired\n");
				--m_numPackets;
				if (i != m_numPackets)
				{
					m_packets[i] = m_packets[m_numPackets];
				}
			}
		}
	}
}
