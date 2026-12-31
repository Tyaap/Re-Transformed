#pragma once
#include "string.h"

namespace SumoNet { class NetInPacket; }

namespace SumoNet
{
class NetOutPacket
{
public:
	virtual ~NetOutPacket(); // 0x00482DD0
	virtual void Write(unsigned int value, int bitCount); // 0x00474FD0

	void Reset() { m_bitPos = 0; }
	int GetBitSize() const { return m_bitPos; }
	void Copy(const SumoNet::NetOutPacket& packet)
	{
		m_bitPos = packet.m_bitPos;
		memcpy(m_pData, packet.m_pData, GetByteSize());
	}
	SumoNet::NetOutPacket& operator=(const SumoNet::NetOutPacket& packet) { Copy(packet); return *this; }

	NetOutPacket(unsigned char* buffer, int size);  // 0x00474FA0
	void Write(int value, int minValue, int maxValue);  // 0x00475000
	void WriteBytes(const unsigned char* data, int count);  // 0x00475030
	void WriteString(const char* text, int count);  // 0x00475060
	void WriteBool(bool value);  // 0x00475090
	void Write(SumoNet::NetInPacket& packet);  // 0x004750B0
	unsigned int GetByteSize() const;  // 0x00475140

	int m_maxBits; // +0x4
	int m_bitPos; // +0x8
	unsigned char* m_pData; // +0xC
};
}
