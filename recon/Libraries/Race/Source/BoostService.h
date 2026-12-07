#pragma once
#include "BoostRecord.h"
#include "BoostType.h"
#include "ServiceBase.h"

class Racer;

class BoostService : public ServiceBase
{
public:
    virtual ~BoostService(); // 0x007BFED0
    virtual void InitialiseService(); // 0x007BFB50
    virtual void SetServiceObject(void*); // 0x00609E50
    virtual void UpdateService(float); // 0x007C06B0

    void Reset();  // 0x007BFA10
    float GetBoostTimeRemaining() const;  // 0x007BFB60
    void ResetBoostOfType(BoostType);  // 0x007BFD00
    BoostService();  // 0x007BFEB0 [file-fp]
    void RequestBoost(BoostType, unsigned int, float, unsigned int, float);  // 0x007BFF10 [const]
    void UpdateBoostSetup();  // 0x007C00F0 [callgraph2]
    void PlayBoostEffects();  // 0x007C0540

    Racer * m_pRacer; // +0x14
    BoostRecord m_records[10]; // +0x18
    float m_soundTimer; // +0x108
    unsigned int m_boostLevel; // +0x10C
    float m_strength; // +0x110
    unsigned int m_boostFlags; // +0x114
    float m_boostTime; // +0x118
    int m_played; // +0x11C
};

class BoostSystemSetup;
extern BoostSystemSetup* g_pBoostSystemSetup;
