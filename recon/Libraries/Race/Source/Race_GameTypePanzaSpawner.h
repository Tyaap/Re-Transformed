#pragma once
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"

class Race_GameTypePanza;
class SeNodeBase;

// Guessed: the names (behaviour). A Panza enemy wave spawner in m_state (names kept from the old file-local consts).
enum PanzaWaveState
{
    PanzaWaveState_Waiting = 0,
    PanzaWaveState_Spawning = 1,
    PanzaWaveState_Done = 2,
};

class Panza_WaveSpawner
{
public:
    ~Panza_WaveSpawner();  // 0x007A98F0
    void Reset();  // 0x0089AFD0
    void Activate();  // 0x0089AFF0
    void Init(Race_GameTypePanza*);  // 0x0089B000
    bool CreateFromDataBase(const char*, const char*, char*, unsigned int);  // 0x0089B080
    bool SpawnObject(unsigned int);  // 0x0089B3F0
    void Update(float);  // 0x0089B550
    Panza_WaveSpawner();  // 0x0089B840

    unsigned int m_enemyType; // +0x0
    SePtr<SeNodeBase > m_pNode; // +0x4
    unsigned int m_splineUid; // +0xC
    float m_interval; // +0x10
    int m_count; // +0x14
    SlSimdMath::SlMatrix4 m_matrix; // +0x20
    float m_startDelay; // +0x60
    unsigned int m_tagHash; // +0x64
    float m_speed; // +0x68
    int m_difficulty; // +0x6C
    unsigned int m_flags; // +0x70
    float m_lifeSpan; // +0x74
    char m_unknown78[0x8];
    float m_timer; // +0x80
    unsigned int m_spawned; // +0x84
    PanzaWaveState m_state; // +0x88
    Race_GameTypePanza * m_pMode; // +0x8C
};
