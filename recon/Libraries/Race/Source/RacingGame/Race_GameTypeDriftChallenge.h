#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlColourf.h"
class SeGraphNode;
class SeInstanceEntityNode;
class TriggerPhantomInstanceNode;

class DriftChallengeZone
{
public:
    DriftChallengeZone();  // 0x0078D640
    ~DriftChallengeZone();  // 0x0078D6C0

    float m_splineLength; // +0x0
    unsigned int m_gateId; // +0x4
    int m_onWater; // +0x8
    int m_active; // +0xC
    SePtr<TriggerPhantomInstanceNode > m_gate; // +0x10
    SePtr<TriggerPhantomInstanceNode > m_missedGate; // +0x18
    char m_unknown20[0x40];
    unsigned int m_passedMask; // +0x60
    unsigned int m_colourMask; // +0x64
    SePtr<SeInstanceEntityNode > m_entity; // +0x68
    SePtr<SeGraphNode > m_graphA; // +0x70
    SePtr<SeGraphNode > m_graphB; // +0x78
    SePtr<SeGraphNode > m_graphC; // +0x80
    char m_unknown88[0x8]; // up to the class size 0x90
};

#include "DriftChallengeRacer.h"
#include "GameEffectParticleSystem.h"
#include "Race_GameTypeTrackBase.h"

class ExcelData;
class RacePosition;
class Racer;
class SeInstanceNode;
class SeInstanceSplineNode;
class SlXMLAttribute;

class Race_GameTypeDriftChallenge : public Race_GameTypeTrackBase
{
public:
    virtual ~Race_GameTypeDriftChallenge(); // 0x0078E300
    virtual void Init() override; // 0x0078D470
    virtual void LoadedInit() { Race_GameTypeTrackBase::LoadedInit(); } // 0x0077AE30
    virtual int GetWTCriteria(int) override; // 0x0078C700
    virtual void Reset() override; // 0x0078D4D0
    virtual void StartSetupLoad() override; // 0x0078D1B0
    virtual void SetupLoadInit() override; // 0x0078D260
    virtual void OnPostResetEverything() override; // 0x0078FA10
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x0078B880
    virtual void UpdateGameOverCheck() override; // 0x0078CD80
    virtual int EnableGameNodes(unsigned int) override; // 0x0078BA30
    virtual void RaceEventInterface(int, int, int, void*) override; // 0x0078D940
    virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x0078CCD0
    virtual float GetVehicleClassMul(Racer*, float) override; // 0x0078BF90
    virtual void GetFinishedReason(unsigned int, unsigned int&) override; // 0x007686C0
    virtual int GetEntityColour(SlColourf<0, 1, 2, 3>&, SePtr<SeInstanceEntityNode >, unsigned int) override; // 0x0078D830
    virtual unsigned int Succeeded(int) override; // 0x0078B760
    virtual void DoModeTutorial() override; // 0x0078D820
    virtual void ModeUpdate(float) override; // 0x0078FA20

    void SetGhostMode(unsigned int ghost);
    void HideDriftScore(unsigned int racer);  // in line at the PC sites (Completed, ResetRacers)
    void HideGateCounter(unsigned int racer);  // in line at the PC sites (Completed, ResetRacers)
    void HideTimer(unsigned int racer);  // in line at the PC sites (Completed, ResetRacers)
    void ResetState();  // in line at the PC sites (Init, Reset)
    float GetZoneWidthMax(unsigned int zone);

    static void SerialiseModeXmlSheet(SlXMLAttribute*, unsigned int);  // 0x0078B5E0 [scored]
    void PopulateSetup(ExcelData*, const char*, unsigned int);  // 0x0078B660
    static void SerialiseModeXmlData(SlXMLAttribute*, unsigned int);  // 0x0078B730 [fp-callees]
    void ShowGateCounter(unsigned int);  // 0x0078BA60
    void UpdateGateCounter(unsigned int);  // 0x0078BAB0
    void ShowTimer(unsigned int);  // 0x0078BBC0
    void UpdateTimer(unsigned int);  // 0x0078BC10
    void ShowDriftScore(unsigned int);  // 0x0078BE30 [file-fp]
    void FinishDriftScore(unsigned int);  // 0x0078BEA0 [file-fp]
    void UpdateDriftScore(unsigned int, float);  // 0x0078BF10
    void UpdateLaps();  // 0x0078C020
    void SendFinishPlayerMessage(unsigned int);  // 0x0078C100
    void RacerFinished(unsigned int);  // 0x0078C160
    float GetTimeBonus(unsigned int);  // 0x0078C1F0
    void Completed(int);  // 0x0078C250
    float GetSplineWidthAtDistance(float, float, float);  // 0x0078C3B0
    float GetZoneWidth(unsigned int);  // 0x0078C5F0
    void SetColourZone(unsigned int, unsigned int);  // 0x0078C640 [file-fp]
    void ResetScores();  // 0x0078C6A0
    void UpdateHud();  // 0x0078C790
    void SendEliminatePlayerMessage(unsigned int);  // 0x0078C820 [file-fp]
    void FailZoneGate(unsigned int, int);  // 0x0078C890
    void * PassZoneGate(unsigned int, int, bool);  // 0x0078CA70 [scored]
    void ReleaseSceneNodes();  // 0x0078CE50
    void HideZones();  // 0x0078D530
    // ~Race_GameTypeDriftChallenge();  // 0x0078D780
    bool CreateSplineFromDataBase(unsigned int, const char*, const char*, char*, unsigned int);  // 0x0078DA90
    float GetDistanceFromSpline(unsigned int, unsigned int, float&);  // 0x0078DB70
    int GetCurrentZone(Racer*);  // 0x0078DE70
    void UpdateCurrentZone(int, float);  // 0x0078E010
    Race_GameTypeDriftChallenge();  // 0x0078E210
    bool CreateSplinePhantom(SeInstanceSplineNode*, unsigned int);  // 0x0078E340
    SePtr<SeInstanceEntityNode> EnableRenerForDifficulty(SeInstanceSplineNode*, unsigned int);  // 0x0078EB00
    bool CreateSplinesFromPhantom(SeInstanceSplineNode*, char*);  // 0x0078ED90 [callers2]
    void SetupSplines(SePtr<SeInstanceNode >);  // 0x0078EEE0
    void SetupTrackByFolder(char*);  // 0x0078F020
    void SetupTrack();  // 0x0078F3E0
    void ResetZones();  // 0x0078F560
    void ResetRacers();  // 0x0078F7E0

    float m_closestSplinePoint[4]; // +0x120
    unsigned int m_numGates; // +0x130
    char m_unknown134[0xC];
    DriftChallengeZone m_zones[256]; // +0x140
    int m_passedGates[12][256]; // +0x9140
    GameEffectParticleSystem m_effects[12]; // +0xC140
    unsigned char m_nodesOn; // +0xCBC0
    char m_trackSetUp; // +0xCBC1
    char m_weaponsGiven; // +0xCBC2
    char m_padCBC3[0x1];
    char m_unknownCBC4[0xC];
    DriftChallengeRacer m_racers[12]; // +0xCBD0
    char m_unknownD050[0xC];
    unsigned int m_leaderLap; // +0xD05C
    unsigned char m_hudFlag; // +0xD060
    unsigned int m_succeeded; // +0xD064
    int m_unknownD068; // +0xD068
    float m_unknownD06C; // +0xD06C
    int m_resetRacers; // +0xD070
};
