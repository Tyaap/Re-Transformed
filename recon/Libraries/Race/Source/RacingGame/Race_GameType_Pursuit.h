#pragma once
// The classes of  and the data it defines for other files.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_PursuitVehicle.h"
#include "Libraries/Race/Source/Race_GameTypeBarriers.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "Libraries/Race/Source/RacingGame/PursuitSetup.h"
#include "Libraries/Race/Source/RacingGame/RoundInfoPursuitAttacks.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeTrackBase.h"

extern SlSimdMath::SlVector4 g_Pursuit_HitColour;          // 0x00B89720
extern SlSimdMath::SlVector4 g_Pursuit_LevelColours[10];   // 0x00B89730
extern SlSimdMath::SlVector4 g_Pursuit_MineColour;             // 0x00B897D0 (the effects' colour)
extern SlSimdMath::SlVector4 g_Pursuit_BarrierColour;             // 0x00B897E0
extern SlSimdMath::SlVector4 g_Pursuit_ImpulseColour;             // 0x00B897F0 Colour_Impulse

extern float g_Race_GameTypePursuit_classMinSpeed;                  // 0x00B896D4  Class_Min_Speed
extern float g_Race_GameTypePursuit_classMaxSpeed;                  // 0x00B896E4  Class_Max_Speed

extern int g_Pursuit_MineWeaponType;                                        // 0x00B896AC (0x30)
extern int g_Race_GameTypePursuit_ImpulseWeaponType;                       // 0x00B896B4

class ExcelData;
class PursuitWeaponUI;
class RacePosition;
class Racer;
class SlXMLAttribute;
class SlowdownSeverity;
class WeaponLaunchProperties;
class Worksheet;
namespace HUD { class Minimap_Item; }
namespace SlSimdMath { class SlVector4; }

class Race_GameTypePursuit : public Race_GameTypeTrackBase
{
public:
    virtual ~Race_GameTypePursuit(); // 0x00783210
    virtual void Init() override; // 0x00781850
    virtual void LoadedInit() override; // 0x0077AE30
    virtual int GetWTCriteria(int) override; // 0x007829F0
    virtual void Reset() override; // 0x007820E0
    virtual void StartSetupLoad() override; // 0x007818B0
    virtual void SetupLoadInit() override; // 0x00781AC0
    virtual void SetupGameModeUI(unsigned int) override; // 0x0077FB10
    virtual void DestroyGameModeUI() override; // 0x0077FBC0
    virtual void OnPostIntegrate(float) override; // 0x00780250
    virtual void WeaponNetMessage(WeaponLaunchProperties*) override; // 0x00780470
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x007A9BA0
    virtual void UpdateGameOverCheck() override; // 0x00780080
    virtual int EnableGameNodes(unsigned int) override; // 0x0077FFE0
    virtual void RaceEventInterface(int, int, int, void*) override; // 0x00782A00
    virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x00782440
    virtual unsigned int UpdateMiniMapIcons(HUD::Minimap_Item*, unsigned int, unsigned int) override; // 0x0077FC00
    virtual unsigned int Succeeded(int) override; // 0x00780280
    virtual void DoModeTutorial() override; // 0x007829E0
    virtual void ModeUpdate(float) override; // 0x00783390

    void SetTrackDistanceMine(float);  // 0x0068CB30 (folded empty body; called by Attack_Mine::UpdateStart)
    void SetAccuracyImpulse(float);  // 0x0068CB30 (folded empty body; called by Attack_Impulse::UpdateFire)
    void UpdateRocketTarget(float);  // 0x0068CB30 (folded empty body; called by PursuitVehicle::UpdateAttackTimer)
    void UpdateMineTarget(float);  // 0x0068CB30 (folded empty body; called by PursuitVehicle::UpdateAttackTimer)
    bool FullScreenHud(int);  // 0x00494960 (folded return-false body; called by PursuitVehicle::UpdateAttackColour)
    static void __stdcall SetSpeedImpulse(float);  // 0x008939F0
    static void __stdcall SetHitsImpulse(unsigned int);  // 0x00893A00
    int FindImpulseToFire();
    void ReleaseGateEffectNodes();
    int CheckRacerElimination(unsigned int);
    void WaitEliminateRacer(float, unsigned int);
    void ResetEliminateRacer(unsigned int);

