#pragma once
#include "SlMaths/Common/SlVector4.h"
#include "Race_GameType_PursuitVehicle.h"
#include "Libraries/Race/Source/Race_GameTypeBarriers.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "PursuitSetup.h"
#include "RoundInfoPursuitAttacks.h"
#include "Race_GameTypeTrackBase.h"

extern SlSimdMath::SlVector4 BAdnikColours[11];  // 0x00B89720  the hit colour, then the level colours
extern SlSimdMath::SlVector4 g_Pursuit_MineColour;  // 0x00B897D0 (the effects' colour)
extern SlSimdMath::SlVector4 g_Pursuit_BarrierColour;  // 0x00B897E0
extern SlSimdMath::SlVector4 g_Pursuit_ImpulseColour;  // 0x00B897F0 Colour_Impulse

extern float g_Race_GameTypePursuit_classMinSpeed;  // 0x00B896D4  Class_Min_Speed
extern float g_Race_GameTypePursuit_classMaxSpeed;  // 0x00B896E4  Class_Max_Speed

extern int WEAPON_ID_MINE;  // 0x00B896AC (0x30)
extern int WEAPON_ID_IMPULSE;  // 0x00B896B4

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

	void SetTrackDistanceMine(float);  // 0x0068CB30 (empty body; called by Attack_Mine::UpdateStart)
	void SetAccuracyImpulse(float);  // 0x0068CB30 (empty body; called by Attack_Impulse::UpdateFire)
	void UpdateRocketTarget(float);  // 0x0068CB30 (empty body; called by PursuitVehicle::UpdateAttackTimer)
	void UpdateMineTarget(float);  // 0x0068CB30 (empty body; called by PursuitVehicle::UpdateAttackTimer)
	bool FullScreenHud(int);  // 0x00494960 (return-false body; called by PursuitVehicle::UpdateAttackColour)
	static void __stdcall SetSpeedImpulse(float speed);  // 0x008939F0
	static void __stdcall SetHitsImpulse(unsigned int hits);  // 0x00893A00
	int FindFreeImpulse();  // 0x00893A10
	void DestroyBarriers();  // 0x00895F10
	int CheckRacerElimination(unsigned int racer);
	void WaitEliminateRacer(float dt, unsigned int racer);
	void ResetEliminateRacer(unsigned int racer);

	static void SerialiseModeXmlSheet(SlXMLAttribute* parent, unsigned int flags);  // 0x0077F7B0
	static void SerialiseModeXmlData(SlXMLAttribute* parent, unsigned int flags);  // 0x0077FAC0
	int GetWeaponSlowdownLevel(RoundInfo::pursuitAttacks attack);  // 0x0077FB00
	void ReadWeaponFormations(Worksheet* worksheet);  // 0x0077FCB0
	void ReadWeaponWaves(Worksheet* worksheet);  // 0x0077FDF0
	void TriggerLocalHitEffect(Racer* racer);  // 0x00780010
	void ResetEndCamera();  // 0x00780120
	void RegisterKillTank();  // 0x007801F0
	void WeaponPursuitEntityCollision(unsigned int racer, unsigned int);  // 0x007802E0
	float GetderezDistance(unsigned int racer);  // 0x00780340
	void ApplyRacerSlowdown(unsigned int racer, SlowdownSeverity severity);  // 0x00780430
	void EliminatePlayer(unsigned int racer);  // 0x00780590
	unsigned int GetClass();  // 0x00780610
	void SetPursuitVariables();  // 0x00780630
	void PopulateSetup(ExcelData* data, const char* sheet, unsigned int index);  // 0x00780760
	void ResetState();  // 0x00780BF0
	void StartGame();  // 0x00780EC0
	void RegisterWeaponShot(unsigned int racer, unsigned int weapon, unsigned int attack);  // 0x00780F30
	void PursuitCollisionRacer(int racer, int);  // 0x00781020
	void Completed(int);  // 0x007810B0
	void SetEndCamera();  // 0x007811C0
	void UpdateHud(float);  // 0x007812E0
	void UpdateTime(float dt);  // 0x00781630
	unsigned int AddPhantomForType(GameTypeRace_Trigger* triggers, unsigned int index, const char* name);  // 0x00781760
	void LocalTimePickupUsed(Racer* racer, TriggerPhantomInstanceNode* pickup);  // 0x007820F0
	void UpdatePickups(float dt);  // 0x007822F0
	void RegisterWeaponHit(unsigned int racer, unsigned int weapon, unsigned int attack);  // 0x00782380
	void SetPersuitCamera();  // 0x00782B00
	void InitPursuitEntities();  // 0x00782BE0
	void CheckAttackHitByWeapon(TriggerPhantomInstanceNode* phantom);  // 0x00782E70
	void InitStarlight();  // 0x00782FB0
	Race_GameTypePursuit();  // 0x007830B0
	void UpdatePursuitLine(float dt);  // 0x00783250
	void TriggerImpulseEX(SlSimdMath::SlVector4& position, float strength);  // 0x00893AE0
	void TriggerImpulseWave(float, unsigned int lane);  // 0x00893BB0
	void UpdateImpulses(float dt);  // 0x00893EB0
	void TriggerImpulse(SlSimdMath::SlVector4& position, float strength);  // 0x00894570
	void ImpulseCollisionRacer(int racer, int index);  // 0x008947A0
	void InitImpulse();  // 0x008949C0
	void ImpulseCollisionWeapon(int, int impulse);  // 0x00894D50
	void SetMineHits(unsigned int hits);  // 0x00894E40
	void TriggerMineEX(SlSimdMath::SlVector4& from, SlSimdMath::SlVector4& to);  // 0x00894E50
	void TriggerMineWave(float, unsigned int index);  // 0x00894FB0
	void GetOrientationAtTrackPos(SlSimdMath::SlVector4* position, SlSimdMath::SlMatrix4* out);  // 0x00895120
	void MineCollisionRacer(int racerIndex, int index);  // 0x008952B0
	void UpdateMines(float dt);  // 0x00895440
	void TriggerMine(unsigned int, SlSimdMath::SlMatrix4& matrix, SlSimdMath::SlVector4& from);  // 0x00895650
	void InitMines();  // 0x008958E0
	void MineCollisionWeapon(int racerIndex, int mine);  // 0x00895BE0
	void SetRandomOffsetBarrier(unsigned int offset);  // 0x00895C90
	void SetBarrierHits(unsigned int hits);  // 0x00895CA0
	void TriggerBarrierEX(SlSimdMath::SlVector4& point);  // 0x00895CB0
	void CheckBarrierHitByWeapon(Barrier_Gate* gate);  // 0x00895D50
	void InitBarriers();  // 0x00895DE0
	void GetGapLocations(NavRacingLineLocation& location, unsigned int* gaps, unsigned int count);  // 0x00895FC0
	void SetupBarriers(SlSimdMath::SlVector4& point, NavRacingLineLocation& location);  // 0x00896110
	void TriggerBarrierWave(float);  // 0x00896340
	void ReleaseBarrier(int index);  // 0x00896470
	bool CreateBarrierObjects();  // 0x00896580
	void BarrierCollision(int racerIndex, int index);  // 0x00896900
	void BarrierCollisionWeapon(int, int index);  // 0x00896AE0
	void AgeBarrier(unsigned int index);  // 0x00896C20
	void UpdateBarriers(float dt);  // 0x00896EE0
	void InstanceBarrier(SlSimdMath::SlVector4& position, SlSimdMath::SlVector4& side, SlSimdMath::SlVector4& up, SlSimdMath::SlVector4& axis);  // 0x00896F40
	void ResetBarriers();  // 0x00897480
	void TriggerBarrier(WeaponLaunchProperties* props);  // 0x00897660
	bool HitTarget(const SlSimdMath::SlVector4& point, const SlSimdMath::SlVector4& origin, const SlSimdMath::SlVector4& normal, float radius);  // 0x008D2670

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
	TimePickup m_usedPickups[32]; // +0x28A0
	int m_unknown29A0; // +0x29A0
	int m_hudPending; // +0x29A4
	int m_succeeded; // +0x29A8
	GameTypeRace_Trigger m_unknown29B0[16]; // +0x29B0
	GameTypeRace_Trigger m_mines[16]; // +0x7FB0
	GameTypeRace_Trigger m_impulses[16]; // +0xD5B0
	Barrier_Gate m_gates[64]; // +0x12BB0
	PursuitWeaponUI* m_pWeaponUI; // +0x1D3B0
	static unsigned int m_WeaponSlowdownLevels[4];  // 0x00C4AEBC
};

extern unsigned int gPursuitDisableAttacks;  // 0x00C4AEB8  DisableAttacks (XML bool)
extern int sDamage_Mine;  // 0x00B896C8
extern int sDamage_Barrier;  // 0x00B896CC
extern int sDamage_Impulse;  // 0x00B896D0
