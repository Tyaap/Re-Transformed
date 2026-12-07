// Identifiers that are not from the matched symbols
// (m_bitStart, m_bitPos, m_pData, locals, parameter names) are descriptive guesses.
// ReadString(char*, int) is PeekString followed by advancing the position (used in ReadBytes and
// three other callers). The calls to BitPacker::UnPackBits and PeekString below are the same calls
// with the same arguments.
#include "SlMemory/Common/SlMemory.h"
#include "BitPacker.h"
#include "NetInPacket.h"
#include <algorithm>

namespace SumoNet
{
	int NetInPacket::Read(int bitCount)
	{
		unsigned int value;
		BitPacker::UnPackBits(&value, bitCount, m_pData, m_bitStart + m_bitPos);
		m_bitPos += bitCount;
		return value;
	}

	// Reads a value known to lie in [minValue, maxValue], stored with just enough bits for the range.
	int NetInPacket::Read(int minValue, int maxValue)
	{
		unsigned int range = maxValue - minValue;
		int bitCount = 0;
		do
		{
			++bitCount;
			range >>= 1;
		} while (range != 0);

		unsigned int value;
		BitPacker::UnPackBits(&value, bitCount, m_pData, m_bitStart + m_bitPos);
		m_bitPos += bitCount;
		return value + minValue;
	}

	void NetInPacket::ReadString(char* string, int count)
	{
		PeekString(string, count);
		m_bitPos += count * 8;
	}

	void NetInPacket::ReadBytes(unsigned char* data, int count)
	{
		ReadString(reinterpret_cast<char*>(data), count);
	}

	bool NetInPacket::ReadBool()
	{
		unsigned int value;
		BitPacker::UnPackBits(&value, 1, m_pData, m_bitStart + m_bitPos);
		++m_bitPos;
		return value != 0;
	}

	void NetInPacket::PeekString(char* string, int count) const
	{
		for (int i = 0; i < count; ++i)
		{
			unsigned int value;
			BitPacker::UnPackBits(&value, 8, m_pData, m_bitPos + i * 8 + m_bitStart);
			string[i] = static_cast<char>(value);
		}
	}

	// a packet over the data: its size in bytes (or in bits when BYTES is false)
	NetInPacket::NetInPacket(const unsigned char* data, int size, bool bytes)
	{
		if (bytes)
		{
			m_numBits = size * 8;
		}
		else
		{
			m_numBits = size;
		}
		m_bitStart = 0;
		m_bitPos = 0;
		m_pData = data;
	}

	// BITS bits from POSITION in big-endian DATA, as an integer (high bits first)
	void BitPacker::UnPackBits(unsigned int* value, unsigned int bits, const unsigned char* data, unsigned int position)
	{
		const unsigned int end = position + bits;
		int leftShift = static_cast<int>(end) - 32;
		if (leftShift < 0)
		{
			leftShift = leftShift % 8 + 8;
		}
		leftShift %= 8;
		const int rightShift = 8 - leftShift;
		int sourceEnd = static_cast<int>(position) / 8 * 8 + 8;
		const unsigned char* source = data + static_cast<int>(position) / 8;
		const int firstByte = (32 - static_cast<int>(bits)) / 8;
		unsigned int result = 0;
		unsigned char* target = reinterpret_cast<unsigned char*>(&result) + firstByte;
		if (position < end)
		{
			int targetEnd = static_cast<int>(end) + firstByte * 8 - 24;
			unsigned int at = position;
			do
			{
				const bool same = sourceEnd == targetEnd;
				const bool targetFirst = sourceEnd > targetEnd;
				const bool sourceFirst = sourceEnd < targetEnd;
				const unsigned int next = sourceFirst ? sourceEnd : targetEnd;
				unsigned char part = static_cast<unsigned char>(0xFF >> (static_cast<unsigned char>(at - sourceEnd) + 8)) & *source;
				if (sourceFirst)
				{
					part <<= leftShift;
				}
				if (targetFirst)
				{
					part >>= rightShift;
				}
				*target |= part;
				if (sourceFirst || same)
				{
					++source;
					sourceEnd += 8;
				}
				if (targetFirst || same)
				{
					++target;
					targetEnd += 8;
				}
				at = next;
			} while (at < end);
		}
		unsigned int swapped = result;
		std::reverse(reinterpret_cast<unsigned char*>(&swapped), reinterpret_cast<unsigned char*>(&swapped) + sizeof(swapped));
		*value = swapped;
	}

	void NetInPacket::Discard()
	{
	}
}
