#pragma once
#include "TouchArea.h"
#include "TouchMenuAreaType.h"

class cTouchAreaList
{
public:
	TouchArea* GetArea(unsigned int index);  // 0x00747D60
	unsigned int GetNumAreas() const;  // 0x00747D30
	void ResetAreaStates();  // 0x00747D40
	cTouchAreaList();  // 0x00747F60
	int AddArea(unsigned int hash, unsigned int id, unsigned int kind, unsigned int flags);  // 0x00747FB0
	int AddArea(const TouchAreaRect& rect, const TouchAreaTransform& transformA, const TouchAreaTransform& transformB, unsigned int id, unsigned int kind,
		unsigned int flags);  // 0x00748020
	int AddAreas(char* format, unsigned int firstId, unsigned int firstNumber, ::cTouchMenuArea::AreaType kind, unsigned int count, unsigned int flags);  // 0x007480A0
	void Clear();  // 0x007481B0

	unsigned int m_count; // +0x0
	TouchArea m_areas[64]; // +0x4
};

// AddArea's whole-screen area (Guessed: name)
const unsigned int kFullScreenArea = 0xFFFFFFFF;
