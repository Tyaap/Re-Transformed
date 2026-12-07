#pragma once
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeTrackBase.h"

class SeInstanceTransformNode;
class TriggerPhantomInstanceNode;

// Base class given by hand (docs/Overrides.csv).
class Barrier_Gate : public PoolObjectEntry
{
public:
    // ~Barrier_Gate();  // 0x00782870
    Barrier_Gate();  // 0x007AAD00 [file-fp]
    int AddCollisionNode(SeInstanceTransformNode*, unsigned int, unsigned int, unsigned int, int);  // 0x007AAD80
    void SetObjectMatrix(SlSimdMath::SlMatrix4&);  // 0x008963D0 [file-fp]

    SePtr<SeInstanceTransformNode> m_pNode; // +0x230
    SePtr<TriggerPhantomInstanceNode> m_pCollisionNode; // +0x238
    SlSimdMath::SlMatrix4 m_matrix; // +0x240
    unsigned char m_hasNode; // +0x280
    unsigned char m_inUse; // +0x281
    char m_pad282[0x2];
    char m_unknown284[0x4];
    int m_instanceId; // +0x288
    float m_spawnTime; // +0x28C
    float m_life; // +0x290
    int m_hits; // +0x294
};

#include "BarrierScore.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuickRand32.h"

class RacePosition;
class SlXMLAttribute;
namespace SlSimdMath { class SlVector4; }

class Race_GameTypeBarriers : public Race_GameTypeTrackBase
{
public:
    virtual ~Race_GameTypeBarriers(); // 0x007AB6A0
    virtual void Init() override; // 0x007AA0C0
    virtual void LoadedInit() override; // 0x007AAFD0
    virtual void Reset() override; // 0x007AAFE0
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x007A9BA0
    virtual void UpdateGameOverCheck() override; // 0x007A9FD0
    virtual int EnableGameNodes(unsigned int) override; // 0x007A9D70
    virtual void RaceEventInterface(int, int, int, void*) override; // 0x007AA050
    virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x007AAC70
    virtual void ModeUpdate(float) override; // 0x007AB890

    int FindObjectbyInstanceId(int instanceId);
    void TriggerCollision(int racer, int value);

    static void SerialiseModeXmlSheet(SlXMLAttribute*, unsigned int);  // 0x007A9C00
    static void SerialiseModeXmlData(SlXMLAttribute*, unsigned int);  // 0x007A9D30
    void CheckBarrierHitByWeapon(TriggerPhantomInstanceNode*);  // 0x007A9DA0 [file-fp]
    void ResetScores();  // 0x007A9E10
    void Adjustdifficulty();  // 0x007A9F10
    void * AllocBarrier();  // 0x007A9F90
    bool CreateBarrierObjects();  // 0x007AA310
    void ReleaseBarrier(int);  // 0x007AA500
    void BarrierCollision(int, int);  // 0x007AA710 [callers2]
    void BarrierCollisionWeapon(int, int);  // 0x007AA8B0 [scored]
    void AgeBarrier(unsigned int);  // 0x007AAA20 [file-fp]
    void SetupTrackGates();  // 0x007AAE40
    Race_GameTypeBarriers();  // 0x007AAF00 [fp-callees]
    void InstanceBarrier(SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&);  // 0x007AB080
    void SetupBarriers(SlSimdMath::SlVector4&, NavRacingLineLocation&);  // 0x007AB500
    void UpdateBarriers();  // 0x007AB6E0

    unsigned char m_gatesSetUp; // +0x120
    Barrier_Gate m_gates[200]; // +0x130
    BarrierScore m_scores[8]; // +0x20E30
    GameTypeRace_Trigger m_triggers[200]; // +0x20F10
    float m_elapsedTime; // +0x64210
    unsigned char m_nodesOn; // +0x64214
    float m_leaderTrackDist; // +0x64218
    char m_unknown6421C[0x4];
    PoolObjectEntry m_objects[200]; // +0x64220
    int m_counters; // +0x7F7A0
    int m_unknown7F7A4; // +0x7F7A4
    SlQuickRand32 m_random; // +0x7F7A8
};
