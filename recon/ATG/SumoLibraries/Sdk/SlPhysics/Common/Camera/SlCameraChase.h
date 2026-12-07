#pragma once
#include "SlPhysics/Common/Camera/SlCameraSaveLoad.h"
#include "SlPhysics/Common/Shared/SlCameraComponentFovInstance.h"
#include "SlPhysics/Common/Shared/SlCameraComponentEulerInstance.h"
#include "SlPhysics/Common/Shared/SlCameraComponentAccelInstance.h"
#include "SlPhysics/Common/Shared/SlCameraComponentImpactInstance.h"
#include "SlPhysics/Common/Shared/SlCameraComponentShakeInstance.h"
#include "SlPhysics/Common/Shared/SlCameraComponentRubberNeckInstance.h"
#include "SlCameraComponentTargetSlideInstance.h"
#include "SlCameraComponentBoostInstance.h"
#include "SlCameraBase.h"

class SlXMLAttribute;

// No vtable of its own (abstract);
// its virtual function count is unknown.
class SlCameraChase : public ::SlCameraBase
{
public:
    virtual void Serialise(SlXMLAttribute*, unsigned int);
    SlCameraChase(const char*);
    virtual ~SlCameraChase();
    virtual void OnUpdate(float);

    // SlCameraChase(const char*);  // 0x004C5800
    // ~SlCameraChase();  // 0x004C5950
    // ~SlCameraChase();  // 0x004C5A70
    // OnUpdate(float);  // 0x004C5AD0 [callers2]

    SlCameraChaseParams m_params; // +0x80
    SlCameraComponentFovInstance m_fovInstance; // +0x390
    SlCameraComponentEulerInstance m_eulerInstance; // +0x3A0
    SlCameraComponentAccelInstance m_accelInstance; // +0x430
    SlCameraComponentImpactInstance m_impactInstance; // +0x4E0
    SlCameraComponentShakeInstance m_shakeInstance; // +0x570
    SlCameraComponentRubberNeckInstance m_rubberNeckInstance; // +0x5F0
    SlCameraComponentTargetSlideInstance m_targetSlideInstance; // +0x600
    SlCameraComponentBoostInstance m_boostInstance; // +0x610
};
