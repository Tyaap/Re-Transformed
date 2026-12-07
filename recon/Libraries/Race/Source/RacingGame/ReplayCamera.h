#pragma once
#include "CameraReplaySubject.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"

class Racer;

class ReplayCamera : public ::SlCameraBase
{
public:
    virtual ~ReplayCamera(); // 0x0088B7E0
    virtual void OnUpdate(float); // 0x0088BA00

    ReplayCamera(Racer*);  // 0x0088B6E0
    void OnUpdateOld(float);  // 0x0088B870

    CameraReplaySubject m_replaySubject; // +0x80
    Racer * m_pRacer; // +0x1F0
};

extern float g_ReplayCamera_Roll;                                           // 0x00C57340

extern float g_ReplayCamera_Back;                                           // 0x00BB4348  (-7.5)
extern float g_ReplayCamera_Up;                                             // 0x00BB434C  (0.6)
