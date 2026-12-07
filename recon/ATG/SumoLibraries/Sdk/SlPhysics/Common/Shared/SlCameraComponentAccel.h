#pragma once

class SlCameraSpring
{
public:
    SlCameraSpring() : m_stiffness(1.0f), m_damping(1.0f), m_maxSpeed(3.4028235e37f), m_maxOffset(3.4028235e37f), m_speed(0.0f), m_offset(0.0f) {}
    void Update(float, float);  // 0x004C6160
    void UpdateCritical(float);  // 0x004C9BB0

    float m_stiffness; // +0x0
    float m_damping; // +0x4
    float m_maxSpeed; // +0x8
    float m_maxOffset; // +0xC
    float m_speed; // +0x10
    float m_offset; // +0x14
};
