#pragma once

class BoatNitroSetup;
class BoatPhysics;

class BoatNitro
{
public:
    explicit BoatNitro(BoatPhysics *boat) : m_pBoat(boat), m_amount(0.0f) {}
    void CalcForces(float);
    // CalcForces(float);  // 0x004D2610

    BoatPhysics * m_pBoat; // +0x0
    const BoatNitroSetup * m_pSetup; // +0x4
    float m_amount; // +0x8
    char m_unknownC[0x4]; // up to the class size 0x10
};
