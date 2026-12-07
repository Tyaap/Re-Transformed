#include "SlMemory/Common/SlMemory.h"
#include "NetCompressedVector.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/SumoNet/SumoNet/SumoNetFloatCompress.h"

namespace
{
	const float kWThreshold = 0.5f;
}

NetCompressedVector::NetCompressedVector()
{
	m_fMinX = 0.0f;
	m_fMaxX = 0.0f;
	m_fMinY = 0.0f;
	m_bInitialised = 0;
	m_fMaxY = 0.0f;
	m_uBitsX = 0;
	m_fMinZ = 0.0f;
	m_uBitsY = 0;
	m_fMaxZ = 0.0f;
	m_uBitsZ = 0;
	m_uPackedZ = 0;
	m_uPackedY = 0;
	m_uPackedX = 0;
	m_bPackedW = 0;
}

NetCompressedVector::NetCompressedVector(float minimum, float maximum, unsigned int bits)
{
	m_fMinX = minimum;
	m_uPackedZ = 0;
	m_fMaxX = maximum;
	m_uPackedY = 0;
	m_uPackedX = 0;
	m_fMinY = minimum;
	m_bPackedW = 0;
	m_fMaxY = maximum;
	m_uBitsX = bits;
	m_fMinZ = minimum;
	m_uBitsY = bits;
	m_uBitsZ = bits;
	m_fMaxZ = maximum;
	m_bInitialised = 1;
}

NetCompressedVector::~NetCompressedVector()
{
}

void NetCompressedVector::Initialise()
{
	m_uPackedZ = 0;
	m_uPackedY = 0;
	m_uPackedX = 0;
	m_bPackedW = 0;
}

void NetCompressedVector::Setup(float minX, float maxX, unsigned int bitsX,
	float minY, float maxY, unsigned int bitsY,
	float minZ, float maxZ, unsigned int bitsZ)
{
	m_fMinX = minX;
	m_uBitsX = bitsX;
	m_fMaxX = maxX;
	m_fMinY = minY;
	m_fMinZ = minZ;
	m_uBitsZ = bitsZ;
	m_bInitialised = 1;
	m_fMaxY = maxY;
	m_uBitsY = bitsY;
	m_fMaxZ = maxZ;
}

void NetCompressedVector::Write(SumoNet::NetOutPacket& packet) const
{
	packet.Write(m_uPackedX, m_uBitsX);
	packet.Write(m_uPackedY, m_uBitsY);
	packet.Write(m_uPackedZ, m_uBitsZ);
	packet.WriteBool(m_bPackedW);
}

void NetCompressedVector::Read(SumoNet::NetInPacket& packet)
{
	m_uPackedX = packet.Read(m_uBitsX);
	m_uPackedY = packet.Read(m_uBitsY);
	m_uPackedZ = packet.Read(m_uBitsZ);
	m_bPackedW = packet.ReadBool();
}

int NetCompressedVector::GetBitSize() const
{
	return m_uBitsZ + m_uBitsY + 1 + m_uBitsX;
}

bool NetCompressedVector::SetVector(const SlSimdMath::SlVector4& vector)
{
	const float x = vector.X();
	float y = vector.Y();
	float z = vector.Z();

	const bool clamped = x < m_fMinX || m_fMaxX < x || y < m_fMinY || m_fMaxY < y ||
		z < m_fMinZ || m_fMaxZ < z;

	const float cx = x < m_fMinX ? m_fMinX : (x > m_fMaxX ? m_fMaxX : x);
	y = y < m_fMinY ? m_fMinY : (y > m_fMaxY ? m_fMaxY : y);
	z = z < m_fMinZ ? m_fMinZ : (z > m_fMaxZ ? m_fMaxZ : z);

	m_uPackedX = SumoNet::NetFloatCompress(static_cast<unsigned char>(m_uBitsX), cx, m_fMinX, m_fMaxX);
	m_uPackedY = SumoNet::NetFloatCompress(static_cast<unsigned char>(m_uBitsY), y, m_fMinY, m_fMaxY);
	m_uPackedZ = SumoNet::NetFloatCompress(static_cast<unsigned char>(m_uBitsZ), z, m_fMinZ, m_fMaxZ);

	m_bPackedW = vector.W() > kWThreshold;
	return !clamped;
}

SlSimdMath::SlVector4 NetCompressedVector::GetVector() const
{
	SlSimdMath::SlVector4 result = SlSimdMath::SlVec(g_SlVector4_Zero);

	result.m.m128_f32[0] = SumoNet::NetFloatDecompress(static_cast<unsigned char>(m_uBitsX), m_uPackedX, m_fMinX, m_fMaxX);
	result.m.m128_f32[1] = SumoNet::NetFloatDecompress(static_cast<unsigned char>(m_uBitsY), m_uPackedY, m_fMinY, m_fMaxY);
	result.m.m128_f32[2] = SumoNet::NetFloatDecompress(static_cast<unsigned char>(m_uBitsZ), m_uPackedZ, m_fMinZ, m_fMaxZ);
	result.m.m128_f32[3] = m_bPackedW != 0 ? 1.0f : 0.0f;
	return result;
}
