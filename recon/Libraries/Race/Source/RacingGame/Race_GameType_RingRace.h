#pragma once
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/RacingGame/RingRaceTypes.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeTrackBase.h"

class SeInstanceEntityNode;

void StartAnim(SePtr<SeInstanceEntityNode > entity);  // 0x0078A820

class ExcelData;
class NavRacingLineLocation;
class RacePosition;
namespace HUD { class Minimap_Item; }

class Race_GameTypeRingRace : public Race_GameTypeTrackBase
{
public:
    virtual ~Race_GameTypeRingRace(); // 0x00789F30
    virtual void Init() override; // 0x00788340
    virtual void LoadedInit() override; // 0x0078B5D0
    virtual void Reset() override; // 0x00789830
    virtual void StartSetupLoad() override; // 0x00788BA0
    virtual void SetupLoadInit() override; // 0x00788CB0
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x00788480
    virtual void UpdateGameOverCheck() override; // 0x007884E0
    virtual int EnableGameNodes(unsigned int) override; // 0x00768710
    virtual void RaceEventInterface(int, int, int, void*) override; // 0x00788490
    virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x007892C0
    virtual unsigned int UpdateMiniMapIcons(HUD::Minimap_Item*, unsigned int, unsigned int) override; // 0x007885D0
    virtual unsigned int Succeeded(int) override; // 0x00788570
    virtual void ModeUpdate(float) override; // 0x00789F70

    static RingRaceSetup m_Setup;  // 0x00B89CF8

    void PopulateSetup(ExcelData*, const char*, unsigned int);  // 0x00788220
    void ShowCheckPointCount(unsigned int);  // 0x00788360
    void UpdateCheckPointCount(unsigned int);  // 0x007883E0
    void RacerFinished(int);  // 0x00788840
    void RacerEliminated(int);  // 0x00788940 [file-fp]
    void AddRing(int, float, NavRacingLineLocation*);  // 0x00788990
    void RingTest(int);  // 0x00788E70
    void AddRingsBetween(int, int);  // 0x00789310
    Race_GameTypeRingRace();  // 0x00789410 [file-fp]
    // ~Race_GameTypeRingRace();  // 0x007894E0
    void RingScale(SePtr<SeInstanceEntityNode >, int, int);  // 0x007899A0 [file-fp]
    void ResetActual();  // 0x00789CA0
    void SetupRings();  // 0x0078AA50

    SePtr<SeInstanceEntityNode > m_ringNodes[20]; // +0x120
    SePtr<SeInstanceEntityNode > m_checkpointGates[4]; // +0x1C0
    SePtr<SeInstanceEntityNode > m_startLines[4]; // +0x1E0
    SePtr<SeInstanceEntityNode > m_finishGates[4]; // +0x200
    float m_ringBlend[4]; // +0x220
    int m_resetPending; // +0x230
    unsigned int m_succeeded; // +0x234
    int m_numRings; // +0x238
    int m_numCheckpoints; // +0x23C
    RingRaceRing * m_pRings; // +0x240
    int m_nextRing[4]; // +0x244
    int m_combo[4]; // +0x254
    int m_ringsPassed[4]; // +0x264
    float m_racerTimer[4]; // +0x274
    int m_checkpointsPassed[4]; // +0x284
    int m_checkpointCountShown; // +0x294
};
