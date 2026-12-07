#pragma once
#include <string.h>
// Hand-written (moved out of recon/Libraries/Race/Source/AIProfile.cpp so the AI behaviours can use them):
// the AI profile base (a 0x20-byte name, the column's name hash, the next link of its list) and
// the vehicle handling profile (AIProfileManager's vehicle handling list; one steering / drift
// setup per vehicle kind). Names: see AIProfile.cpp (AIProfile_Base is a matched symbol, the rest
// are descriptive; members named after the spreadsheet cells they are read from).

// how a projectile picks its target (WeaponBehaviourBase::GetBestTarget), 0x2C bytes; the names
// are the AI profile cells it is read from (AIProfileManager::GetProjectileAimingSetup)
class ProjectileAimingSetup
{
public:
	ProjectileAimingSetup()
		: m_minDistFire(0.0f), m_maxDistFire(100.0f), m_minMissDist(0.0f), m_maxMissDist(0.0f),
		m_hitProbabilityMinDist(1.0f), m_hitProbabilityMaxDist(0.0f), m_hitConeAngle(45.0f),
		m_distanceMultiplier(1.0f), m_coneMultiplier(1.0f), m_followUpComputer(0.2f), m_followUpHuman(0.05f)
	{
	}

	float m_minDistFire;                // +0x00 the target distance range
	float m_maxDistFire;
	float m_minMissDist;                // +0x08 the aim offset range
	float m_maxMissDist;
	float m_hitProbabilityMinDist;      // +0x10 chance to aim straight, by the target distance
	float m_hitProbabilityMaxDist;
	float m_hitConeAngle;               // +0x18 degrees
	float m_distanceMultiplier;         // +0x1C target score weights
	float m_coneMultiplier;
	float m_followUpComputer;           // +0x24 chance to fire again at a computer racer
	float m_followUpHuman;              // +0x28 ... at a human racer
};

class AIProfile_Base
{
public:
	AIProfile_Base() : m_hash(0), m_pNext(0) { m_name[0] = 0; }

	char m_name[0x20];
	unsigned int m_hash;            // +0x20 the column's name hash
	AIProfile_Base* m_pNext;        // +0x24
};

// steering and drift tuning of one vehicle kind
struct AIVehicleHandlingSetup
{
	AIVehicleHandlingSetup()
		: m_unknown0(5.0f), m_steeringTargetTime(20.0f), m_steeringTargetDistMin(10.0f), m_steeringTargetDistMax(20.0f),
		m_driftSteerMaxAngle(35.0f), m_driftSteerMaxAngleCounter(-6.0f), m_driftSteerAngleCounterEngage(0.2f),
		m_driftOverSteerAngleEngage(0.2f), m_driftOverSteerBailTime(0.07f), m_driftOverSteerBailTrackTolerance(0.35f),
		m_driftUnderSteerAngleEngage(0.4f)
	{
	}

	float m_unknown0;
	float m_steeringTargetTime;
	float m_steeringTargetDistMin;
	float m_steeringTargetDistMax;
	float m_driftSteerMaxAngle;
	float m_driftSteerMaxAngleCounter;
	float m_driftSteerAngleCounterEngage;
	float m_driftOverSteerAngleEngage;
	float m_driftOverSteerBailTime;
	float m_driftOverSteerBailTrackTolerance;
	float m_driftUnderSteerAngleEngage;
};

class AIProfile_VehicleHandling : public AIProfile_Base
{
public:
	AIProfile_VehicleHandling();

	AIVehicleHandlingSetup m_car;       // +0x28
	AIVehicleHandlingSetup m_boat;      // +0x54
	AIVehicleHandlingSetup m_plane;     // +0x80
};

class AIProfile_Abilities : public AIProfile_Base
{
public:
	AIProfile_Abilities()
		: m_abilityBlocking(0.0f), m_abilitySideSwipe(0.0f), m_abilitySlipStream(0.0f), m_abilityDrift(1.0f),
		m_flippyMinSteeringError(0.1f), m_flippyMaxSteeringError(0.2f), m_flippySpeedMul(1.0f),
		m_flippyErrorChangeTimeMin(0.5f), m_flippyErrorChangeTimeMax(0.5f)
	{
	}

