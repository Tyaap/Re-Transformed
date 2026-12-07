#pragma once
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/RacingGame/ArenaCollisionListener.h"

class Race_GameTypeBase;
class Racer;
class SeInstanceEntityNode;
class SeNodeBase;
namespace SlSimdMath { class SlVector4; }

class ArenaObject
{
public:
    // what a racer hitting the object sends (ResolveCollision). Guessed: the names.
    enum
    {
        kType_Collect = 0,
        kType_Pickup = 1,
        kType_CollectObject = 2
    };

    SePtr<SeNodeBase> GetNode() const;  // 0x0076FC50 inline (Libraries/Race/Source/RacingGame/ArenaObject.inl)
    // GetNode() const;  // 0x0076FC50
    void ResolveCollision(Racer*);  // 0x0088E560
    void OverridePhantomMatrix(SlSimdMath::SlMatrix4*);  // 0x0088E600
    void CreateCollisionInternal();  // 0x0088E6B0
    void Update();  // 0x0088E7A0
    void SetCollisionEnabled(unsigned int);  // 0x0088E850 [fp-callees]
    void CreateCollision(float);  // 0x0088EA60 [scored]
    void Destroy();  // 0x0088EED0
    ArenaObject();  // 0x0088EF20 [vtable-ref]
    ~ArenaObject();  // 0x0088EFC0
    void Create(Race_GameTypeBase*, SePtr<SeInstanceEntityNode >, SlSimdMath::SlVector4&, int, int, unsigned int);  // 0x0088F0B0

    Race_GameTypeBase * m_pMode; // +0x0
    SePtr<SeInstanceEntityNode > m_entity; // +0x4
    ArenaCollisionListener m_listener; // +0xC
    SlCollisionPhantom m_phantom; // +0x20
    int m_spawnA; // +0x180
    int m_spawnB; // +0x184
    int m_spawnC; // +0x188
    int m_type; // +0x18C
    int m_matrixOverridden; // +0x190
    unsigned int m_unknown194; // +0x194
    unsigned int m_transformBit; // +0x198
};

#include "GameEffectParticleSystem.h"
#include "Race_GameTypeArenaBase.h"
#include "HUDQueuedTextCallback.h"

class Finisher;
class NetMessage_RaceModeComplex;
class RacePosition;
class SlXMLAttribute;
namespace HUD { class Minimap_Item; }

// base HUD::HUDQueuedTextCallback at +0x120
// Guessed: the names (behaviour). The step of the chao in m_chaoState; the .cpp had two lists of it (consts Free / Dropped / Spawning / GameOver and an anonymous enum CountDown / Spawn / OnFloor / Dropping / GameOverDelay / Complete); no code stores or tests 0 or 1.
enum CaptureChaoState
{
    CaptureChaoState_CountDown = 2,  // the spawn delay runs
    CaptureChaoState_Spawn = 3,
    CaptureChaoState_OnFloor = 4,  // on the ground arena, not dropped by a racer
    CaptureChaoState_Dropping = 5,  // dropped by its carrier
    CaptureChaoState_Carried = 6,
    CaptureChaoState_Flying = 7,  // thrown
    CaptureChaoState_GameOverDelay = 8,  // the score limit was reached
    CaptureChaoState_Complete = 9,
};

