#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

#include "SlPhysics/Common/Camera/SlCameraSubject.h"

class Racer;

class CameraApprovalViewerSubject : public SlCameraSubject
{
public:
    virtual ~CameraApprovalViewerSubject(); // 0x008D2140
    virtual void Update(float) override; // 0x0088B0A0
    virtual void Reset() override; // 0x0075B850

    static float m_fRoll;  // 0x00C540F8

    void SetParameters(bool, bool, bool, float, float, float, float, float, float, float, float, float, float, float);  // 0x0088AFD0 [callgraph2]
    CameraApprovalViewerSubject(Racer*);  // 0x0088B060 [vtable-ref]
    // ~CameraApprovalViewerSubject();  // 0x008D20F0 [callgraph2]

    Racer * m_pRacer; // +0x130
    bool m_zoomEnabled; // +0x134
    bool m_rollEnabled; // +0x135
    bool m_panButtonEnabled; // +0x136
    float m_deadZone; // +0x138
    float m_minZoom; // +0x13C
    float m_maxZoom; // +0x140
    float m_zoomSpeed; // +0x144
    float m_minPitch; // +0x148
    float m_maxPitch; // +0x14C
    float m_turnSpeed; // +0x150
    float m_minPan; // +0x154
    float m_maxPan; // +0x158
    float m_panSpeed; // +0x15C
    float m_rollSpeed; // +0x160
};
