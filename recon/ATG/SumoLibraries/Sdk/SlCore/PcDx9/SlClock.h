#pragma once
#include "SlCore/Common/SlSystemTimeFields.h"

class SlClock
{
public:
	static SlSystemTimeFields GetSystemTime(bool utc);  // 0x00605AF0
	static unsigned int ms_uiLogicTicks;  // 0x00BC5940
};
