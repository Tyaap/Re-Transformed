#pragma once
#include "SlPhysics/Common/Camera/SlCameraSubject.h"

class CarPhysics;

// Base class given by hand (docs/Overrides.csv).
class SlCameraCarSubject : public SlCameraSubject
{
public:
    ~SlCameraCarSubject();
    SlCameraCarSubject(CarPhysics&);  // 0x004BE830
    void Update(float);  // 0x004BE870
    // ~SlCameraCarSubject();  // 0x004BEFA0

    CarPhysics * m_pPhysics; // +0x130
};
