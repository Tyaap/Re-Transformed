#pragma once
#include "SlPhysics/Common/Camera/SlCameraSubject.h"

class BoatPhysics;
namespace SlSimdMath { class SlVector4; }

// Base class given by hand (docs/Overrides.csv).
class SlCameraBoatSubject : public SlCameraSubject
{
public:
    ~SlCameraBoatSubject();
    SlCameraBoatSubject(BoatPhysics&);  // 0x004BEF60
    void Reset();  // 0x004BEFE0
    void Update(float);  // 0x004BF020

    BoatPhysics * m_pPhysics; // +0x130
    SlSimdMath::SlVector4 m_smoothedUp; // +0x140
    int m_justReset; // +0x150
};
