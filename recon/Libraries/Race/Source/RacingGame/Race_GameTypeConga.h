#pragma once
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/RacingGame/GameEffectParticleSystem.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SeWeakPtr.h"
#include "SlPhysics/Common/SlCollisionListener.h"

class Race_GameTypeConga;
class CongaObject;
class Racer;
class SeInstanceEntityNode;
class SeNodeBase;
namespace SlSimdMath { class SlVector4; }

class CongaCollisionListener : public SlCollisionListener
{
public:
    virtual ~CongaCollisionListener() {} // 0x008A12D0
    virtual void OnAddResult(const SlCollisionResultInfo&) override; // 0x007847F0

    CongaCollisionListener() {}

    SeWeakPtr<SeInstanceEntityNode > m_pNode; // +0x8
    CongaObject * m_pOwner; // +0x10
};

class CongaObject
{
public:
    virtual ~CongaObject(); // 0x00787FC0
    virtual void Destroy(); // 0x00784BF0
    virtual void ResolveCollision(Racer*, unsigned int) {} // 0x0079C370
    virtual SlSimdMath::SlVector4 GetPosn(); // 0x007868C0

    CongaObject() : m_active(0) {}
    SePtr<SeNodeBase > GetNode() const;

    void DestructorBody();  // 0x007868E0

    Race_GameTypeConga * m_pMode; // +0x10
    SePtr<SeInstanceEntityNode > m_pNode; // +0x14
    CongaCollisionListener m_listener; // +0x1C
    SlCollisionPhantom m_phantom; // +0x30
    SeWeakPtr<SlCollShapeBox > m_pBox; // +0x190
    float m_spin; // +0x198
    float m_spinSpeed; // +0x19C
    int m_index; // +0x1A0
    int m_collected; // +0x1A4
    int m_active; // +0x1A8
};

class Race_GameTypeBase;

class CongaBot : public CongaObject
{
public:
    virtual ~CongaBot(); // 0x00787420
    virtual void ResolveCollision(Racer*, unsigned int) override; // 0x00784150
    virtual SlSimdMath::SlVector4 GetPosn() override; // 0x00786B80

    void Update(float);  // 0x007846C0
    CongaBot();  // 0x00786990
    void Init(Race_GameTypeBase*, SePtr<SeInstanceEntityNode >, SlSimdMath::SlVector4&, int);  // 0x00786BA0
    // ~CongaBot();  // 0x00787360

    GameEffectParticleSystem m_hoverGlow; // +0x1B0
    GameEffectParticleSystem m_pickUpEffect; // +0x290
    GameEffectParticleSystem m_teleportEffect; // +0x370
    GameEffectParticleSystem m_spawnEffect; // +0x450
    GameEffectParticleSystem m_stolenEffect; // +0x530
    GameEffectParticleSystem m_droppedEffect; // +0x610
    SlSimdMath::SlVector4 m_position; // +0x6F0
    float m_timer; // +0x700
    float m_hostTimer; // +0x704
    float m_unknown708; // +0x708
    float m_bobTimer; // +0x70C
    int m_owner; // +0x710
};

class CongaGoal : public CongaObject
{
public:
    virtual ~CongaGoal(); // 0x007872B0
    virtual void ResolveCollision(Racer*, unsigned int) override; // 0x00784280

    CongaGoal();  // 0x00786E50
    void Init(Race_GameTypeBase*, SePtr<SeInstanceEntityNode >, SlSimdMath::SlVector4&, int);  // 0x00787030
    // ~CongaGoal();  // 0x00787220

    GameEffectParticleSystem m_targetZone; // +0x1B0
    GameEffectParticleSystem m_spawnEffect; // +0x290
    GameEffectParticleSystem m_despawnEffect; // +0x370
};

#include "Race_GameTypeArenaBase.h"

class ExcelData;
class RacePosition;
namespace HUD { class Minimap_Item; }

class Race_GameTypeConga : public Race_GameTypeArenaBase
{
public:
    virtual ~Race_GameTypeConga(); // 0x00788000
    virtual void Init() override; // 0x0078FAD0
    virtual void LoadedInit() override; // 0x0077AE30
    virtual void Reset() override; // 0x00784300
    virtual void StartSetupLoad() override; // 0x00784960
    virtual void SetupLoadInit() override; // 0x00784A70
    virtual void PostUpdate(float) override; // 0x00784F50
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x00793B90
    virtual void UpdateGameOverCheck() override; // 0x007835C0
    virtual int EnableGameNodes(unsigned int) override; // 0x00784C70
    virtual void RaceEventInterface(int, int, int, void*) override; // 0x00783640
    virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x00788180
    virtual void ProcessVehicleTovehicleCollision(Racer*, Racer*) override; // 0x007836B0
    virtual unsigned int UpdateMiniMapIcons(HUD::Minimap_Item*, unsigned int, unsigned int) override; // 0x00786740
    virtual void ModeUpdate(float) override; // 0x00788040
    virtual void UpdateNavigationMarkers(); // 0x00786110

    static int m_TimeLimit;  // 0x00B899C4
    static int m_ScoreLimit;  // 0x00B89A40
    static int m_TargetZoneSwitchTime;  // 0x00B89A44

    void PopulateSetup(ExcelData*, const char*, unsigned int);  // 0x007834F0
    void UnparentBots(int);  // 0x00783740
    void DestroyCongaBots(int, int);  // 0x007837D0
    void Collect(int, int);  // 0x00783810
    void ReParent(int, int);  // 0x00783890
    void Drop(int, int);  // 0x00783A80
    void ResetCounters(int, unsigned int);  // 0x00783C80
    void Completed();  // 0x00783E90 [fp-callees]
    void UpdateHud(float);  // 0x00783FB0 [scored]
    void Touchdown(int);  // 0x007844F0
    void HostUpdate(float);  // 0x00785FC0
    void DestroyCongaGoals();  // 0x00786410
    void MoveGoal(int);  // 0x00786480
    Race_GameTypeConga();  // 0x00787460 [scored]
    // ~Race_GameTypeConga();  // 0x007875C0
    void CreateGoal(int);  // 0x007876F0
    void CreateBot(int);  // 0x00787A60
    void CreateCongaBots(int);  // 0x00788140 [file-fp]

    SlCollisionRay m_ray; // +0x120
    SePtr<SeNodeBase > m_botSpawns[32]; // +0x370
    SePtr<SeNodeBase > m_goalSpawns[4]; // +0x470
    int m_chainCount; // +0x490
    int m_goalCount; // +0x494
    int m_leader; // +0x498
    int m_groundProbe; // +0x49C
    int m_longestChain[10]; // +0x4A0
    int m_steals[10]; // +0x4C8
    int m_pickUps[10]; // +0x4F0
    int m_totalScores[10]; // +0x518
    float m_botCheckTimer; // +0x540
    float m_goalSwitchTimer; // +0x544
    CongaBot m_bots[32]; // +0x550
    CongaGoal m_goals[4]; // +0xE950
    float m_chainCameraBlock[10]; // +0xFA90
    int m_chainLength[10]; // +0xFAB8
    int m_chainBots[10][32]; // +0xFAE0
    float m_botGround[32]; // +0xFFE0
    float m_chainTimers[10]; // +0x10060
    int m_pendingDancers[10]; // +0x10088
    int m_chainLinks[10][32]; // +0x100B0
    int m_resetFlag; // +0x105B0
    int m_showIntro; // +0x105B4
    int m_showTimer; // +0x105B8
};

class SlCollisionResultInfo;
