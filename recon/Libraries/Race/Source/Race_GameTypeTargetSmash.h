#pragma once
#include "TargetSmashDifficulty.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeArenaBase.h"

class ExcelData;
class RacePosition;
class SeInstanceNode;
class TargetSmash_Target;
class TriggerPhantomDefinitionNode;

class Race_GameTypeTargetSmash : public Race_GameTypeArenaBase
{
public:
    virtual ~Race_GameTypeTargetSmash(); // 0x0077F710
    virtual void Init() override; // 0x0077E8A0
    virtual void LoadedInit() override; // 0x0077AE30
    virtual void Reset() override; // 0x0077E070
    virtual void StartSetupLoad() override; // 0x0077E550
    virtual void SetupLoadInit() override; // 0x0077E600
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x007A2F70
    virtual int EnableGameNodes(unsigned int) override; // 0x0077E0F0
    virtual void RaceEventInterface(int, int, int, void*) override; // 0x0077E390
    virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x0077E4E0
    virtual void ModeUpdate(float) override; // 0x0077F5B0

    static TargetSmashSetup m_Setup;  // 0x00B89420
    void Eliminated(int);

    void PopulateSetup(ExcelData*, const char*, unsigned int);  // 0x0077DFC0
    void TargetRegenerate(int);  // 0x0077E120 [file-fp]
    void UpdateTargets();  // 0x0077E160
    void SetGhostMode(unsigned int);  // 0x0077E250
    void TargetSmash(int, int);  // 0x0077E400 [scored]
    Race_GameTypeTargetSmash();  // 0x0077E7C0 [file-fp]
    void ResetActual();  // 0x0077E980
    void CountTargets(SePtr<SeInstanceNode >);  // 0x0077EA60
    int SetupTrackTargetsByLap(SePtr<SeInstanceNode >, unsigned int);  // 0x0077EBA0
    void SetupTrackTargets();  // 0x0077F270
    void ReleaseSceneNodes();  // 0x0077F5F0

    SePtr<TriggerPhantomDefinitionNode > m_phantomDefinitions[6]; // +0x120
    int m_nodesOn; // +0x150
    int m_targetsSetUp; // +0x154
    int m_completed; // +0x158
    int m_resetPending; // +0x15C
    TargetSmash_Target * m_pTargets; // +0x160
    unsigned int m_numTargets; // +0x164
};
