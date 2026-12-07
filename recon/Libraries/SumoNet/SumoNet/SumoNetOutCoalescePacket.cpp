#include "SlMemory/Common/SlMemory.h"
#include "NetInPacket.h"
#include "SumoNetCoalescePacket.h"

namespace SumoNet
{
	const unsigned char NetCoalescePacket::SIZE_BITS[NUM_SIZE_CLASSES] = { 5, 6, 8, 12 };   // 0x00A61E38

	int NetCoalescePacket::GetMaxSize(int sizeClass)
	{
		int total = 0;
		for (int i = 0; i <= sizeClass; ++i)
		{
			total += 1 << SIZE_BITS[i];
		}
		return total - 1;
	}

	// a packet added to the payload when there is room (its type, size class and length first);
	// the header then holds the payload's size in bytes
	bool NetOutCoalescePacket::AddPacket(int type, const NetOutPacket& packet)
	{
		const int bits = packet.m_bitPos;
		int sizeClass = 0;
		while (NetCoalescePacket::GetMaxSize(sizeClass) < bits)
		{
			if (++sizeClass == NetCoalescePacket::NUM_SIZE_CLASSES)
			{
				return false;
			}
		}
		const int minimum = sizeClass != 0 ? NetCoalescePacket::GetMaxSize(sizeClass - 1) + 1 : 0;
		if (m_payload.m_maxBits - m_payload.m_bitPos < NetCoalescePacket::SIZE_BITS[sizeClass] + 8 + packet.m_bitPos)
		{
			return false;
		}
		m_payload.Write(type, 6);
		m_payload.Write(sizeClass, 2);
		m_payload.Write(packet.m_bitPos - minimum, NetCoalescePacket::SIZE_BITS[sizeClass]);
		if (packet.m_bitPos != 0)
		{
			NetInPacket data(packet);
			m_payload.Write(data);
		}
		m_header.Reset();
		m_header.Write(m_payload.GetByteSize(), 16);
		return true;
	}

	// the bits a packet of so many bits adds: its type and size class, and its length
	int NetOutCoalescePacket::GetPacketHeaderSize(int bits)
	{
		int sizeClass = 0;
		while (NetCoalescePacket::GetMaxSize(sizeClass) < bits && ++sizeClass != NetCoalescePacket::NUM_SIZE_CLASSES - 1)
		{
		}
		return NetCoalescePacket::SIZE_BITS[sizeClass] + 8;
	}

	// voice data added byte-aligned after the packets, when the datagram has room
	bool NetOutCoalescePacket::AddVoicePacket(const NetOutPacket& packet)
	{
		if (static_cast<int>(packet.GetByteSize() + HEADER_BYTES + m_payload.GetByteSize()) > MAX_BYTES)
		{
			return false;
		}
		if (packet.GetByteSize() == 0)
		{
			return false;
		}
		const int padding = (m_payload.m_maxBits - m_payload.m_bitPos) % 8;
		if (padding != 0)
		{
			m_payload.Write(0, padding);
		}
		NetInPacket data(packet);
		m_payload.Write(data);
		return true;
	}
}
