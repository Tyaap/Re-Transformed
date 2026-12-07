#pragma once
#include "SlPhysics/Common/Camera/SlCameraBase.h"

class CustomCamera : public ::SlCameraBase
{
public:
    virtual ~CustomCamera(); // 0x0088B6A0
    virtual void OnUpdate(float); // 0x0068CB30

    CustomCamera();  // 0x0088B680
};
