#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SeCore/Common/SePtr.h"

class GameEffectParticleSystem;
class Race_GameTypeKnockout;
class SeInstanceTransformNode;
namespace SlSimdMath { class SlVector4; }

class BackMarkerChaser
{
public:
    BackMarkerChaser();
    void StopEffects(float);
    void StartEffects();
    void UpdateRacerChaseOffset(float);  // 0x00796020
    void MoveToTarget(SlSimdMath::SlVector4&, float, float);  // 0x007960D0
    void UpdateExecuting(float);  // 0x007965A0 [fp-callees]
    SlSimdMath::SlVector4 GetWorldChaseOffset();  // 0x00796630 [fp-callees]
    void ResetChaserPosition(unsigned int);  // 0x007966A0 [scored]
    // StopEffects(float);  // 0x00796BA0
    void Init();  // 0x007975E0
    void MoveEffects();  // 0x00797660 [scored]
    void UpdateWaiting(float);  // 0x00797B70 [scored]
    // StartEffects();  // 0x00797F30
    void UpdateState(int, float);  // 0x00798110

    int m_state; // +0x0
    float m_phaseA; // +0x4
    float m_phaseB; // +0x8
    float m_executeTime; // +0xC
    int m_racer; // +0x10
    int m_target; // +0x14
    SlSimdMath::SlVector4 m_vectorA; // +0x20
    SlSimdMath::SlVector4 m_vectorB; // +0x30
    Race_GameTypeKnockout * m_pOwner; // +0x40
    char m_unknown44[0x8];
    int m_chaseState; // +0x4C
    GameEffectParticleSystem * m_pEffect; // +0x50
    SePtr<SeInstanceTransformNode > m_pIcon; // +0x54
};

#include "Libraries/Race/Source/RacingGame/Race_GameTypeTrackBase.h"

class ExcelData;
class RacePosition;
class Racer;
class SeNodeBase;
class SlXMLAttribute;
namespace HUD { class Minimap_Item; }

// Guessed: the names (behaviour). The knockout mode, in m_modeState (names kept from the old file-local consts).
enum KnockoutModeState
{
    KnockoutModeState_Start = 0,
    KnockoutModeState_Warmup = 1,
    KnockoutModeState_Rounds = 2,
};

class Race_GameTypeKnockout : public Race_GameTypeTrackBase
{
public:
    virtual ~Race_GameTypeKnockout(); // 0x00797CD0
    virtual void Init() override; // 0x00798350
    virtual void LoadedInit() override; // 0x0077AE30
    virtual void Reset() override; // 0x007983A0
    virtual void StartSetupLoad() override; // 0x00796770
    virtual void SetupLoadInit() override; // 0x007981A0
    virtual void DeloadResources() override; // 0x00797250
    virtual void OnPostIntegrate(float) override; // 0x007983B0
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x00796360
    virtual void UpdateGameOverCheck() override; // 0x00795E60
    virtual int EnableGameNodes(unsigned int) override; // 0x00768710
    virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x00797ED0
    virtual void ProcessVehicleTovehicleCollision(Racer*, Racer*) override; // 0x00796430
    virtual float GetVehicleClassMul(Racer*, float) override; // 0x00795F40
    virtual unsigned int UpdateMiniMapIcons(HUD::Minimap_Item*, unsigned int, unsigned int) override; // 0x00795B30
    virtual unsigned int Succeeded(int) override; // 0x007958E0
    virtual void ModeUpdate(float) override; // 0x00797130

    Race_GameTypeKnockout();
    bool IsEliminated(unsigned int);
    unsigned int GetEliminatedRound(unsigned int);
    void HideMarkerIcon();
    static int m_BackMarkerTarget;  // 0x00B8A79C

    static void SerialiseModeXmlSheet(SlXMLAttribute*, unsigned int);  // 0x007953F0
    static void SerialiseModeXmlData(SlXMLAttribute*, unsigned int);  // 0x007954A0
    void PopulateSetup(ExcelData*, const char*, unsigned int);  // 0x007954E0
    float GetRoundTimeRemaining();  // 0x00795900
    int GetBackMarkerId();  // 0x00795930
    int CountActiveHumans();  // 0x00795990
    void SendMessage_ResetTimer(unsigned int);  // 0x00795A10
    int GetLeadingLacer();  // 0x00795A40 [file-fp]
    void UpdateLaps();  // 0x00795A90 [scored]
    void ShowRoundTimer();  // 0x00795CA0 [file-fp]
    void HideRoundTimer();  // 0x00795D20 [file-fp]
    void UpdateRoundTimer();  // 0x00795D80
    int GetBackMarkerRacer();  // 0x00795ED0 [file-fp]
    void SortCurrentPositions(RacePosition*);  // 0x007961B0
    void SetSucceeded();  // 0x00796380 [scored]
    void ResetTimer(unsigned int);  // 0x007964D0
    int GetNextVictimId();  // 0x00796820
    void UpdateRace(float);  // 0x00796950
    void ResetGhostEffects();  // 0x00796C20
    void Completed(int);  // 0x00796DB0
    void RemoveBackMarker(unsigned int);  // 0x00796E20 [scored]
    void EliminateBackMarker(unsigned int);  // 0x00796F40
    void UpdateWarmup(float);  // 0x007970B0
    void ShowMarkerIcon(unsigned int);  // 0x00797280
    // ~Race_GameTypeKnockout();  // 0x00797C30
    // Race_GameTypeKnockout();  // 0x00797D10
    void ResetState();  // 0x00797D90 [callgraph2]

    float m_roundStartTime; // +0x120
    int m_round; // +0x124
    int m_eliminated[12]; // +0x128
    int m_lastBackMarker; // +0x158
    float m_chaseDelay; // +0x15C
    char m_unknown160[0x4];
    unsigned int m_succeeded; // +0x164
    KnockoutModeState m_modeState; // +0x168
    BackMarkerChaser m_chaser; // +0x170
    float m_roundDelay; // +0x1D0
    int m_roundAIProfile; // +0x1D4
    float m_chaseHeading; // +0x1D8
    SePtr<SeNodeBase > m_pWarmupNode; // +0x1DC
    char m_unknown1E4[0xC]; // up to the class size 0x1F0 (RaceHandler::PreLoadCreateGameWorld allocates 0x1F0)
};
