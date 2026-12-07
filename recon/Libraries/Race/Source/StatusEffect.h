#pragma once
#include "Libraries/Race/Source/StatusSlot.h"
#include "Libraries/Race/Source/status_type.h"

class StatusController
{
public:
    int FindStatus(status_type);  // no PC copy (in line in ClearStatus, GetTimeLeft and SetStatus)
    int FindClear();  // no PC copy (in line in SetStatus)
    void UpdateStatus(float);  // 0x00737FD0
    void ClearAllStatus();  // 0x007380B0
    StatusController();  // 0x007380D0
    void ClearStatus(::status_type);  // 0x00738110 [callgraph3]
    float GetTimeLeft(::status_type);  // 0x00738160 [callgraph2]
    void SetStatus(::status_type, float);  // 0x00738190 [callgraph2]

    StatusSlot m_slots[32]; // +0x0
    unsigned int m_activeStatusMask; // +0x100
};

// a status that never runs out (SetStatus)
const float kStatusForever = 3.4028235e37f;
