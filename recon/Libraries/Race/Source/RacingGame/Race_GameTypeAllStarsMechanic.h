#pragma once
#include "AllStarMechanicTypes.h"
#include "AllStarMechanics_WaveObject.h"
#include "ASMMechanic.h"
#include "AllStarMechanics_WaveSpawner.h"
#include "PanzaModeTypes.h"
#include "Race_GameTypeTrackBase.h"

class AllStarMechanics_WaveSpawner;
class RacePosition;
class SeDefinitionNode;
namespace SlSimdMath { class SlVector4; }

class Race_GameTypeAllStarsMechanic : public Race_GameTypeTrackBase
{
public:
    virtual ~Race_GameTypeAllStarsMechanic(); // 0x007AEBF0
    virtual void Init() override; // 0x007AB8F0
    virtual void LoadedInit() override; // 0x0077AE30
    virtual void Reset() override; // 0x007ACAF0
    virtual void StartSetupLoad() override; // 0x007AC590
    virtual void SetupLoadInit() override; // 0x007AC6A0
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x007A2F70
    virtual int EnableGameNodes(unsigned int) override; // 0x007AB920
    virtual void RaceEventInterface(int, int, int, void*) override; // 0x007AD3A0
    virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x007ADC70
    virtual void ModeUpdate(float) override; // 0x007AED80

    SeDefinitionNode * GetEntityDefinitionForType(const char *);
    void SetupTrackTargetsByFolder(const char *);
    void UpdateControls();
    int FindFreeObject();
    int FindInactiveObject(unsigned int type);  // no PC copy: inlined into FightGrunt / FightGhost
    void InitBullets();
    void InitGrunts();
    void InitGhosts();
    void DebugDrawScores();
    void AddPopupScore(SlSimdMath::SlVector4&, unsigned int);
    void UpdatePopupScores(float);
    Race_GameTypeAllStarsMechanic();
    int GetClass();  // no PC copy: inlined into ModeUpdate
    void SetupTrackObjects();  // no PC copy: inlined into ModeUpdate (matched symbol)

    void ClearCounters();  // 0x007ABAB0
    // FindFreeObject();  // 0x007ABBB0
    void ClearFaults(int);  // 0x007ABE80
    // Race_GameTypeAllStarsMechanic();  // 0x007AC9D0
    int GetProbableRacer();  // 0x007ACC00
    int GetProbableFault(int);  // 0x007ACC80 [file-fp]
    void DamageRacer(int, unsigned int);  // 0x007ACD00
    // ~Race_GameTypeAllStarsMechanic();  // 0x007AD2F0
    void WaveObjectHitByWeapon(int, int);  // 0x007AD510
    void RacerHitCollision(int, int);  // 0x007AD5C0 [fp-callees]
    // DebugDrawScores();  // 0x007AD620
    // UpdateControls();  // 0x007ADA10
    // GetEntityDefinitionForType(const char*);  // 0x007ADCD0
    // SetupTrackTargetsByFolder(const char*);  // 0x007ADD80
    // InitBullets();  // 0x007AE020
    // InitGrunts();  // 0x007AE250
    // InitGhosts();  // 0x007AE470
    void TriggerObjectUpdate(float);  // 0x007AEC30

    PopupScore m_popups[64]; // +0x120
    AllStarMechanics_WaveSpawner m_spawner; // +0x920
    AllStarMechanics_WaveObject m_waves[100]; // +0x980
    unsigned char m_ready; // +0x235C0
    unsigned char m_wavesCreated; // +0x235C1
    unsigned int m_counters[8][5]; // +0x235C4
    char m_unknown23664[0x4];
    ASMMechanic m_faults; // +0x23668
    unsigned int m_unknown236C4; // +0x236C4
    int m_stageIndex; // +0x236C8  Guessed: the name.
    AllStarMechanicEvent m_events[4]; // +0x236CC
    AllStarMechanicStage m_settings; // +0x2387C
    int m_totalBreaks; // +0x23894
    float m_time; // +0x23898
};
