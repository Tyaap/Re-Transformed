#pragma once
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"

namespace SlSimdMath { class SlVector4; }

class TrackPreviewCamera : public ::SlCameraBase
{
public:
    virtual ~TrackPreviewCamera(); // 0x0088BD40
    virtual void OnUpdate(float); // 0x0088BDD0

    TrackPreviewCamera();  // 0x0088BC70

    float m_unknown80; // +0x80
    float m_unknown84; // +0x84
    float m_unknown88; // +0x88
    float m_unknown8C; // +0x8C
    NavRacingLineTracker m_tracker; // +0x90
    SlSimdMath::SlMatrix4 m_gridMatrix; // +0x260
    int m_started; // +0x2A0
    SlSimdMath::SlVector4 m_side; // +0x2B0
    SlSimdMath::SlVector4 m_dir; // +0x2C0
};
