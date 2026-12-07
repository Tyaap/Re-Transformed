#pragma once
#include "NetOutPacket.h"

namespace SumoNet {
class NetInPacket
{
public:
    NetInPacket() {}
    void Discard();  // 0x0075B850 (folded empty body)
    NetInPacket(const SumoNet::NetOutPacket &packet) : m_bitStart(0), m_numBits(packet.m_bitPos), m_bitPos(0), m_pData(packet.m_pData) {}
    void Init(const SumoNet::NetInPacket &packet, int bits) { m_bitStart = packet.m_bitStart + packet.m_bitPos; m_numBits = bits; m_bitPos = 0; m_pData = packet.m_pData; }
    int GetBitsLeft() const { return m_numBits - m_bitPos; }
    // in line only (console build names)
    void Init(const unsigned char *data, int size, bool bytes, int bitStart) { m_bitStart = bitStart; m_numBits = bytes ? size * 8 : size; m_bitPos = 0; m_pData = data; }
    void Init(const unsigned char *data, int size, bool bytes) { Init(data, size, bytes, 0); }
    void Reset() {}
    void DiscardBits(int bits) { m_bitPos += bits; }
    bool EndOfBits() const { return m_bitPos == m_numBits; }
    void ReadString(char *string, int count);  // no PC copy
    NetInPacket(const unsigned char*, int, bool);  // 0x00474D20
    int Read(int);  // 0x00474D60 [callgraph3]
    int Read(int, int);  // 0x00474D90 [callgraph3]
    void ReadBytes(unsigned char*, int);  // 0x00474DD0
    bool ReadBool();  // 0x00474E00 [callgraph3]
    void PeekString(char*, int) const;  // 0x00474E30

    int m_bitStart; // +0x0
    int m_numBits; // +0x4
    int m_bitPos; // +0x8
    const unsigned char * m_pData; // +0xC
};
}
