#pragma once
#include "NetOutPacket.h"

namespace SumoNet
{
class NetInPacket
{
public:
	NetInPacket() {}
	~NetInPacket();  // 0x0075B850 (empty body)
	void Discard();  // 0x0075B850
	NetInPacket(const SumoNet::NetOutPacket& packet) : m_bitStart(0), m_numBits(packet.m_bitPos), m_bitPos(0), m_pData(packet.m_pData) {}
	void Init(const SumoNet::NetInPacket& packet, int bits)
	{
		m_bitStart = packet.m_bitStart + packet.m_bitPos;
		m_numBits = packet.Clamp(bits);
		m_bitPos = 0;
		m_pData = packet.m_pData;
	}
	int GetBitsLeft() const { return m_numBits - m_bitPos; }

	// not in the original: nothing is read past the end of a packet. So many bits, or as many as are left
	int Clamp(int bits) const
	{
		const int left = m_numBits > m_bitPos ? m_numBits - m_bitPos : 0;
		return bits < 0 ? 0 : (bits < left ? bits : left);
	}
	void Init(const unsigned char* data, int size, bool bytes, int bitStart)
	{
		m_bitStart = bitStart;
		m_numBits = bytes ? size * 8 : size;
		m_bitPos = 0;
		m_pData = data;
	}
	void Init(const unsigned char* data, int size, bool bytes) { Init(data, size, bytes, 0); }
	void Reset() {}
	void DiscardBits(int bits) { m_bitPos += Clamp(bits); }
	bool EndOfBits() const { return m_bitPos >= m_numBits; }  // the original tests for exactly the end
	void ReadString(char* string, int count);
	NetInPacket(const unsigned char* data, int size, bool bytes);  // 0x00474D20
	int Read(int bitCount);  // 0x00474D60
	int Read(int minValue, int maxValue);  // 0x00474D90
	void ReadBytes(unsigned char* data, int count);  // 0x00474DD0
	bool ReadBool();  // 0x00474E00
	void PeekString(char* string, int count) const;  // 0x00474E30

private:
	unsigned int ReadBits(int bitCount);

public:
	int m_bitStart; // +0x0
	int m_numBits; // +0x4
	int m_bitPos; // +0x8
	const unsigned char* m_pData; // +0xC
};
}