	float m_abilityBlocking;
	float m_abilitySideSwipe;
	float m_abilitySlipStream;
	float m_abilityDrift;
	float m_flippyMinSteeringError;
	float m_flippyMaxSteeringError;
	float m_flippySpeedMul;
	float m_flippyErrorChangeTimeMin;
	float m_flippyErrorChangeTimeMax;
};

// a projectile weapon aimed forwards and backwards, its timing after the aiming
class AIProjectileWeaponSetup
{
public:
	AIProjectileWeaponSetup();

	ProjectileAimingSetup m_forwards;
	ProjectileAimingSetup m_backwards;
	float m_minTimeBeforeUse;           // +0x58
	float m_maxTimeBeforeUse;
	float m_aggroMultiplier;
	float m_defensiveSkill;
};

// the same with the timing first
class AIHomingWeaponSetup
{
public:
	AIHomingWeaponSetup();

	float m_minTimeBeforeUse;
	float m_maxTimeBeforeUse;
	float m_aggroMultiplier;
	float m_defensiveSkill;
	ProjectileAimingSetup m_forwards;   // +0x10
	ProjectileAimingSetup m_backwards;  // +0x3C
};

class AIMineWeaponSetup
{
public:
	AIMineWeaponSetup();

	float m_minTimeBeforeUse;
	float m_maxTimeBeforeUse;
	float m_maxDropDistanceFromRacingLine;
	float m_minDropDistanceFromRacingLine;
	float m_aggroMultiplier;            // +0x10
	float m_defensiveSkill;
	int m_onlyUseWhenBehindTargetDistance;
	float m_boostProbabilityDrop;
	float m_weaponPodProbabilityDrop;   // +0x20
	float m_transformGateProbabilityDrop;
	ProjectileAimingSetup m_forwards;   // +0x28
};

class AIProfile_Weapons : public AIProfile_Base
{
public:
	AIProfile_Weapons();

	float m_unknown28;
	float m_unknown2C;
	float m_humanLaunchCoolDownTime;    // +0x30
	float m_aiLaunchCoolDownTime;
	float m_humanHitCoolDownTime;
	float m_aiHitCoolDownTime;
	int m_canTargetHumans;              // +0x40
	int m_canTargetAI;
	AIProjectileWeaponSetup m_nonHomingMissile;     // +0x48
	AIProjectileWeaponSetup m_firework;             // +0xB0
	AIHomingWeaponSetup m_homingMissile;            // +0x118
	AIHomingWeaponSetup m_ufo;                      // +0x180
	AIMineWeaponSetup m_mine;                       // +0x1E8
	float m_shieldMinTimeBeforeUse;                 // +0x23C
	float m_shieldMaxTimeBeforeUse;
	float m_shieldUseProbabilityWhenTargeted;
	int m_shieldMinCarsForUse;
	int m_shieldMaxCarsForUse;
	float m_shieldUseProbabilityMinCars;            // +0x250
	float m_shieldUseProbabilityMaxCars;
	float m_shieldUseOtherCarsMaxDist;
	float m_shieldDefensiveSkill;
	float m_boostMinTimeBeforeUse;                  // +0x260
	float m_boostMaxTimeBeforeUse;
	int m_boostOnlyUseWhenBehindTargetDistance;
	float m_boostDefensiveSkill;
	AIHomingWeaponSetup m_flippyMissile;            // +0x270
	float m_blastMinTimeBeforeUse;                  // +0x2D8
	float m_blastMaxTimeBeforeUse;
	int m_blastMinCarsForUse;
	int m_blastMaxCarsForUse;
	float m_blastUseProbabilityMinCars;             // +0x2E8
	float m_blastUseProbabilityMaxCars;
	float m_blastUseCarDistance;
	float m_blastDefensiveSkill;
	float m_blastLongFuse;                          // +0x2F8 above 1: the AI holds a blast for a long fuse
	float m_beesAttackFirstPlaceProbability;        // +0x2FC
	float m_beesMinTimeBeforeUse;
	float m_beesMaxTimeBeforeUse;
	float m_beesDefensiveSkill;
};

