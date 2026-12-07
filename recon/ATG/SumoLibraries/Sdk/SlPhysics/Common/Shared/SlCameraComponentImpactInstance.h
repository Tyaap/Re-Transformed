#pragma once
#include "SlPhysics/Common/Shared/SlCameraComponentAccel.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SlPhysics/Common/Camera/SlCameraPerlinNoise.h"

class SlCameraComponentCommon;
class SlCameraComponentImpactDef;
namespace SlSimdMath { class SlVector4; }

class SlCameraComponentImpactInstance
{
public:
    void UpdateImpactShake(const SlCameraComponentCommon&, const SlSimdMath::SlMatrix4&, SlSimdMath::SlVector4&, const SlCameraComponentImpactDef&);  // 0x004CB0E0 [callgraph2]
    void TriggerImpactShake(const SlCameraComponentCommon&, const SlCameraComponentImpactDef&, float);  // 0x004CB420
    void UpdateShake(const SlCameraComponentCommon&, const SlCameraComponentImpactDef&);  // 0x004CB490

    SlSimdMath::SlVector4 m_direction; // +0x0
    SlCameraSpring m_spring; // +0x10
    int m_active; // +0x28
    float m_kickTime; // +0x2C
    SlCameraShakePerlinNoiseInstance m_shakeNoise; // +0x30
    float m_shakeAmplitude; // +0x44
    float m_shakeDecay; // +0x48
    float m_shakeFade; // +0x4C
    SlSimdMath::SlMatrix4 m_shakeMatrix; // +0x50
};
