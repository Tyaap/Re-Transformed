#pragma once
#include "GameEffectParticleSystem.h"

class SeInstanceTransformNode;

class GameEffectBoatWaterJet : public GameEffectParticleSystem
{
public:
    virtual ~GameEffectBoatWaterJet(); // 0x008D2050
    virtual int Update(float) override; // 0x008D1DC0
    virtual void Destroy() override; // 0x008D1C50
    virtual void Start(float) override; // 0x008D1D60
    virtual void Stop() override; // 0x008D1D90

    void SetNode(int, SeInstanceTransformNode*);  // 0x008D1010
    GameEffectBoatWaterJet();  // 0x008D1D20

    SeInstanceTransformNode * m_pNodes[2]; // +0xE0
    unsigned int m_boostMask; // +0xE8
    float m_boostMinimum; // +0xEC
};
