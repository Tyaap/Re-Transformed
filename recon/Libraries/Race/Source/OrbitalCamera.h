#pragma once
#include "Libraries/Race/Source/RacingGame/CameraApprovalViewerSubject.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"

class Racer;

class OrbitalCamera : public ::SlCameraBase
{
public:
    virtual ~OrbitalCamera(); // 0x0088CD80
    virtual void OnUpdate(float); // 0x0088CE10

    OrbitalCamera(Racer*);  // 0x0088CC80

    CameraApprovalViewerSubject m_subject; // +0x80
    Racer * m_pRacer; // +0x1F0
};
