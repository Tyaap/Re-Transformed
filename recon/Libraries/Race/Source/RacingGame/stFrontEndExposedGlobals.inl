#pragma once
// Hand-written. stFrontEndExposedGlobals::GetInstance (its local s_instance; no out-of-line copy there) is inlined into its callers: the one tuning object at
// 0x00EEC690, made on first use (guard bit 0 of 0x00EEC978). The PC's out-of-line copy 0x00492EC0 is the one
// PickupBehaviour_AllStarMedal calls. Files that read the front-end tuning include this.
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"

inline ::stFrontEndExposedGlobals* stFrontEndExposedGlobals::GetInstance()
{
	static ::stFrontEndExposedGlobals s_instance;   // 0x00EEC690, guard bit 0 of 0x00EEC978
	return &s_instance;
}