    static void SerialiseModeXmlSheet(SlXMLAttribute*, unsigned int);  // 0x0077F7B0
    static void SerialiseModeXmlData(SlXMLAttribute*, unsigned int);  // 0x0077FAC0 [fp-callees]
    int GetWeaponSlowdownLevel(RoundInfo::pursuitAttacks);  // 0x0077FB00 [callgraph2]
    void ReadWeaponFormations(Worksheet*);  // 0x0077FCB0
    void ReadWeaponWaves(Worksheet*);  // 0x0077FDF0
    void TriggerLocalHitEffect(Racer*);  // 0x00780010 [file-fp]
    void ResetEndCamera();  // 0x00780120
    void RegisterKillTank();  // 0x007801F0
    void WeaponPursuitEntityCollision(unsigned int, unsigned int);  // 0x007802E0 [fp-callees]
    float GetderezDistance(unsigned int);  // 0x00780340 [fp-callees]
    void ApplyRacerSlowdown(unsigned int, SlowdownSeverity);  // 0x00780430 [fp-callees]
    void EliminatePlayer(unsigned int);  // 0x00780590 [file-fp]
    unsigned int GetClass();  // 0x00780610 [callgraph2]
    void SetPursuitVariables();  // 0x00780630
    void PopulateSetup(ExcelData*, const char*, unsigned int);  // 0x00780760
    void ResetState();  // 0x00780BF0
    void StartGame();  // 0x00780EC0
    void RegisterWeaponShot(unsigned int, unsigned int, unsigned int);  // 0x00780F30 [file-fp]
    void PursuitCollisionRacer(int, int);  // 0x00781020
    void Completed(int);  // 0x007810B0
    void SetEndCamera();  // 0x007811C0
    void UpdateHud(float);  // 0x007812E0
    void UpdateTime(float);  // 0x00781630 [fp-callees]
    unsigned int AddPhantomForType(GameTypeRace_Trigger*, unsigned int, const char*);  // 0x00781760
    void LocalTimePickupUsed(Racer*, TriggerPhantomInstanceNode*);  // 0x007820F0
    void UpdatePickups(float);  // 0x007822F0
    void RegisterWeaponHit(unsigned int, unsigned int, unsigned int);  // 0x00782380 [file-fp]
    // ~Race_GameTypePursuit();  // 0x007828F0
    void SetPersuitCamera();  // 0x00782B00
    void InitPursuitEntities();  // 0x00782BE0
    void CheckAttackHitByWeapon(TriggerPhantomInstanceNode*);  // 0x00782E70
    void InitStarlight();  // 0x00782FB0
    Race_GameTypePursuit();  // 0x007830B0 [callers2]
    void UpdatePursuitLine(float);  // 0x00783250
    // SetSpeedImpulse(float) static;  // 0x008939F0
    // SetHitsImpulse(unsigned int);  // 0x00893A00
    // FindImpulseToFire();  // 0x00893A10
    void TriggerImpulseEX(SlSimdMath::SlVector4&, float);  // 0x00893AE0
    void TriggerImpulseWave(float, unsigned int);  // 0x00893BB0 [scored]
    void UpdateImpulses(float);  // 0x00893EB0
    void TriggerImpulse(SlSimdMath::SlVector4&, float);  // 0x00894570
    void ImpulseCollisionRacer(int, int);  // 0x008947A0 [scored]
    void InitImpulse();  // 0x008949C0
    void ImpulseCollisionWeapon(int, int);  // 0x00894D50 [scored]
    void SetMineHits(unsigned int);  // 0x00894E40
    void TriggerMineEX(SlSimdMath::SlVector4&, SlSimdMath::SlVector4&);  // 0x00894E50 [scored]
    void TriggerMineWave(float, unsigned int);  // 0x00894FB0
    void GetOrientationAtTrackPos(SlSimdMath::SlVector4*, SlSimdMath::SlMatrix4*);  // 0x00895120 [scored]
    void MineCollisionRacer(int, int);  // 0x008952B0 [fp-callees]
    void UpdateMines(float);  // 0x00895440
    void TriggerMine(unsigned int, SlSimdMath::SlMatrix4&, SlSimdMath::SlVector4&);  // 0x00895650
    void InitMines();  // 0x008958E0
    void MineCollisionWeapon(int, int);  // 0x00895BE0 [scored]
    void SetRandomOffsetBarrier(unsigned int);  // 0x00895C90
    void SetBarrierHits(unsigned int);  // 0x00895CA0
    void TriggerBarrierEX(SlSimdMath::SlVector4&);  // 0x00895CB0 [scored]
    void CheckBarrierHitByWeapon(Barrier_Gate*);  // 0x00895D50
    void InitBarriers();  // 0x00895DE0
    // ReleaseGateEffectNodes();  // 0x00895F10
    void GetGapLocations(NavRacingLineLocation&, unsigned int*, unsigned int);  // 0x00895FC0 [scored]
    void SetupBarriers(SlSimdMath::SlVector4&, NavRacingLineLocation&);  // 0x00896110
    void TriggerBarrierWave(float);  // 0x00896340
    void ReleaseBarrier(int);  // 0x00896470
    void CreateBarrierObjects();  // 0x00896580
    void BarrierCollision(int, int);  // 0x00896900
    void BarrierCollisionWeapon(int, int);  // 0x00896AE0
    void AgeBarrier(unsigned int);  // 0x00896C20
    void UpdateBarriers(float);  // 0x00896EE0
    void InstanceBarrier(SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&);  // 0x00896F40
    void ResetBarriers();  // 0x00897480
    void TriggerBarrier(WeaponLaunchProperties*);  // 0x00897660
    bool IsBehindOrWithin(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, float);  // 0x008D2670

