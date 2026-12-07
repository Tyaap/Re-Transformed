#pragma once
// Hand-written. One edge pair of a drift zone strip (SeInstanceNodeDriftZone, 100 of
// them, 0x30 bytes each): the two edge positions and the strip's v texture coordinate, read by
// GenerateVerts. Guessed: every name; the tail is never read there.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

struct DriftZoneVertPair
{
	SlSimdMath::SlVector4 m_edges[2];   // +0x00
	float m_v;                            // +0x20
	unsigned int m_unknown24[3];          // +0x24
};
