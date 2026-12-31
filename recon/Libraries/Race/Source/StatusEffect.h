#pragma once
#include "StatusSlot.h"
#include "status_type.h"
#include "SlMaths/Common/SlMathsConstants.h"

class StatusController
{
public:
	int FindStatus(status_type status);
	int FindClear();
	void UpdateStatus(float dt);  // 0x00737FD0
	void ClearAllStatus();  // 0x007380B0
	StatusController();  // 0x007380D0
	void ClearStatus(status_type status);  // 0x00738110
	float GetTimeLeft(status_type status);  // 0x00738160
	void SetStatus(status_type status, float time);  // 0x00738190

	StatusSlot m_slots[32]; // +0x0
	unsigned int m_activeStatusMask; // +0x100
};

// a status that never runs out (SetStatus)
const float kStatusForever = SL_F32_MAX;
