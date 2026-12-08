#pragma once
// stFrontEndExposedGlobals::GetInstance: the one tuning object, made on first use. Files that read the front-end tuning
// include this.
#include "cFrontEndManager.h"

inline stFrontEndExposedGlobals* stFrontEndExposedGlobals::GetInstance()
{
	static stFrontEndExposedGlobals s_instance;  // 0x00EEC690
	return &s_instance;
}
