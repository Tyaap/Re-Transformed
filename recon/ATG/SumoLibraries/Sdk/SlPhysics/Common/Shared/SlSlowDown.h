#pragma once

class SlBody;
namespace SlSimdMath { class SlVector4; }

class SlowDown /* public  */
{
public:
    virtual ~SlowDown(); // 0x004D9210

    explicit SlowDown(SlBody *body) : m_pBody(body), m_surfaceTopSpeed(0.0f), m_surfaceDecel(0.0f) {}

    void Reset();  // 0x004C2A40
    void StartSlowdown(float, float, float);  // 0x004C2A60
    void CalcAndApplyForces(float, const SlSimdMath::SlVector4&);  // 0x004C2A80

    SlBody * m_pBody; // +0x4
    float m_duration; // +0x8
    float m_decelRate; // +0xC
    float m_minSpeed; // +0x10
    int m_surfaceActive; // +0x14
    float m_surfaceTopSpeed; // +0x18
    float m_surfaceDecel; // +0x1C
};
