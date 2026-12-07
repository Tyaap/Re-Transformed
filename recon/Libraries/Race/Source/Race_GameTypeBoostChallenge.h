#pragma once
#include "BoostChallengeRecord.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeTrackBase.h"

class ExcelData;
class RacePosition;
class SlXMLAttribute;
namespace HUD { class Minimap_Item; }
namespace SlSimdMath { class SlVector4; }

class Race_GameTypeBoostChallenge : public Race_GameTypeTrackBase
{
public:
    virtual ~Race_GameTypeBoostChallenge(); // 0x007A7FA0
    virtual void Init() override; // 0x007A8620
    virtual void LoadedInit() { Race_GameTypeTrackBase::LoadedInit(); } // 0x0077AE30
    virtual int GetWTCriteria(int) override; // 0x007A7F20
    virtual void Reset() override; // 0x007A8630
    virtual void StartSetupLoad() override; // 0x007A7FE0
    virtual void SetupLoadInit() override; // 0x007A80F0
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x007A7820
    virtual void UpdateGameOverCheck() override; // 0x007A7700
    virtual int EnableGameNodes(unsigned int) override; // 0x007A71A0
    virtual void RaceEventInterface(int, int, int, void*) override; // 0x007A71D0
    virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x007A85A0
    virtual void GetFinishedReason(unsigned int, unsigned int&) override; // 0x007686C0
    virtual unsigned int UpdateMiniMapIcons(HUD::Minimap_Item*, unsigned int, unsigned int) override; // 0x007A7110
    virtual unsigned int Succeeded(int) override; // 0x007A76A0
    virtual void DoModeTutorial() override; // 0x007A7810
    virtual void ModeUpdate(float) override; // 0x007A8AA0

    Race_GameTypeBoostChallenge();  // 0x007A8A40
    void HideRoundTimer();  // in line in Completed / ResetState, no copy

    void PopulateSetup(ExcelData*, const char*, unsigned int);  // 0x007A6EB0
    static void SerialiseModeXmlData(SlXMLAttribute*, unsigned int);  // 0x007A6FF0
    void ResetRacers();  // 0x007A7040
    void GiftBoost(unsigned int);  // 0x007A7260
    void UpdateLaps();  // 0x007A72B0
    void ShowRoundTimer(int);  // 0x007A7430
    void ShowLapTimer(int);  // 0x007A74B0
    void HideLapTimer();  // 0x007A7530 [file-fp]
    void UpdateLapTimer();  // 0x007A75A0
    void Completed(int);  // 0x007A77C0
    void ResetScores();  // 0x007A79B0
    void EliminatePlayer(unsigned int);  // 0x007A7A10 [fp-callees]
    void RacerFinished(unsigned int);  // 0x007A7A70 [scored]
    void UpdateTime();  // 0x007A7AF0
    void UpdateRoundTimer();  // 0x007A7D70
    void ResetState();  // 0x007A82A0
    void PassTimeGate(unsigned int, unsigned int);  // 0x007A8320
    void SetupMapMarkers();  // 0x007A8640
    void SetGhostMode(unsigned int);  // 0x007A8800
    // Race_GameTypeBoostChallenge();  // 0x007A8A40

    char m_setUp; // +0x120
    BoostChallengeRecord m_records[12]; // +0x124
    char m_unknown424[0x4];
    char m_nodesEnabled; // +0x428
    unsigned int m_unknown42C; // +0x42C
    unsigned int m_unknown430; // +0x430
    char m_unknown434; // +0x434
    unsigned int m_succeeded; // +0x438
    SlSimdMath::SlVector4 m_gatePositions[8]; // +0x440
    unsigned int m_markerCount; // +0x4C0
    unsigned int m_aliveMarker; // +0x4C4
    char m_unknown4C8[0x8]; // up to the class size 0x4D0 (RaceHandler::PreLoadCreateGameWorld allocates 0x4D0)
};

int __cdecl ChallengePositionCompare(const void* left, const void* right);  // 0x0078B7C0
