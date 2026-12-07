#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

class CarPhysics;
namespace SlSimdMath { class SlVector4; }

class CarWeightTransfer
{
public:
    CarWeightTransfer(CarPhysics &car) : m_pCar(&car) {}
    virtual ~CarWeightTransfer() {}
    void Reset();
    void UpdateRestForces();
    void UpdateSuspensionForces();
    void UpdateCalculatedWeight(float);
    float CalcWeight(unsigned int, float, float, float, float, float);
    void UpdateSetup();  // 0x004D7490
    void CalcForces(float);  // 0x004D76D0
    // UpdateRestForces();  // 0x004D7880
    // UpdateSuspensionForces();  // 0x004D7970
    // UpdateCalculatedWeight(float);  // 0x004D7B60
    // CalcWeight(unsigned int, float, float, float, float, float);  // 0x004D7F60

    CarPhysics * m_pCar; // +0x10
    SlSimdMath::SlVector4 m_previousVelocityChange; // +0x20
    float m_smoothedWeights[4]; // +0x30
    unsigned int m_useRestWeights; // +0x40
    float m_restWeights[4]; // +0x44
    float m_maxWeight; // +0x54
    float m_wheelBase; // +0x58
    float m_inverseWheelBase; // +0x5C
    float m_track; // +0x60
    float m_axleDistance[2]; // +0x64
};
