#pragma once
#include "SlPhysics/Common/Camera/SlCameraSubject.h"

class SlAeroplane;

// Base class given by hand (docs/Overrides.csv).
class SlCameraAeroplaneSubject : public SlCameraSubject
{
public:
    ~SlCameraAeroplaneSubject();
    SlCameraAeroplaneSubject(SlAeroplane&);  // 0x004BEE00
    void Update(float);  // 0x004BEE40

    SlAeroplane * m_pPhysics; // +0x130
};
