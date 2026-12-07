// The water manager's record of one floating object (a WaterFloaterHandle's data), on the manager's
// list. Not verified against the running game; the names are descriptive guesses.
#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

class Water13Simulation;

class WaterFloaterData
{
public:
	SlSimdMath::SlVector4 m_origin;       // +0x00 the point of the simulation's quad
	SlSimdMath::SlVector4 m_direction;    // +0x10 the way the height moves it
	SlSimdMath::SlVector4 m_coordinate;   // +0x20 where to sample the height; w: its rest depth
	::Water13Simulation* m_pSimulation;     // +0x30 0 until initialised
	WaterFloaterData* m_pNext;              // +0x34
	WaterFloaterData* m_pPrev;              // +0x38
	char m_unknown3C[0x4];
};
