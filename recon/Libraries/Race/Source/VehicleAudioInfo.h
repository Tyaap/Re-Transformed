#pragma once

class Column;

class VehicleAudioInfo
{
public:
    void Populate(Column*);  // 0x006D99A0

    unsigned int m_nameHash; // +0x0
    const char * m_pEventNames[78]; // +0x4
    const char * m_pRtpcNames[42]; // +0x13C
    const char * m_pEngineConfig; // +0x1E4
    const char * m_pCarSoundBank; // +0x1E8
    const char * m_pPlaneSoundBank; // +0x1EC
    const char * m_pBoatSoundBank; // +0x1F0
    const char * m_pCarSoundBankAI; // +0x1F4
    const char * m_pPlaneSoundBankAI; // +0x1F8
    const char * m_pBoatSoundBankAI; // +0x1FC
    const char * m_pTransformBank; // +0x200
    const char * m_pMusic; // +0x204
    unsigned int m_musicId; // +0x208
};
