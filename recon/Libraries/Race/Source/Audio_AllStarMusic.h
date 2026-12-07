#pragma once
#include "Libraries/Race/Source/Audio_DynamicSoundBank.h"

class RacerInfo;

class AllStarSoundBank
{
public:
    AllStarSoundBank();  // 0x0080FD40
    ~AllStarSoundBank();  // 0x0080FDC0

    DynamicSoundBank m_bank; // +0x0
    int m_loaded; // +0x2C
    RacerInfo * m_pRacerInfo; // +0x30
};

class Racer;

class AudioAllStarMusic
{
public:
    static int __stdcall CanPlay(Racer *);
    AudioAllStarMusic();
    ~AudioAllStarMusic() { Reset(); }
    void Reset();  // 0x0080FD60
    Racer * GetLeadingLocal();  // 0x0080FD70 [file-fp]
    // AudioAllStarMusic();  // 0x0080FEA0
    void RequestStop(Racer*);  // 0x0080FEC0
    // CanPlay(Racer*);  // 0x00810000 [scored]
    void RequestMusic(Racer*);  // 0x00810100
    void RequestStart(Racer*);  // 0x00810210 [scored]
    void Update();  // 0x008103C0 [scored]

    Racer * m_pMusicRacer; // +0x0
    int m_musicFlag; // +0x4
    float m_takeOverDistance; // +0x8
};

class AllStarSoundBanks
{
public:
    void Reset();  // 0x0080FDD0
    void Update();  // 0x0080FE00 [fp-callees]
    ~AllStarSoundBanks();  // 0x00810070
    AllStarSoundBanks();  // 0x008105A0

    int m_enabled; // +0x0
    AllStarSoundBank m_banks[10]; // +0x4
};
