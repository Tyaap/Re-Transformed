#pragma once
#include "Libraries/Race/Source/ServiceBase.h"

class Racer;

class RacerModService : public ServiceBase
{
public:
    virtual ~RacerModService(); // 0x008B5190
    virtual void InitialiseService(); // 0x008B4E80
    virtual void SetServiceObject(void* value) { m_pRacer = static_cast<Racer *>(value); } // 0x00609E60
    virtual void UpdateService(float); // 0x008B4EA0

    RacerModService();  // 0x008B5150 [file-fp]

    char * m_pModTable; // +0x14
    Racer * m_pRacer; // +0x18
    int m_started; // +0x1C
    int m_shown; // +0x20
    char m_unknown24[0x8];
    float m_timer; // +0x2C
    int m_currentMod; // +0x30
    int m_hudHidden; // +0x34
    int m_pendingMod; // +0x38
    char m_unknown3C[0x4]; // up to the class size 0x40
};
