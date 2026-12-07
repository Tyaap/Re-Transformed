#pragma once

class CarPhysics;

class CarNitro
{
public:
    CarNitro(CarPhysics &car) : m_pCar(&car) {}
    virtual ~CarNitro();
    // ~CarNitro();  // 0x004C2A30
    void CalcAndApplyForces(float);  // 0x004D9250

    CarPhysics * m_pCar; // +0x4
    float m_boostTime; // +0x8
};
