#pragma once
#include "SlPhysics/Common/Shared/SlCameraComponentAccel.h"
#include "SlPhysics/Common/Camera/SlCameraPerlinNoise.h"
#include "SlCameraLagSpring.h"

class SlCameraComponentAccelDef;
class SlCameraComponentCommon;
namespace SlSimdMath { class SlMatrix4; }
namespace SlSimdMath { class SlVector4; }

class SlCameraComponentAccelInstance
{
public:
    void UpdatePositionAcceleration(const SlCameraComponentCommon&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, const SlCameraComponentAccelDef&);  // 0x004C6280
    void UpdateJumpHeightOffset(const SlCameraComponentCommon&, const SlSimdMath::SlMatrix4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, const SlCameraComponentAccelDef&, unsigned int);  // 0x004C66E0 [callgraph2]
    void UpdateWorldUpPositionLag(const SlCameraComponentCommon&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, const SlCameraComponentAccelDef&);  // 0x004C6C40

    float m_lastSpeed; // +0x0
    SlCameraSpring m_spring; // +0x4
    float m_climbRate; // +0x1C
    float m_timeLanded; // +0x20
    float m_landedCopy; // +0x24
    float m_timeInAir; // +0x28
    float m_timeFalling; // +0x2C
    SlCameraSpring m_landSpring; // +0x30
    float m_landWeight; // +0x48
    float m_shakeWeight; // +0x4C
    SlCameraShakePerlinNoiseInstance m_landNoise; // +0x50
    float m_shakeTime; // +0x64
    float m_backOffset; // +0x68
    float m_upOffset; // +0x6C
    SlCameraLagSpring m_positionLag; // +0x70
    SlCameraLagSpring m_lookAtLag; // +0x90
};
