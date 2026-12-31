#pragma once
// The types WeaponTargetLocator uses: its auto aim setup and the candidate target record.
// The names are assumed.
#include "SlMaths/Common/SlVector4.h"
#include "WeaponTargetLocatorSetup.h"

namespace SlSimdMath { class SlVector4; }

class Racer;

// one candidate: the racer's name and the racer, its score (far away until measured) and whether
// it is in view this frame
struct WeaponTarget
{
	const char* m_pName; // +0x00
	Racer* m_pRacer; // +0x04
	int m_numLocks; // +0x08  Guessed: the name.
	unsigned int m_unknownC; // +0x0C
	SlSimdMath::SlVector4 m_score; // +0x10
	int m_inView; // +0x20
	unsigned int m_unknown24[3]; // +0x24
};
