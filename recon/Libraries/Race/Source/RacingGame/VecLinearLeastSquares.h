#pragma once
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlSimd.h"

namespace SlSimdMath { class SlVector4; }

class VecLinearLeastSquares
{
public:
	bool IsValid() const;  // 0x008D95F0
	void Reset();  // 0x008D9600
	void Add(const SlSimdMath::SlVector4& position, const SlSimdMath::SlVector4& value);  // 0x008D9690
	void FindBestFit();  // 0x008D9790
	SlSimdMath::SlVector4 Get(const SlSimdMath::SlVector4& position) const;  // 0x008D9940
	void GetTail(SlSimdMath::SlVector4& position, SlSimdMath::SlVector4& value) const;  // 0x008D99C0
	VecLinearLeastSquares();  // 0x008D9A00

	SlSimdMath::SlVector4 m_positions[4]; // +0x0
	SlSimdMath::SlVector4 m_values[4]; // +0x40
	SlSimdMath::SlVector4 m_offset; // +0x80
	SlSimdMath::SlVector4 m_slope; // +0x90
	unsigned char m_head; // +0xA0
	unsigned char m_count; // +0xA1
	unsigned char m_flags; // +0xA2
};
