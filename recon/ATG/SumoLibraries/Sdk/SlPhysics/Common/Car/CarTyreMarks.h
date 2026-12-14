#pragma once
#include "CarTyreMarkStrip.h"

namespace SlSimdMath { class SlVector4; }

class CarTyreMarks
{
public:
	virtual ~CarTyreMarks();  // 0x004C1460
	void DecayWheel(int wheel, float dt, float free);
	CarTyreMarks();  // 0x004C1440
	void Create(unsigned int);  // 0x004C14D0
	void Reset();  // 0x004C1540
	void PreUpdate(float);  // 0x004C15A0
	void BreakStrip();  // 0x004C16E0
	// Not in the original: a wheel's provisional newest point for a physics step between the 60 Hz points (gone
	// when it cannot follow the strip: no intensity, another surface, a full or new segment)
	void UpdateWheelTip(int wheel, float intensity, unsigned int surface, float width, const SlSimdMath::SlVector4& position,
		const SlSimdMath::SlVector4& across, const SlSimdMath::SlVector4& normal);
	void UpdateWheel(int, float, unsigned int, float, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x004C1700

	Strip* m_pStrips; // +0x4
	unsigned int m_count; // +0x8
};
