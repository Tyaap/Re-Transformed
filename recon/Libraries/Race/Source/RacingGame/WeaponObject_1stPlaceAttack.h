#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlVector4.h"
#include "WeaponSetup1stPlaceAttackTypes.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "WeaponLaunchProperties.h"
#include "WeaponSurfaceTypes.h"

class GameEffectAnimation;
class GameEffectParticleSystem;
class SeInstanceNode;
class WeaponObject;
class WeaponSetup_1stPlaceAttack;
namespace SlSimdMath { class SlSimdFloat; }
namespace SlSimdMath { class SlVector4; }

// Guessed: the names (behaviour). The first-place attack weapon in m_state.
enum FirstPlaceAttackState
{
	FirstPlaceAttackState_Moving = 0,
	FirstPlaceAttackState_Swarming = 1,  // the swarm hazard is up; the only state that collides
	FirstPlaceAttackState_FlyAway = 2,
	FirstPlaceAttackState_Avoiding = 3,
};

class WeaponObject_1stPlaceAttack
{
public:
	// Guessed: the names. The surface the attack runs on (m_surfaceType, m_changeTo), the index of WeaponSetup_1stPlaceAttack::m_surfaces.
	enum { kSurface_Land = 0, kSurface_Water = 1, kSurface_Air = 2 };
	void ChangeToSurfaceType(unsigned int type, TriggerPhantomCollisionListener* gate);  // 0x007F00E0
	void UpdateSurfaceType(unsigned int type, TriggerPhantomCollisionListener* gate);  // 0x007F0860
	void CheckForDisabledRacingLines();  // 0x007ED7E0
	void Reset();  // 0x007ED730
	int RacingLinesDisabled();  // 0x007ED7F0
	int AllowCollision();  // 0x007ED8B0
	int GetTargetSplinePoint(SlSimdMath::SlVector4& point);  // 0x007ED980
	void SetToPosAboveWater(SlSimdMath::SlVector4& out, const SlSimdMath::SlVector4& point, const SlSimdMath::SlVector4& normal);  // 0x007EDA50
	void SetToPosAboveGround(SlSimdMath::SlVector4& out, const SlSimdMath::SlVector4& point, const SlSimdMath::SlVector4& normal);  // 0x007EDAA0
	int HitGround(const SlSimdMath::SlVector4& position, SlSimdMath::SlVector4& point, SlSimdMath::SlVector4& normal);  // 0x007EDAE0
	WeaponSetup_1stPlaceAttack* GetSetup();  // 0x007EDCC0
	WeaponObject_1stPlaceAttack();  // 0x007EDDD0
	void InitScales(int type);  // 0x007EDE00
	void UpdateAvoidOwner(float time);  // 0x007EDE70
	int IsOwnerNearby();  // 0x007EE000
	void UpdateFlyAway(float time);  // 0x007EE0A0
	void GetMineLimits(int type, unsigned int row, float* minimum, float* maximum, float* scale);  // 0x007EE200
	static void Launch(Racer* owner, Racer* target, const SlSimdMath::SlVector4& position, unsigned int value, unsigned int variant, WeaponSurfaceTypes surface);  // 0x007EE350
	int HitWater(const SlSimdMath::SlVector4& position, SlSimdMath::SlVector4& point);  // 0x007EE490
	float GetRowDistForClass();  // 0x007EE620
	void MarkInvalidCells(unsigned int row, unsigned int cell);  // 0x007EE700
	void InitLocationInfo(const SlSimdMath::SlVector4& position, const SlSimdMath::SlSimdFloat& distance);  // 0x007EE820
	void SetMaxCellsForRowAtDist(float distance, unsigned int row);  // 0x007EEA70
	float GetRandomYOffset(int type);  // 0x007EEB90
	SlSimdMath::SlVector4 GetDistanceForwardBasedOnVelocity(WeaponLaunchProperties* props, int type, unsigned int row);  // 0x007EEC40
	int FindValidCellOnRow(unsigned int row, unsigned int& cell, unsigned int& taken);  // 0x007EED30
	float GetTotalDistForRow(unsigned int row);  // 0x007EEEA0
	SlSimdMath::SlVector4 CalcWorldPosForCell(unsigned int row, unsigned int cell);  // 0x007EEF30
	void UpdateLandWaterPosition(SlSimdMath::SlVector4& position);  // 0x007EF150
	void InitGridPattern();  // 0x007EF2B0
	void UpdateCollision();  // 0x007EF2F0
	void Destroy(unsigned int quiet);  // 0x007EF530
	void AddEffects();  // 0x007EF6E0
	void InitialiseSwarmHazard(SePtr<SeInstanceNode> parent, const SlSimdMath::SlMatrix4& matrix, float scale);  // 0x007EFBA0
	int FindValidCell(unsigned int row, unsigned int& foundRow, unsigned int& foundCell);  // 0x007F0020
	void UpdateMoveToTarget(float time);  // 0x007F02A0
	SlSimdMath::SlVector4 PositionMine();  // 0x007F07A0
	void UpdateChangeSurfaceType();  // 0x007F08B0
	void StartAirAttack(WeaponLaunchProperties* props);  // 0x007F0930
	void StartGroundAttack(WeaponLaunchProperties* props, int);  // 0x007F0A40
	void StartWaterAttack(WeaponLaunchProperties* props);  // 0x007F0AC0
	void Update(float time);  // 0x007F0B50
	void ProcessTransform(TriggerPhantomCollisionListener* gate);  // 0x007F0E10
	void Init(WeaponLaunchProperties* props);  // 0x007F0ED0
	void HitTriggerPhantom(TriggerPhantomCollisionListener* gate);  // 0x007F1110

	WeaponObject* m_pWeapon; // +0x0
	Racer* m_pOwner; // +0x4
	GameEffectAnimation* m_pAnimation; // +0x8
	GameEffectParticleSystem* m_pSpawnEffect; // +0xC
	GameEffectParticleSystem* m_pBurst; // +0x10
	GameEffectParticleSystem* m_pTrail; // +0x14
	FirstPlaceAttackState m_state; // +0x18
	SlSimdMath::SlVector4 m_start; // +0x20
	SlSimdMath::SlVector4 m_minePosition; // +0x30
	SlSimdMath::SlVector4 m_startCopy; // +0x40
	float m_startValue; // +0x50
	float m_scale; // +0x54
	DropPatternGrid* m_pPatternGrid; // +0x58
	WeaponLaunchProperties m_properties; // +0x60
	unsigned int m_surfaceType; // +0x110
	NavRacingLineLocation m_location; // +0x120
	int m_backwards; // +0x170
	unsigned int m_rowCount; // +0x174
	float m_flyAwayTime; // +0x178
	float m_flyAwaySpeed; // +0x17C
	float m_avoidSpeed; // +0x180
	int m_changePending; // +0x184
	SlSimdMath::SlVector4 m_changeFrom; // +0x190
	unsigned int m_changeTo; // +0x1A0
	float m_mineModelOffsetY; // +0x1A4
	unsigned int m_mineRow; // +0x1A8
	unsigned int m_mineCell; // +0x1AC
	TriggerPhantomCollisionListener* m_pChangeGate; // +0x1B0
	SlSimdMath::SlVector4 m_avoidPoint; // +0x1C0
	float m_avoidTime; // +0x1D0
	float m_avoidSize; // +0x1D4
	int m_checkLines; // +0x1D8
	int m_flyAwaySounds; // +0x1DC
	static DropPatternsArray ms_DropPatterns;  // 0x00C4D2B0
};