class AIProfile_CatchupZone : public AIProfile_Base
{
public:
	AIProfile_CatchupZone()
		: m_zoneStartDistance(0.0f), m_zoneEndDistance(0.0f), m_maxTimeInZone(3.0f), m_maxVehiclesInZone(-1),
		m_unknown38(0), m_skillBonus(0.0f), m_maxSkill(1.0f), m_pNextZone(0)
	{
	}

	float m_zoneStartDistance;
	float m_zoneEndDistance;
	float m_maxTimeInZone;
	int m_maxVehiclesInZone;
	int m_unknown38;
	float m_skillBonus;
	float m_maxSkill;                   // +0x40
	AIProfile_CatchupZone* m_pNextZone;
};

class AIProfile_CatchupZoneContainer : public AIProfile_Base
{
public:
	AIProfile_CatchupZoneContainer() : m_pFirstZone(0), m_startDistance(0.0f), m_endDistance(0.0f) {}

	AIProfile_CatchupZone* m_pFirstZone;
	float m_startDistance;              // the smallest zone start
	float m_endDistance;                // the largest zone end
};

class AIProfile_CatchupSegment : public AIProfile_Base
{
public:
	AIProfile_CatchupSegment()
		: m_distance(30.0f), m_time(-1.0f), m_percentage(0.0f), m_pZones(), m_pNextSegment(0), m_shortestRouteProbability(-1.0f), m_pWeapons(0)
	{
	}

	float m_distance;                   // "Segment<n>"
	float m_time;
	float m_percentage;
	AIProfile_CatchupZoneContainer* m_pZones[3];        // +0x34 car, aircraft, boat (by the racer's drive mode)
	AIProfile_CatchupSegment* m_pNextSegment;           // +0x40
	float m_shortestRouteProbability;
	AIProfile_Weapons* m_pWeapons;
};

struct AISkillRange
{
	float m_default;
	float m_min;
	float m_max;
};

class AIProfile_Opponent : public AIProfile_Base
{
public:
	AIProfile_Opponent();

	int m_unknown28;
	float m_tolerance;                  // +0x2C
	float m_defaultSegmentTime;
	float m_defaultSegmentPercentage;   // +0x34 (SetCurrentGame shares out what the segments leave)
	float m_segmentBlendTime;
	AIProfile_Weapons* m_pWeapons;      // +0x3C
	AIProfile_Weapons* m_pWeaponsAllStar;
	AIProfile_CatchupSegment* m_pFirstSegment;
	int m_unknown48;
	AIProfile_CatchupZoneContainer* m_pZones[3];        // +0x4C car, aircraft, boat (by the racer's drive mode)
	AIProfile_Abilities* m_pAbilities;  // +0x58
	int m_targetPlayer;
	AISkillRange m_skills[3];           // +0x60 car, aircraft, boat (by the racer's drive mode)
	int m_unknown84;
	int m_segmentType;                  // +0x88
	int m_racePercentageTracker;
	float m_pickShortestRouteProbability;
	float m_pickShortestRouteTime;      // +0x94
	float m_shortestRouteTimer;         // +0x98 RaceDirector: counts down to the next shortest route roll
	float m_startBoostFailChance;
	int m_startBoostLevel;              // +0xA0
	float m_aroundHumanAheadDistance;
	float m_aroundHumanBehindDistance;
	float m_aroundHumanSkill;
};

class AIProfile_OpponentContainer : public AIProfile_Base
{
public:
	AIProfile_OpponentContainer() { memset(m_opponents, 0, sizeof(m_opponents)); }

	AIProfile_Opponent* m_opponents[11];
};

class AIProfile_Game : public AIProfile_Base
{
public:
	AIProfile_Game() : m_swapRacingLineTimeMin(30.0f), m_swapRacingLineTimeMax(60.0f), m_pOpponents(0) {}

	float m_swapRacingLineTimeMin;
	float m_swapRacingLineTimeMax;
	AIProfile_OpponentContainer* m_pOpponents;
};
