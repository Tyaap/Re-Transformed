#pragma once
#include "GameEffectParticleSystem.h"

class SeInstanceTransformNode;

class GameEffectBoatWaterDriftSpray : public GameEffectParticleSystem
{
public:
    virtual ~GameEffectBoatWaterDriftSpray(); // 0x008D1C80
    virtual int Update(float) override; // 0x008D10E0
    virtual void Destroy() override; // 0x008D1C50
    virtual void Start(float) override; // 0x008D1D60
    virtual void Stop() override; // 0x008D1D90

    void SetAnchor(int index, SeInstanceTransformNode *node);

    void ResetHistory();  // 0x008D1030
    GameEffectBoatWaterDriftSpray();  // 0x008D1070

    SeInstanceTransformNode * m_pAnchors[2]; // +0xE0
    float m_history[4]; // +0xE8
    unsigned int m_side; // +0xF8
    unsigned int m_boostMask; // +0xFC
};
