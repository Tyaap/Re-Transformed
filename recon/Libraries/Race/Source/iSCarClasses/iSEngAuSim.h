#pragma once
#include "Libraries/Race/Source/iSEngAuSimConfig.h"

class iSEngAuSim
{
public:
    typedef ::iSEngAuSimConfig Config;
    void UpdateStartStop(unsigned int);  // 0x008CF8B0
    unsigned int GetCurveSegment(float) const;  // 0x008CF9A0
    void computeRpmRanges();  // 0x008CFA10
    void TriggerEvent(int, float, float, float, float);  // 0x008CFDE0
    float getRpm();  // 0x008CFE40
    iSEngAuSim(const ::iSEngAuSimConfig*);  // 0x008CFE60
    void UpdateBlat(unsigned int);  // 0x008CFF20
    void UpdateGearChange(unsigned int);  // 0x008D01F0
    static void UpdateGearChange_Case3();  // 0x008D071F
    void UpdateLoad(unsigned int);  // 0x008D0990
    float GetAcceleration(float, float, float, float) const;  // 0x008D0BB0
    float EvaluateCurve(float) const;  // 0x008D0C20
    float PositionToRpm(float) const;  // 0x008D0D40
    void Update(unsigned int, float, float, float);  // 0x008D0DC0

    const ::iSEngAuSimConfig * m_pConfig; // +0x0
    float m_fEnginePos; // +0x4
    float m_fCurveMin; // +0x8
    float m_fCurveMax; // +0xC
    float m_fRpm; // +0x10
    float m_fLastRpm; // +0x14
    float m_fThrottle; // +0x18
    float m_fRevDirection; // +0x1C
    float m_fRevDirectionTarget; // +0x20
    float m_fThrottleScale; // +0x24
    float m_fPitch; // +0x28
    float m_unknown2C; // +0x2C
    float m_fLoad; // +0x30
    unsigned char m_bStartRequested; // +0x34
    unsigned char m_bStopRequested; // +0x35
    unsigned char m_eventFlags[5]; // +0x36
    float m_eventValues[5][4]; // +0x3C
    int m_iStartSeq; // +0x8C
    int m_iStopSeq; // +0x90
    int m_iGearDownState; // +0x94
    int m_iGearUpState; // +0x98
    int m_iLoadState; // +0x9C
    int m_iBlatState; // +0xA0
    unsigned char m_bBlatActive; // +0xA4
    float m_fBlatTimer; // +0xA8
    float m_unknownAC; // +0xAC
    float m_fLastRevDirection; // +0xB0
    float m_fLastGear; // +0xB4
    float m_fGear; // +0xB8
    float m_fShiftFromRpm; // +0xBC
    float m_fShiftToRpm; // +0xC0
    float m_fShiftRpmRange; // +0xC4
    float m_fShiftRpm; // +0xC8
    float m_fShiftFromThrottle; // +0xCC
    float m_fShiftToThrottle; // +0xD0
    float m_fShiftThrottleRange; // +0xD4
    float m_fShiftThrottle; // +0xD8
    float m_fShiftTimer; // +0xDC
    float m_fBlatChance; // +0xE0
    float m_fSmoothedRpm; // +0xE4
};
