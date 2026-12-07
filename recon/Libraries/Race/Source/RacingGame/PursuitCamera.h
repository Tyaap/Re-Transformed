#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/RacingGame/GameCamera.h"

namespace SlSimdMath { class SlVector4; }

class PursuitCamera : public CameraBase
{
public:
    virtual void Update(float) override; // 0x00782600

    PursuitCamera();  // 0x00782550

    SlSimdMath::SlVector4 m_position; // +0x10
    SlSimdMath::SlVector4 m_lookAt; // +0x20
    SlSimdMath::SlVector4 m_up; // +0x30
};
