#pragma once
#include "TargetSmash_Target.h"
#include "TargetSmashDifficulty.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeArenaBase.h"

class RacePosition;
class SlXMLAttribute;

class Race_GameTypeItemCollect : public Race_GameTypeArenaBase
{
public:
    virtual ~Race_GameTypeItemCollect(); // 0x007A3D40
    virtual void Init() override; // 0x007A3600
    virtual void LoadedInit() { Race_GameTypeArenaBase::LoadedInit(); } // 0x0077AE30
    virtual void Reset() override; // 0x007A3480
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x007A2F70
    virtual void UpdateGameOverCheck() override; // 0x007A3120
    virtual int EnableGameNodes(unsigned int) override; // 0x007A3D80
    virtual void RaceEventInterface(int, int, int, void*) override; // 0x007A3320
    virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x007A37F0
    virtual void ModeUpdate(float) override; // 0x007A3380

    static TargetSmashDifficulty m_Setup[4];  // 0x00B8B2E8

    static void SerialiseModeXmlData(SlXMLAttribute*, unsigned int);  // 0x007A2E80
    void UpdateTargets();  // 0x007A30E0
    void Eliminated(int);  // 0x007A3190
    void SetGhostMode(unsigned int);  // 0x007A31E0
    void ReleaseSceneNodes();  // 0x007A33E0
    // ~Race_GameTypeItemCollect();  // 0x007A3560
    void TargetSmash(int, int);  // 0x007A36A0 [scored]
    void SpawnTargets(SePtr<SeGraphNode >);  // 0x007A3850
    Race_GameTypeItemCollect();  // 0x007A3CB0 [file-fp]

    SePtr<TriggerPhantomDefinitionNode > m_phantom; // +0x120
    int m_gameNodesEnabled; // +0x128
    unsigned int m_collectedCount; // +0x12C
    TargetSmash_Target m_targets[200]; // +0x130
    unsigned int m_numTargets; // +0x71B0
    TargetSmashDifficulty * m_pSetup; // +0x71B4
    int m_over; // +0x71B8
    unsigned int m_endMarker; // +0x71BC
};
