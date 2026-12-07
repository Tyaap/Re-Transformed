#pragma once

class SlXMLAttribute;

class BoostLevelSetup
{
public:
    BoostLevelSetup();
    void Serialise(SlXMLAttribute*, const char*, unsigned int);  // 0x008B8EB0

    float m_duration; // +0x0
    float m_carTorque; // +0x4
    float m_carTopSpeedMul; // +0x8
    float m_carDrag; // +0xC
    float m_carGrip; // +0x10
    float m_boatDrag; // +0x14
    float m_boatPropForce; // +0x18
    float m_boatTopSpeedMul; // +0x1C
    float m_planeForce; // +0x20
    float m_planeTopSpeedMul; // +0x24
};