    PursuitVehicle m_vehicle; // +0x120
    unsigned char m_tankStarted; // +0x24D0
    unsigned char m_nodesOn; // +0x24D1
    char m_pad24D2[0x2];
    char m_unknown24D4[0x4];
    int m_entitiesReady; // +0x24D8
    float m_unknown24DC; // +0x24DC
    float m_unknown24E0; // +0x24E0
    float m_unknown24E4; // +0x24E4
    float m_unknown24E8; // +0x24E8
    int m_unknown24EC; // +0x24EC
    float m_unknown24F0; // +0x24F0
    int m_unknown24F4; // +0x24F4
    float m_graceTimer; // +0x24F8
    float m_unknown24FC; // +0x24FC
    float m_unknown2500; // +0x2500
    int m_barrierSpawnCount; // +0x2504
    int m_unknown2508; // +0x2508
    int m_pendingScore; // +0x250C
    float m_endDelay; // +0x2510
    int m_racerHealth[16]; // +0x2514
    PursuitRacerRecord m_racerRecords[16]; // +0x2554
    float m_scoreTimer; // +0x2714
    unsigned char m_impulseFormations[4][6][5]; // +0x2718
    unsigned char m_mineFormations[4][6][5]; // +0x2790
    float m_timeLimit; // +0x2808
    unsigned int m_timeLimit2; // +0x280C
    unsigned int m_timeLimit3; // +0x2810
    float m_timeLeft; // +0x2814
    SlSimdMath::SlMatrix4 m_matrix; // +0x2820
    char m_unknown2860[0x40];
    PursuitUsedPickup m_usedPickups[32]; // +0x28A0
    int m_unknown29A0; // +0x29A0
    int m_hudPending; // +0x29A4
    int m_succeeded; // +0x29A8
    GameTypeRace_Trigger m_unknown29B0[16]; // +0x29B0
    GameTypeRace_Trigger m_mines[16]; // +0x7FB0
    GameTypeRace_Trigger m_impulses[16]; // +0xD5B0
    Barrier_Gate m_gates[64]; // +0x12BB0
    PursuitWeaponUI * m_pWeaponUI; // +0x1D3B0
};
