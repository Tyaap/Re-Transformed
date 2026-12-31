#pragma once
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlSimd.h"

namespace SlSimdMath { class SlVector4; }
namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetCompressedVector
{
public:
	virtual ~NetCompressedVector(); // 0x00845EC0

	void Initialise();  // 0x00845D70
	void SetConstraints(float minX, float maxX, unsigned int bitsX, float minY, float maxY, unsigned int bitsY, float minZ, float maxZ, unsigned int bitsZ);  // 0x00845D80
	void Write(SumoNet::NetOutPacket& packet) const;  // 0x00845DD0
	void Read(SumoNet::NetInPacket& packet);  // 0x00845E20
	int GetBitSize() const;  // 0x00845E70
	NetCompressedVector();  // 0x00845E80
	NetCompressedVector(float minimum, float maximum, unsigned int bits);  // 0x00845F00
	bool SetVector(const SlSimdMath::SlVector4& vector);  // 0x00845F50
	SlSimdMath::SlVector4 GetVector() const;  // 0x00846100

	unsigned char m_bInitialised; // +0x4
	float m_fMinX; // +0x8
	float m_fMaxX; // +0xC
	unsigned int m_uBitsX; // +0x10
	float m_fMinY; // +0x14
	float m_fMaxY; // +0x18
	unsigned int m_uBitsY; // +0x1C
	float m_fMinZ; // +0x20
	float m_fMaxZ; // +0x24
	unsigned int m_uBitsZ; // +0x28
	unsigned int m_uPackedX; // +0x2C
	unsigned int m_uPackedY; // +0x30
	unsigned int m_uPackedZ; // +0x34
	bool m_bPackedW; // +0x38
};
