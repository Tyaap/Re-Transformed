#pragma once
// One of the minimap manager's eight markers (0x40 bytes): a word, a point (w = 1), a direction (the z axis) and a value.
// The manager's constructor and Destroy only clear them (Reset); nothing in the code reads them.
// The names are descriptive.
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

struct MiniMapMarker
{
	int m_active; // +0x00
	char _pad04[0xC];
	SlSimdMath::SlVector4 m_position; // +0x10
	SlSimdMath::SlVector4 m_direction; // +0x20
	int m_unknown30; // +0x30 (stored as an integer 0)
	char _pad34[0xC];

	// nothing set: the point at the origin, facing along z
	void Reset()
	{
		m_active = 0;
		SlSimdMath::SlVec(SlSimdMath::cWAxis).Store(m_position);
		SlSimdMath::SlVec(SlSimdMath::cZAxis).Store(m_direction);
		m_unknown30 = 0;
	}
};
