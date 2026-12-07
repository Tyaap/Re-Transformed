#pragma once

class Column;

class WTEventInfo
{
public:
    void Populate(Column*);  // 0x006D5830

    unsigned int m_nameHash; // +0x0
    int m_eventType; // +0x4
    int m_sumoToolRefHash; // +0x8
    const char * m_modeSetupSheet; // +0xC
    int m_location; // +0x10
    int m_laps; // +0x14
    bool m_mirrored; // +0x18
    int m_hDDescription; // +0x1C
    int m_hDGoal; // +0x20
    int m_dRCDescription; // +0x24
    int m_dRCGoal; // +0x28
    bool m_timeBased; // +0x2C
    int m_targetScoreC; // +0x30
    int m_targetScoreB; // +0x34
    int m_targetScoreA; // +0x38
    int m_targetScoreAS; // +0x3C
    const char * m_targetTimeC; // +0x40
    const char * m_targetTimeB; // +0x44
    const char * m_targetTimeA; // +0x48
    const char * m_targetTimeAS; // +0x4C
    int m_aIProfileClassC; // +0x50
    int m_aIProfileClassB; // +0x54
    int m_aIProfileClassA; // +0x58
    int m_aIProfileClassAllStar; // +0x5C
    int m_rollingStart; // +0x60
    const char * m_startVehicle; // +0x64
    bool m_unknown68; // +0x68
    const char * m_weaponAllocationSheet; // +0x6C
    bool m_allowSameWeaponTwiceInARow; // +0x70
    int m_maxAIOverride; // +0x74
    int m_maxPlayersOverride; // +0x78
};
