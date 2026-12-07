#pragma once
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "Libraries/Race/Source/DisplayListNode.h"
#include "SeCore/Common/SePtrBase.h"
#include "Libraries/Race/Source/RacingGame/eDriveMode.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeTrackBase.h"

class CSizedStringGen;
class ExcelData;
class RacePosition;
class Racer;
class SlXMLAttribute;
namespace HUD { class Minimap_Item; }

class Race_GameTypeVersus : public Race_GameTypeTrackBase
{
public:
    virtual ~Race_GameTypeVersus(); // 0x0076C2A0
    virtual void Init() override; // 0x0076AAC0
    virtual void LoadedInit() override; // 0x0077AE30
    virtual int GetWTCriteria(int) override; // 0x0076A0D0
    virtual void Reset() override; // 0x0076ABD0
    virtual void StartSetupLoad() override; // 0x0076A790
    virtual void SetupLoadInit() override; // 0x0076A910
    virtual void ShowHUD() override; // 0x00768DB0
    virtual void HideHUD() override; // 0x00768D80
    virtual void OnPostResetEverything() override; // 0x0076A780
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x0076ABE0
    virtual void UpdateGameOverCheck() override; // 0x00769590
    virtual int EnableGameNodes(unsigned int) override; // 0x00768710
    virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x0076AE70
    virtual int DisablePositionLaps() { return 1; } // 0x0052CCC0
    virtual int GetAIOpponentIndex(int) override; // 0x00768700
    virtual bool SetAIControl(Racer*, ::eDriveMode, bool) override; // 0x00769880
    virtual float GetVehicleClassMul(Racer*, float) override; // 0x007697D0
    virtual void GetFinishedReason(unsigned int, unsigned int&) override; // 0x007686C0
    virtual int IsRacerImmuneInGamMode(unsigned int, unsigned int) override; // 0x0076A100
    virtual unsigned int UpdateMiniMapIcons(HUD::Minimap_Item*, unsigned int, unsigned int) override; // 0x007692C0
    virtual int GetJumboMapVisibleRacers() override; // 0x00769360
    virtual int GetJumboMapNumRacers() override; // 0x0045FC10
    virtual unsigned int Succeeded(int) override; // 0x00768730
    virtual void ModeUpdate(float) override; // 0x0076C920

    void StartFirstRound();

    static void SerialiseModeXmlData(SlXMLAttribute*, unsigned int);  // 0x00768240 [fp-callees]
    void PopulateSetup(ExcelData*, const char*, unsigned int);  // 0x00768270
    void StartRoundInterval();  // 0x00768790 [fp-callees]
    void EndRoundInterval();  // 0x00768880 [fp-callees]
    static void StartGoAnim();  // 0x007689C0 [fp-callees]
    void StartWinnerAnim(unsigned int);  // 0x00768AA0 [fp-callees]
    void KillWinnerAnim();  // 0x00768B60
    void ShowSplitLetterBox();  // 0x00768D10 [fp-callees]
    void ShowRoundTimer();  // 0x00768DE0
    void HideRoundTimer(int);  // 0x00768E70
    void StartAnounceRoundAnim(unsigned int, const int*);  // 0x00768F10
    void StopAnounceRoundAnim();  // 0x007691D0 [fp-callees]
    void AnnounceRound();  // 0x00769220
    void ShowRoundCount();  // 0x007693F0
    void HideRoundCount(int);  // 0x00769470 [file-fp]
    void UpdateRoundCount();  // 0x007694F0 [file-fp]
    int GetLeadingLacer();  // 0x00769610
    SlSimdMath::SlMatrix4 GetRoundStartPos(unsigned int, float, float);  // 0x00769680
    void InitVersusRacers();  // 0x007698E0 [scored]
    void EnableVersusRacerVisible(unsigned int);  // 0x00769B60
    void SetupRound(unsigned int);  // 0x00769CA0
    void SetIntroCamera();  // 0x00769D30 [fp-callees]
    void ResetIntroCamera();  // 0x00769E30
    void EliminateRacer(unsigned int);  // 0x00769F40 [fp-callees]
    void SetWinner(unsigned int);  // 0x00769FD0 [file-fp]
    void StartNextRound(unsigned int);  // 0x0076A020 [fp-callees]
    void ResetState();  // 0x0076A180 [callgraph2]
    void Completed(int);  // 0x0076A3B0 [fp-callees]
    void UpdateWaitShowRacer(float);  // 0x0076A400
    void UpdateWaitRevealRacer(float);  // 0x0076A450
    void UpdateWaitSetupRound(float);  // 0x0076A4A0
    void UpdateWaitWarp(float);  // 0x0076A4E0 [callers2]
    void UpdateStart(float);  // 0x0076A560
    void StopWinnerAnim(float);  // 0x0076A5D0
    float GetCurrentTrackDist(Racer*);  // 0x0076A660
    float GetNormalisedTrackDist(Racer*, float);  // 0x0076A700
    void UpdateRoundTimer();  // 0x0076AEF0 [callers2]
    unsigned char EliminateLastRacer();  // 0x0076B290
    bool TriggerNextRound();  // 0x0076B4A0 [fp-callees]
    void UpdateRacing(float);  // 0x0076B620
    void ResetHumanTrackPositions();  // 0x0076B900
    Race_GameTypeVersus();  // 0x0076BFD0
    // ~Race_GameTypeVersus();  // 0x0076C0C0
    eDriveMode HandlePreRoundEvents(unsigned int, unsigned int, float);  // 0x0076C2E0
    void EnableVersusRacer(unsigned int);  // 0x0076C6D0 [scored]
    void UpdateAnounceRound(float);  // 0x0076C8C0 [callers2]

    SePtr<HUD::DisplayListNode > m_pDisplayList; // +0x120
    float m_stateTimer; // +0x128
    float m_winnerAnimTimer; // +0x12C
    float m_roundStart; // +0x130
    unsigned int m_round; // +0x134
    unsigned int m_leader; // +0x138
    int m_state; // +0x13C
    unsigned int m_roundRacers[10]; // +0x140
    unsigned int m_numVersusRacers; // +0x168
    int m_racersInitialised; // +0x16C
    unsigned int m_roundWinner; // +0x170
    float m_racerTimers[10]; // +0x174
    unsigned int m_unknown19C; // +0x19C
    unsigned int m_unknown1A0; // +0x1A0
    int m_eliminatedRound[10]; // +0x1A4
    float m_behindTimers[10]; // +0x1CC
    unsigned int m_wins[10]; // +0x1F4
    int m_trackCurrent; // +0x21C
    unsigned int m_roundNumberAI; // +0x220
    unsigned int m_roundAIProfile; // +0x224
    float m_leadTimerDuration; // +0x228
    float m_dualTimerDuration; // +0x22C
    CSizedStringGen * m_pText; // +0x230
    char m_overlayCreated; // +0x234
    unsigned char m_roundResults[5]; // +0x235
    char m_unknown23A[0x5];
    char m_unknown23F; // +0x23F
    char m_unknown240; // +0x240
    int m_allRoundsOvertaken; // +0x244
    int m_finished; // +0x248
    int m_overtakeScored; // +0x24C
    unsigned int m_lastWinner; // +0x250
    char m_unknown254[0x4];
    unsigned int m_roundAnnounced; // +0x258
    float m_lastTimeRemaining; // +0x25C
    int m_roundInterval; // +0x260
    int m_tutorialShown; // +0x264
    int m_countdownGone; // +0x268
    int m_cloneSet; // +0x26C
    SePtr<SeNodeBase > m_nodeRef; // +0x270
};
