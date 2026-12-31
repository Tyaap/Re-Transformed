#pragma once
#include "CarTyreMarkStrip.h"

namespace SlSimdMath { class SlVector4; }

class CarTyreMarks
{
public:
	virtual ~CarTyreMarks();  // 0x004C1460
	void DecayWheel(int wheel, float dt, float free);
	CarTyreMarks();  // 0x004C1440
	void Create(unsigned int count);  // 0x004C14D0
	void Reset();  // 0x004C1540
	void PreUpdate(float dt);  // 0x004C15A0
	void BreakStrip();  // 0x004C16E0
	void UpdateWheel(int wheel, float intensity, unsigned int surface, float width, const SlSimdMath::SlVector4& position, const SlSimdMath::SlVector4& across,
		const SlSimdMath::SlVector4& normal);  // 0x004C1700

	Strip* m_pStrips; // +0x4
	unsigned int m_count; // +0x8
};
