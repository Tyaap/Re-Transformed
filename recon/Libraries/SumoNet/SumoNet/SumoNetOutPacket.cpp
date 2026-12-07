// Identifiers that are not from the matched symbols
// (m_bitPos, m_pData, locals, parameter names) are descriptive guesses.
// The call to BitPacker::PackBits below is the same call with the same arguments.
#include "SlMemory/Common/SlMemory.h"
#include "BitPacker.h"
#include "NetInPacket.h"
#include "NetOutPacket.h"
#include <algorithm>

namespace SumoNet
{
	NetOutPacket::~NetOutPacket()
	{
	}

	void NetOutPacket::Write(unsigned int value, int bitCount)
	{
		BitPacker::PackBits(value, bitCount, m_pData, m_bitPos);
		m_bitPos += bitCount;
	}

	// Writes a value known to lie in [minValue, maxValue] with just enough bits for the range.
	void NetOutPacket::Write(int value, int minValue, int maxValue)
	{
		unsigned int range = maxValue - minValue;
		int bitCount = 0;
		do
		{
			++bitCount;
			range >>= 1;
		} while (range != 0);

		Write(static_cast<unsigned int>(value - minValue), bitCount);
	}

	void NetOutPacket::WriteBytes(const unsigned char* data, int count)
	{
		for (int i = 0; i < count; ++i)
		{
			Write(data[i], 8);
		}
	}

	// same loop as WriteBytes: each character goes out as 8 bits, no terminator is added
	void NetOutPacket::WriteString(const char* text, int count)
	{
		for (int i = 0; i < count; ++i)
		{
			Write(static_cast<unsigned char>(text[i]), 8);
		}
	}

	void NetOutPacket::WriteBool(bool value)
	{
		if (value)
		{
			Write(1, 1);
		}
		else
		{
			Write(0, 1);
		}
	}

	// a packet writing into the buffer (its size in bytes)
	NetOutPacket::NetOutPacket(unsigned char* buffer, int size)
		: m_maxBits(size * 8)
		, m_bitPos(0)
		, m_pData(buffer)
	{
	}

	// what is left of an in packet, 32 bits at a time
	void NetOutPacket::Write(NetInPacket& packet)
	{
		int bits = packet.GetBitsLeft();
		if (bits >= 32)
		{
			unsigned int words = static_cast<unsigned int>(bits) >> 5;
			bits -= words * 32;
			do
			{
				Write(packet.Read(32), 32);
			} while (--words != 0);
		}
		if (bits != 0)
		{
			Write(packet.Read(bits), bits);
		}
	}

	unsigned int NetOutPacket::GetByteSize() const
	{
		unsigned int bytes = static_cast<unsigned int>(m_bitPos) >> 3;
		if ((m_bitPos & 7) != 0)
		{
			++bytes;
		}
		return bytes;
	}

	// the low BITS bits of VALUE to POSITION in big-endian DATA (high bits first)
	void BitPacker::PackBits(const unsigned int& value, unsigned int bits, unsigned char* data, unsigned int position)
	{
		const unsigned int end = bits + position;
		int rightShift = static_cast<int>(end) - 32;
		if (rightShift < 0)
		{
			rightShift = rightShift % 8 + 8;
		}
		rightShift %= 8;
		int sourceAt = 32 - static_cast<int>(bits);
		const int leftShift = 8 - rightShift;
		const int firstByte = sourceAt / 8;
		unsigned char* target = data + static_cast<int>(position) / 8;
		unsigned int swapped = value;
		std::reverse(reinterpret_cast<unsigned char*>(&swapped), reinterpret_cast<unsigned char*>(&swapped) + sizeof(swapped));
		int sourceEnd = firstByte * 8 + 8;
		const unsigned char* source = reinterpret_cast<const unsigned char*>(&swapped) + firstByte;
		if (position < end)
		{
			int targetEnd = static_cast<int>(position) / 8 * 8 + 8 - (static_cast<int>(end) - 32);
			unsigned int at = position;
			do
			{
				const bool same = targetEnd == sourceEnd;
				const bool sourceFirst = sourceEnd < targetEnd;
				const bool targetFirst = targetEnd < sourceEnd;
				const int next = targetFirst ? targetEnd : sourceEnd;
				unsigned char part = *source;
				unsigned char mask = static_cast<unsigned char>(0xFF >> (static_cast<unsigned char>(sourceAt - sourceEnd) + 8));
				if (targetFirst)
				{
					part >>= rightShift;
					mask >>= rightShift;
				}
				if (sourceFirst)
				{
					part <<= leftShift;
					mask <<= leftShift;
				}
				at += next - sourceAt;
				sourceAt = next;
				*target = (~mask & *target) | (part & mask);
				if (targetFirst || same)
				{
					++target;
					targetEnd += 8;
				}
				if (sourceFirst || same)
				{
					++source;
					sourceEnd += 8;
				}
			} while (at < end);
		}
	}
}
