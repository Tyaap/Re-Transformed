// Hand-written. The racing line segment search's query and result
// (NavRacingLineLocation::CheckForBest): the position and up vector, the line and the segment to
// test, and the nearest segment found ahead and facing away with their distances.
#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

namespace Siff { namespace NavData { class NavRacingLine; } }

class CheckForBestParams
{
public:
	// m_options: a waypoint whose side faces away from m_up counts as behind. Guessed: the name.
	enum
	{
		kOption_CheckFacing = 0x1
	};

	// the nearest distance found ahead, or the one facing away when only it was found
	float GetBestDistance() const;                                          // 0x004E1770

	SlSimdMath::SlVector4 m_position;     // +0x00
	SlSimdMath::SlVector4 m_up;           // +0x10
	const Siff::NavData::NavRacingLine* m_pLine;   // +0x20
	int m_segment;                          // +0x24 the segment to test
	int m_best;                             // +0x28 the nearest segment ahead
	int m_bestBehind;                       // +0x2C the nearest segment facing away
	float m_bestDistance;                   // +0x30
	float m_bestBehindDistance;             // +0x34
	unsigned int m_include;                 // +0x38
	unsigned int m_exclude;                 // +0x3C
	unsigned int m_options;                 // +0x40 bit 0: check the waypoint faces the up vector
};
