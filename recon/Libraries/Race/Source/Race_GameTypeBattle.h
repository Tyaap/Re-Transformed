#pragma once
#include "Libraries/Race/Source/RacingGame/Race_GameTypeArenaBase.h"

class ExcelData;
class Finisher;
class RacePosition;
class Racer;

class Race_GameTypeBattle : public Race_GameTypeArenaBase
{
public:
    virtual ~Race_GameTypeBattle(); // 0x007A40E0
    virtual void Init() override; // 0x0078FAD0
    virtual void LoadedInit() override; // 0x0077AE30
    virtual void OnNetMessage_Respot(Racer*) override; // 0x007A3EF0
    virtual void Reset() override; // 0x007A4120
    virtual void StartSetupLoad() override; // 0x007A4F70
    virtual void SetupLoadInit() override; // 0x007A50F0
    virtual void OnCustomForceFinish() override; // 0x007A5430
    virtual int OverridePositionsAsSecondary() const { return 1; } // 0x0052CCC0
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x007A4270
    virtual void UpdateGameOverCheck() override; // 0x007A4690
    virtual void RaceEventInterface(int, int, int, void*) override; // 0x007A65D0
    virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x007A55F0
    virtual int GetInterestedInVehicularCollision() override; // 0x007A3F40
    virtual void ProcessVehicleTovehicleCollision(Racer*, Racer*) override; // 0x007A3F70
    virtual void SortFinalPositions(Finisher*, int) override; // 0x007A3EC0
    virtual void DoModeTutorial() override; // 0x007A3F90
    virtual void ModeUpdate(float) override; // 0x007A5470
    virtual void UpdateLastManStanding(float); // 0x007A4840

    void PopulateSetup(ExcelData*, const char*, unsigned int);  // 0x007A3FB0
    void UpdateFinishers();  // 0x007A4560
    void CompletedDelay();  // 0x007A4B80 [fp-callees]
    void Completed();  // 0x007A4CB0 [fp-callees]
    void UpdateHUD(unsigned int);  // 0x007A4DF0
    void ResetRacers();  // 0x007A52B0
    Race_GameTypeBattle();  // 0x007A6560

    float m_scores[10]; // +0x120
    float m_timeLeft; // +0x148
    float m_timer; // +0x14C
    int m_lastRacerWithLives; // +0x150
    int m_shown; // +0x154
    int m_useLaps; // +0x158
    int m_racersReset; // +0x15C
    float m_completeDelay; // +0x160
    int m_gameOver; // +0x164
    int m_finishers[10]; // +0x168
    unsigned int m_numFinishers; // +0x190
};