class Race_GameTypeCaptureChao : public Race_GameTypeArenaBase, public HUD::HUDQueuedTextCallback
{
public:
    virtual ~Race_GameTypeCaptureChao(); // 0x00770EE0
    virtual void Init() override; // 0x0076ECB0
    virtual void OnNetMessage_Respot(Racer*) override; // 0x00770B60
    virtual void Reset() override; // 0x00771990
    virtual void StartSetupLoad() override; // 0x0076FBA0
    virtual void OnCustomForceFinish() override; // 0x0076E9E0
    virtual void OnPostIntegrate(float) override; // 0x007737D0
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x0076DD50
    virtual void UpdateGameOverCheck() override; // 0x0076E100
    virtual int EnableGameNodes(unsigned int) override; // 0x00771650
    virtual void RaceEventInterface(int, int, int, void*) override; // 0x00773520
    virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x00776750
    virtual void OnNetMessage_RaceModeComplex(NetMessage_RaceModeComplex*) override; // 0x007766A0
    virtual void ProcessVehicleTovehicleCollision(Racer*, Racer*) override; // 0x0076EAC0
    virtual unsigned int UpdateMiniMapIcons(HUD::Minimap_Item*, unsigned int, unsigned int) override; // 0x00770BB0
    virtual void SortFinalPositions(Finisher*, int) override; // 0x007A3EC0
    virtual void DoModeTutorial() override; // 0x0076FE20
    virtual void ModeUpdate(float) override; // 0x0076FE40

    virtual void OnShow(float &time, CSizedStringGen &text, unsigned int id) override;
    void UpdateBalloon(Racer *racer, float dt);  // 0x00771B60
    static unsigned int m_Duration;  // 0x00B88C2C
    static unsigned int m_ScoreLimit;  // 0x00B88C30
    static float m_ChaoMarkerScale;  // 0x00B88C34
    static float m_SpawnDelay;  // 0x00B88C38
    static float m_ScoreLimitOverDelay;  // 0x00B88C40
    static float m_fBalloonHeight;  // 0x00B88C44
    static float m_fBalloonHeightOffset;  // 0x00B88C48
    static float m_fBalloonMarkerOffset;  // 0x00B88C4C
    static float m_fBalloonScale;  // 0x00B88C50
    static float m_fCarrierSpeedMul;  // 0x00B88C54
    static float m_fMinSpeedForSteal;  // 0x00B88C58
    static float m_fMaxDropDistance;  // 0x00B88C5C
    static float m_fMinDropDistance;  // 0x00B88C60
    static float m_fDropSpeed;  // 0x00B88C64
    static float m_fMinDropTime;  // 0x00B88C68
    static float m_fDropGravity;  // 0x00B88C6C
    static float m_fMinBalloonDistanceChange;  // 0x00B88C70
    static float m_fMaxBalloonDistanceChange;  // 0x00B88C74
    static float m_fMinBalloonSpeed;  // 0x00B88C78
    static float m_fMaxBalloonSpeed;  // 0x00B88C7C
    static float m_fBalloonAccel;  // 0x00B88C80
    static float m_fBalloonAngleMul;  // 0x00B88C84
    static float m_fBalloonVehicleAccel;  // 0x00B88C88
    static float m_fBalloonVehicleAccelSpeedMul;  // 0x00B88C8C
    static float m_fBalloonVehicleAccelMaxSpeed;  // 0x00B88C90
    static float m_fBalloonVehicleAccelMaxDistance;  // 0x00B88C94
    static float m_fSpinoutNoCollectTime;  // 0x00B88C98
    static float m_fUFOScale;  // 0x00B88C9C
    static float m_fUFOHeight;  // 0x00B88CA0
    static float m_fUFOMarkerOffset;  // 0x00B88CA4
    static unsigned int m_bCarrierCantFire;  // 0x00C4A320

