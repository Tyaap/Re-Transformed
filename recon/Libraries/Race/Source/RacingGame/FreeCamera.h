#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"

namespace SlSimdMath { class SlVector4; }

class FreeCamera : public ::SlCameraBase
{
public:
    virtual ~FreeCamera(); // 0x0088CF60
    virtual void OnUpdate(float); // 0x0088CFA0

    FreeCamera();  // 0x0088CF30

    SlSimdMath::SlVector4 m_rotation; // +0x80
};
