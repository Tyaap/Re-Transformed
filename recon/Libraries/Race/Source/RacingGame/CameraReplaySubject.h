#pragma once
#include "Libraries/Race/Source/RacingGame/CameraApprovalViewerSubject.h"

class Racer;

class CameraReplaySubject : public SlCameraSubject
{
public:
    virtual void Update(float) override; // 0x008D2180
    virtual void Reset() override; // 0x0075B850

    void SetParameters(bool, bool, bool, float, float, float, float, float, float, float, float, float, float, float);

    CameraReplaySubject(Racer*);  // 0x008D2100 [vtable-ref]

    Racer * m_pRacer; // +0x130
    bool m_unknown134; // +0x134
    bool m_roll; // +0x135
    bool m_unknown136; // +0x136
    float m_deadZone; // +0x138
    float m_unknown13C; // +0x13C
    float m_unknown140; // +0x140
    float m_backSpeed; // +0x144
    float m_pitchMin; // +0x148
    float m_pitchMax; // +0x14C
    float m_turnSpeed; // +0x150
    float m_offsetMin; // +0x154
    float m_offsetMax; // +0x158
    float m_moveSpeed; // +0x15C
    float m_rollSpeed; // +0x160
};

extern float g_ReplayCamera_Across;                                         // 0x00BB4350  (1.26)
