#pragma once
#include "ServiceBase.h"

class Racer;

class DriftBoostService : public ServiceBase
{
public:
    virtual ~DriftBoostService(); // 0x007C4FB0
    virtual void InitialiseService(); // 0x007C4FF0
    virtual void SetServiceObject(void*); // 0x00609E50
    virtual void UpdateService(float); // 0x007C5160

    void Reset();  // 0x007C4F60
    DriftBoostService();  // 0x007C4F80
    float GetRequiredDriftTime(float);  // 0x007C5020 [const]

    Racer * m_pRacer; // +0x14
    int m_driftState; // +0x18
    float m_driftTime; // +0x1C
    float m_chainTimer; // +0x20
    float m_cooldown; // +0x24
    int m_boostCount; // +0x28
    int m_drifting; // +0x2C
    int m_driftStartPosition; // +0x30
    int m_sonicDriftCriteria; // +0x34
    char m_unknown38[0x4];
    int m_sonicDriftAwarded; // +0x3C
    int m_tornadoAwarded; // +0x40
};
