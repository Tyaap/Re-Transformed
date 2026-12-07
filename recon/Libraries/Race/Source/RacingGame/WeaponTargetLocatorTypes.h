#pragma once
// Hand-written. The member types of WeaponTargetLocator (laid out from its constructor, Reset,
// UpdateTargetLocator, CalculateFOVPlanes and UpdatePotentialTargets in
// Libraries/Race/Source/RacingGame/WeaponTargetLocator.cpp):
//   +0x10   the weapon's auto aim setup (WeaponAutoAimSetup)
//   +0x90   ten candidate targets (WeaponTarget, 0x30 bytes each)
//
// Not verified against the running game. The names are assumed.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "WeaponAutoAimSetup.h"

namespace SlSimdMath { class SlVector4; }

class Racer;

// one candidate: the racer's name and the racer, its score (far away until measured) and whether
// it is in view this frame
struct WeaponTarget
{
	const char* m_pName;                    // +0x00
	Racer* m_pRacer;                      // +0x04
	int m_unknown8;                            // +0x08
	unsigned int m_unknownC;                   // +0x0C
	SlSimdMath::SlVector4 m_score;        // +0x10
	int m_inView;                           // +0x20
	unsigned int m_unknown24[3];              // +0x24
};
