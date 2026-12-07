#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

class SlCameraComponentCommon;
class SlCameraComponentEulerDef;
class SlCameraSubject;
namespace SlSimdMath { class SlQuaternion; }
namespace SlSimdMath { class SlVector4; }

class SlCameraComponentEulerInstance
{
public:
    static void GetQuaternionfromEulers(SlSimdMath::SlQuaternion&, float, float, float);  // 0x004C71B0
    static void GetEulersFromQuaternion(const SlSimdMath::SlQuaternion&, float&, float&, float&);  // 0x004C7360 [callgraph2]
    void Update(float, const SlCameraSubject*, unsigned int, const SlCameraComponentEulerDef&, const SlSimdMath::SlVector4&);  // 0x004C74E0
    void UpdateFreeLook(const SlCameraComponentCommon&, SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x004C9240

    char m_unknown0[0x40];
    float m_rawHeading; // +0x40
    float m_rawBank; // +0x44
    float m_rawAttitude; // +0x48
    float m_angle; // +0x4C
    float m_heading; // +0x50
    float m_bank; // +0x54
    float m_attitude; // +0x58
    float m_lean; // +0x5C
    float m_speed; // +0x60
    SlSimdMath::SlVector4 m_target; // +0x70
    SlSimdMath::SlVector4 m_previousRotation; // +0x80
};