    void TransferMessage(int, int);  // 0x0076E030
    void Completed(int);  // 0x0076E130
    void UpdateHud(float);  // 0x0076E1E0
    static void SerialiseModeXmlSheet(SlXMLAttribute*, unsigned int);  // 0x0076E380
    static void SerialiseModeXmlData(SlXMLAttribute*, unsigned int);  // 0x0076E920 [fp-callees]
    int GetNumChaos(int);  // 0x0076E950 [file-fp]
    int InternalRayCast(Racer*, SlSimdMath::SlVector4*, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, unsigned int, const SlSimdMath::SlVector4&);  // 0x0076EB20 [callgraph3]
    void DestroyEntities();  // 0x0076EBE0
    void SetNewBalloonSpeed(Racer*, unsigned int, unsigned int);  // 0x0076EDF0 [scored]
    void SpawnMessage();  // 0x0076F440 [callgraph2]
    void CollectMessage(int);  // 0x0076F600
    void FindGoodDropPosition(SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, int, int&);  // 0x0076F7C0
    // ~Race_GameTypeCaptureChao();  // 0x0076FC80
    void UpdateChaoDestination(float);  // 0x007701B0 [callgraph2]
    void DropMessage(int, const SlSimdMath::SlVector4&, unsigned int);  // 0x007704D0 [callers2]
    void SetChaoOnFloor(const SlSimdMath::SlVector4&, bool);  // 0x00770620
    void CreateEntities();  // 0x00770F20
    // UpdateBalloon(Racer*, float);  // 0x00771B60
    void UpdateChaoFlight(float);  // 0x007732B0
    void Spawn(int);  // 0x007736C0 [const]
    Race_GameTypeCaptureChao();  // 0x007756D0
    void Collect(int, int, unsigned int);  // 0x00775860
    void Transfer(int, int);  // 0x00775CC0 [fp-callees]
    void Drop(float, const SlSimdMath::SlVector4&, int);  // 0x00775D90
    void Deposit(int, int);  // 0x00776210

    SePtr<SeNodeBase > m_spawnPoints[8]; // +0x124
    SePtr<SeNodeBase > m_depositPoints[8]; // +0x164
    ArenaObject m_groundArena; // +0x1B0
    ArenaObject m_ufoArena; // +0x350
    ArenaObject m_chaoArena; // +0x4F0
    SePtr<SeNodeBase > m_chaoNode; // +0x690
    char m_unknown698[0x8];
    GameEffectParticleSystem m_glowZoneEffect; // +0x6A0
    GameEffectParticleSystem m_targetZoneEffect; // +0x780
    GameEffectParticleSystem m_spawnEffect; // +0x860
    GameEffectParticleSystem m_despawnEffect; // +0x940
    GameEffectParticleSystem m_pickupEffect; // +0xA20
    GameEffectParticleSystem m_dropEffect; // +0xB00
    GameEffectParticleSystem m_scoreEffect; // +0xBE0
    float m_timeSinceSpawn; // +0xCC0
    float m_markerAngle; // +0xCC4
    SlCollisionRay m_ray; // +0xCD0
    float m_chaoTimer; // +0xF20
    float m_floorTime; // +0xF24
    unsigned int m_numSpawnPoints; // +0xF28
    unsigned int m_numDepositPoints; // +0xF2C
    int m_spawnIndex; // +0xF30
    int m_dropRacer; // +0xF34
    float m_tieBreakA[10]; // +0xF38
    float m_tieBreakB[10]; // +0xF60
    float m_noCollectTime[10]; // +0xF88
    int m_showCountDown; // +0xFB0
    CaptureChaoState m_chaoState; // +0xFB4
    int m_carrier; // +0xFB8
    int m_deposit; // +0xFBC
    int m_refreshHUD; // +0xFC0
    int m_warnTimeLow; // +0xFC4
    int m_resetAllStar; // +0xFC8
    SlSimdMath::SlVector4 m_flightStart; // +0xFD0
    SlSimdMath::SlVector4 m_flightTarget; // +0xFE0
    SlSimdMath::SlVector4 m_flightVelocity; // +0xFF0
    SlSimdMath::SlVector4 m_flightGravity; // +0x1000
    float m_flightTime; // +0x1010
    SlSimdMath::SlVector4 m_balloonVelocity; // +0x1020
    SlSimdMath::SlVector4 m_balloonOffset; // +0x1030
    SlSimdMath::SlVector4 m_balloonOffsetVelocity; // +0x1040
    float m_swaySpeed[5]; // +0x1050
    float m_swayTargetSpeed[5]; // +0x1064
    float m_swayAngle[5]; // +0x1078
    float m_swayLimit[5]; // +0x108C
};
