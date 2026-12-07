// The AI tuning read from the AI profile workbook (GameDatabase::m_AIProfileExcelData):
// one profile per spreadsheet column, kept in singly linked lists by type (newest
// first). Every profile starts with a 0x20-byte name, the column's name hash and the next link.
// The vehicle handling, weapons, abilities and game sheets have fixed names; every sheet whose
// name contains "ZoneProfile" is a catch-up zone container (one zone per column, chained) and
// every sheet containing "OpponentsProfile" an opponent container (eleven opponents, the columns
// used round robin), whose opponents carry their "Segment<n>..." catch-up segments.
// The list heads are the console build ms_p* statics, in the same order: weapons, vehicle
// handling, abilities, catch-up segments, opponents, opponent containers, games, catch-up zones and
// zone containers. Shutdown frees the first seven only (the zone lists are leaked).
// The class names AIProfile_Base, AIProfile_Opponent and
// ProjectileAimingSetup are from the matched symbols; AIProfile_VehicleHandling, AIProfile_Weapons,
// AIProfile_Abilities, AIProfile_CatchupZone(Container), AIProfile_OpponentContainer,
// AIProfile_CatchupSegment and AIProfile_Game are formed from the console build Add* function names;
// AIProjectileWeaponSetup, AIHomingWeaponSetup, AIMineWeaponSetup, AIVehicleHandlingSetup,
// AISkillRange and all member names are guesses (members named after the spreadsheet cells they
// are read from). The console AddWeapons / AddCatchupZoneContainer / AddOpponentContainer /
// AddOpponent / AddCatchupSegment / AddGame / AddCatchupZone are part of Init.
#include "SlMemory/Common/SlMemory.h"
#include <stdio.h>
#include <string.h>
#include "Libraries/Race/Source/AIProfile.h"
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "SlCore/Common/SlStringT.h"
#include "AIProfileTypes.h"
#include "SuMTRand.h"
#include "GameDatabase.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

AIProfile_Weapons* AIProfileManager::ms_pWeapons;                          // 0x00BD0C90
AIProfile_VehicleHandling* AIProfileManager::ms_pVehicleHandling;          // 0x00BD0C94
AIProfile_Abilities* AIProfileManager::ms_pAbilities;                      // 0x00BD0C98
AIProfile_CatchupSegment* AIProfileManager::ms_pCatchupSegment;            // 0x00BD0C9C
AIProfile_Opponent* AIProfileManager::ms_pOpponent;                        // 0x00BD0CA0
AIProfile_OpponentContainer* AIProfileManager::ms_pOpponentContainer;      // 0x00BD0CA4
AIProfile_Game* AIProfileManager::ms_pGame;                                // 0x00BD0CA8
AIProfile_CatchupZone* AIProfileManager::ms_pCatchupZone;                  // 0x00BD0CAC
AIProfile_CatchupZoneContainer* AIProfileManager::ms_pCatchupZoneContainer; // 0x00BD0CB0

AIProjectileWeaponSetup::AIProjectileWeaponSetup()
	: m_minTimeBeforeUse(5.0f), m_maxTimeBeforeUse(10.0f), m_aggroMultiplier(1.0f), m_defensiveSkill(0.5f)
{
}

AIHomingWeaponSetup::AIHomingWeaponSetup()
	: m_minTimeBeforeUse(5.0f), m_maxTimeBeforeUse(10.0f), m_aggroMultiplier(1.0f), m_defensiveSkill(0.5f)
{
}

AIMineWeaponSetup::AIMineWeaponSetup()
	: m_minTimeBeforeUse(5.0f), m_maxTimeBeforeUse(10.0f), m_maxDropDistanceFromRacingLine(4.0f),
	m_minDropDistanceFromRacingLine(7.0f), m_aggroMultiplier(10.0f), m_defensiveSkill(0.5f),
	m_onlyUseWhenBehindTargetDistance(1), m_boostProbabilityDrop(0.6f), m_weaponPodProbabilityDrop(0.4f),
	m_transformGateProbabilityDrop(0.3f)
{
}

void AIProfileManager::Shutdown()
{
	while (ms_pWeapons != 0)
	{
		AIProfile_Weapons* const next = static_cast<AIProfile_Weapons*>(ms_pWeapons->m_pNext);
		delete ms_pWeapons;
		ms_pWeapons = next;
	}
	ms_pWeapons = 0;
	while (ms_pVehicleHandling != 0)
	{
		AIProfile_VehicleHandling* const next = static_cast<AIProfile_VehicleHandling*>(ms_pVehicleHandling->m_pNext);
		delete ms_pVehicleHandling;
		ms_pVehicleHandling = next;
	}
	ms_pVehicleHandling = 0;
	while (ms_pAbilities != 0)
	{
		AIProfile_Abilities* const next = static_cast<AIProfile_Abilities*>(ms_pAbilities->m_pNext);
		delete ms_pAbilities;
		ms_pAbilities = next;
	}
	ms_pAbilities = 0;
	while (ms_pCatchupSegment != 0)
	{
		AIProfile_CatchupSegment* const next = static_cast<AIProfile_CatchupSegment*>(ms_pCatchupSegment->m_pNext);
		delete ms_pCatchupSegment;
		ms_pCatchupSegment = next;
	}
	ms_pCatchupSegment = 0;
	while (ms_pOpponent != 0)
	{
		AIProfile_Opponent* const next = static_cast<AIProfile_Opponent*>(ms_pOpponent->m_pNext);
		delete ms_pOpponent;
		ms_pOpponent = next;
	}
	ms_pOpponent = 0;
	while (ms_pOpponentContainer != 0)
	{
		AIProfile_OpponentContainer* const next = static_cast<AIProfile_OpponentContainer*>(ms_pOpponentContainer->m_pNext);
		delete ms_pOpponentContainer;
		ms_pOpponentContainer = next;
	}
	ms_pOpponentContainer = 0;
	while (ms_pGame != 0)
	{
		AIProfile_Game* const next = static_cast<AIProfile_Game*>(ms_pGame->m_pNext);
		delete ms_pGame;
		ms_pGame = next;
	}
	ms_pGame = 0;
}

unsigned int AIProfileManager::Count(AIProfile_Base* list)
{
	unsigned int count = 0;
	for (; list != 0; list = list->m_pNext)
	{
		++count;
	}
	return count;
}

// the lists are built newest first, so index 0 is the last node
AIProfile_Base* AIProfileManager::FindByIndex(AIProfile_Base* list, unsigned int index)
{
	unsigned int steps = Count(list) - index - 1;
	while (steps != 0 && list != 0)
	{
		--steps;
		list = list->m_pNext;
	}
	return list;
}

AIProfile_Base* AIProfileManager::FindByHash(AIProfile_Base* list, unsigned int hash)
{
	for (; list != 0; list = list->m_pNext)
	{
		if (list->m_hash == hash)
		{
			return list;
		}
	}
	return 0;
}

AIProfile_VehicleHandling::AIProfile_VehicleHandling()
{
}

AIProfile_Weapons::AIProfile_Weapons()
	: m_unknown28(10.0f), m_unknown2C(5.0f), m_humanLaunchCoolDownTime(10.0f), m_aiLaunchCoolDownTime(5.0f),
	m_humanHitCoolDownTime(10.0f), m_aiHitCoolDownTime(5.0f), m_canTargetHumans(1), m_canTargetAI(1),
	m_shieldMinTimeBeforeUse(5.0f), m_shieldMaxTimeBeforeUse(10.0f), m_shieldUseProbabilityWhenTargeted(0.1f),
	m_shieldMinCarsForUse(1), m_shieldMaxCarsForUse(7), m_shieldUseProbabilityMinCars(0.1f),
	m_shieldUseProbabilityMaxCars(0.5f), m_shieldUseOtherCarsMaxDist(100.0f), m_shieldDefensiveSkill(0.5f),
	m_boostMinTimeBeforeUse(5.0f), m_boostMaxTimeBeforeUse(10.0f), m_boostOnlyUseWhenBehindTargetDistance(1),
	m_boostDefensiveSkill(0.5f)
{
	m_flippyMissile.m_minTimeBeforeUse = 5.0f;
	m_flippyMissile.m_maxTimeBeforeUse = 10.0f;
	m_flippyMissile.m_aggroMultiplier = 1.0f;
	m_flippyMissile.m_defensiveSkill = 0.5f;
	m_blastMinCarsForUse = 1;
	m_blastMinTimeBeforeUse = 5.0f;
	m_blastMaxCarsForUse = 7;
	m_blastMaxTimeBeforeUse = 10.0f;
	m_blastUseProbabilityMinCars = 0.1f;
	m_blastUseProbabilityMaxCars = 0.5f;
	m_blastUseCarDistance = 100.0f;
	m_blastDefensiveSkill = 0.5f;
	m_blastLongFuse = 0.0f;
	m_beesMinTimeBeforeUse = 5.0f;
	m_beesMaxTimeBeforeUse = 10.0f;
	m_beesDefensiveSkill = 0.5f;
	m_beesAttackFirstPlaceProbability = 0.9f;
}

AIProfile_Opponent::AIProfile_Opponent()
{
	m_skills[0].m_default = 1.0f;
	m_skills[0].m_min = 0.7f;
	m_skills[0].m_max = 0.9f;
	m_skills[1].m_max = 0.9f;
	m_skills[2].m_max = 0.9f;
	m_skills[1].m_default = 1.0f;
	m_skills[2].m_default = 1.0f;
	m_skills[1].m_min = 0.7f;
	m_skills[2].m_min = 0.7f;
	m_unknown28 = -1;
	m_targetPlayer = 0;
	m_tolerance = 20.0f;
	m_pWeapons = 0;
	m_pAbilities = 0;
	m_defaultSegmentTime = 23.0f;
	m_pFirstSegment = 0;
	m_unknown48 = 0;
	m_segmentBlendTime = 8.0f;
	m_unknown84 = 0;
	m_segmentType = 0;
	m_defaultSegmentPercentage = 0.0f;
	m_racePercentageTracker = 0;
	m_pickShortestRouteProbability = 0.0f;
	m_pZones[0] = 0;
	m_pZones[1] = 0;
	m_pickShortestRouteTime = 15.0f;
	m_pZones[2] = 0;
	m_pWeaponsAllStar = 0;
	m_shortestRouteTimer = 0;
	m_aroundHumanAheadDistance = 30.0f;
	m_aroundHumanBehindDistance = -30.0f;
	m_aroundHumanSkill = 1.02f;
}

AIProfile_Base* AIProfileManager::AddVehicleHandling(unsigned int hash)
{
	AIProfile_VehicleHandling* const profile = new AIProfile_VehicleHandling;
	profile->m_hash = hash;
	profile->m_pNext = ms_pVehicleHandling;
	ms_pVehicleHandling = profile;
	return profile;
}

AIProfile_Base* AIProfileManager::AddAbilities(unsigned int hash)
{
	AIProfile_Abilities* const profile = new AIProfile_Abilities;
	profile->m_hash = hash;
	profile->m_pNext = ms_pAbilities;
	ms_pAbilities = profile;
	return profile;
}

// a new profile at the head of its list (no PC copy, in line in Init)
AIProfile_Weapons* AIProfileManager::AddWeapons(unsigned int hash)
{
	AIProfile_Weapons* const profile = new AIProfile_Weapons;
	profile->m_hash = hash;
	profile->m_pNext = ms_pWeapons;
	ms_pWeapons = profile;
	return profile;
}

// a new profile at the head of its list (no PC copy, in line in Init)
AIProfile_CatchupZoneContainer* AIProfileManager::AddCatchupZoneContainer(unsigned int hash)
{
	AIProfile_CatchupZoneContainer* const profile = new AIProfile_CatchupZoneContainer;
	profile->m_hash = hash;
	profile->m_pNext = ms_pCatchupZoneContainer;
	ms_pCatchupZoneContainer = profile;
	return profile;
}

// a new profile at the head of its list (no PC copy, in line in Init)
AIProfile_OpponentContainer* AIProfileManager::AddOpponentContainer(unsigned int hash)
{
	AIProfile_OpponentContainer* const profile = new AIProfile_OpponentContainer;
	profile->m_hash = hash;
	profile->m_pNext = ms_pOpponentContainer;
	ms_pOpponentContainer = profile;
	return profile;
}

// a new profile at the head of its list (no PC copy, in line in Init)
AIProfile_Opponent* AIProfileManager::AddOpponent(unsigned int hash)
{
	AIProfile_Opponent* const profile = new AIProfile_Opponent;
	profile->m_hash = hash;
	profile->m_pNext = ms_pOpponent;
	ms_pOpponent = profile;
	return profile;
}

// a new profile at the head of its list (no PC copy, in line in Init)
AIProfile_CatchupSegment* AIProfileManager::AddCatchupSegment(unsigned int hash)
{
	AIProfile_CatchupSegment* const profile = new AIProfile_CatchupSegment;
	profile->m_hash = hash;
	profile->m_pNext = ms_pCatchupSegment;
	ms_pCatchupSegment = profile;
	return profile;
}

// a new profile at the head of its list (no PC copy, in line in Init)
AIProfile_Game* AIProfileManager::AddGame(unsigned int hash)
{
	AIProfile_Game* const profile = new AIProfile_Game;
	profile->m_hash = hash;
	profile->m_pNext = ms_pGame;
	ms_pGame = profile;
	return profile;
}

// a new profile at the head of its list (no PC copy, in line in Init)
AIProfile_CatchupZone* AIProfileManager::AddCatchupZone(unsigned int hash)
{
	AIProfile_CatchupZone* const profile = new AIProfile_CatchupZone;
	profile->m_hash = hash;
	profile->m_pNext = ms_pCatchupZone;
	ms_pCatchupZone = profile;
	return profile;
}

void AIProfileManager::GetProjectileAimingSetup(ProjectileAimingSetup* setup, const char* weapon, const char* direction, Column* column)
{
	SlStringT<char> name;
	name.Sprintf("%sMinDistFire%s", weapon, direction);
	setup->m_minDistFire = column->GetFloat(name.AsChar(), setup->m_minDistFire);
	name.Sprintf("%sMaxDistFire%s", weapon, direction);
	setup->m_maxDistFire = column->GetFloat(name.AsChar(), setup->m_maxDistFire);
	name.Sprintf("%sMinMissDist%s", weapon, direction);
	setup->m_minMissDist = column->GetFloat(name.AsChar(), setup->m_minMissDist);
	name.Sprintf("%sMaxMissDist%s", weapon, direction);
	setup->m_maxMissDist = column->GetFloat(name.AsChar(), setup->m_maxMissDist);
	name.Sprintf("%sHitProbabilityMinDist%s", weapon, direction);
	setup->m_hitProbabilityMinDist = column->GetFloat(name.AsChar(), setup->m_hitProbabilityMinDist);
	name.Sprintf("%sHitProbabilityMaxDist%s", weapon, direction);
	setup->m_hitProbabilityMaxDist = column->GetFloat(name.AsChar(), setup->m_hitProbabilityMaxDist);
	name.Sprintf("%sHitConeAngle%s", weapon, direction);
	setup->m_hitConeAngle = column->GetFloat(name.AsChar(), setup->m_hitConeAngle);
	name.Sprintf("%sDistanceMultiplier%s", weapon, direction);
	setup->m_distanceMultiplier = column->GetFloat(name.AsChar(), setup->m_distanceMultiplier);
	name.Sprintf("%sConeMultiplier%s", weapon, direction);
	setup->m_coneMultiplier = column->GetFloat(name.AsChar(), setup->m_coneMultiplier);
}

void AIProfileManager::Init()
{
	Worksheet* sheet = GameDatabase::m_AIProfileExcelData.GetWorksheet(Hash("HandlingProfile"));
	if (sheet == 0)
	{
		return;
	}
	unsigned int count = sheet->m_columnCount;
	for (unsigned int i = 0; i < count; ++i)
	{
		Column* const column = sheet->GetColumnByIndex(i);
		if (column == 0 || column->m_nameHash == 0 || column->m_name == 0)
		{
			continue;
		}
		AIProfile_VehicleHandling* const profile = static_cast<AIProfile_VehicleHandling*>(AddVehicleHandling(column->m_nameHash));
		strcpy(profile->m_name, column->m_name);
		profile->m_car.m_steeringTargetTime = column->GetFloat("CarSteeringTargetTime", profile->m_car.m_steeringTargetTime);
		profile->m_car.m_steeringTargetDistMin = column->GetFloat("CarSteeringTargetDistMin", profile->m_car.m_steeringTargetDistMin);
		profile->m_car.m_steeringTargetDistMax = column->GetFloat("CarSteeringTargetDistMax", profile->m_car.m_steeringTargetDistMax);
		profile->m_car.m_driftSteerMaxAngle = column->GetFloat("CarDriftSteerMaxAngle", profile->m_car.m_driftSteerMaxAngle);
		profile->m_car.m_driftSteerMaxAngleCounter = column->GetFloat("CarDriftSteerMaxAngleCounter", profile->m_car.m_driftSteerMaxAngleCounter);
		profile->m_car.m_driftSteerAngleCounterEngage = column->GetFloat("CarDriftSteerAngleCounterEngage", profile->m_car.m_driftSteerAngleCounterEngage);
		profile->m_car.m_driftOverSteerAngleEngage = column->GetFloat("CarDriftOverSteerAngleEngage", profile->m_car.m_driftOverSteerAngleEngage);
		profile->m_car.m_driftOverSteerBailTime = column->GetFloat("CarDriftOverSteerBailTime", profile->m_car.m_driftOverSteerBailTime);
		profile->m_car.m_driftOverSteerBailTrackTolerance = column->GetFloat("CarDriftOverSteerBailTrackTolerance", profile->m_car.m_driftOverSteerBailTrackTolerance);
		profile->m_car.m_driftUnderSteerAngleEngage = column->GetFloat("CarDriftUnderSteerAngleEngage", profile->m_car.m_driftUnderSteerAngleEngage);
		profile->m_boat.m_steeringTargetTime = column->GetFloat("BoatSteeringTargetTime", profile->m_boat.m_steeringTargetTime);
		profile->m_boat.m_steeringTargetDistMin = column->GetFloat("BoatSteeringTargetDistMin", profile->m_boat.m_steeringTargetDistMin);
		profile->m_boat.m_steeringTargetDistMax = column->GetFloat("BoatSteeringTargetDistMax", profile->m_boat.m_steeringTargetDistMax);
		profile->m_boat.m_driftSteerMaxAngle = column->GetFloat("BoatDriftSteerMaxAngle", profile->m_boat.m_driftSteerMaxAngle);
		profile->m_boat.m_driftSteerMaxAngleCounter = column->GetFloat("BoatDriftSteerMaxAngleCounter", profile->m_boat.m_driftSteerMaxAngleCounter);
		profile->m_boat.m_driftSteerAngleCounterEngage = column->GetFloat("BoatDriftSteerAngleCounterEngage", profile->m_boat.m_driftSteerAngleCounterEngage);
		profile->m_boat.m_driftOverSteerAngleEngage = column->GetFloat("BoatDriftOverSteerAngleEngage", profile->m_boat.m_driftOverSteerAngleEngage);
		profile->m_boat.m_driftOverSteerBailTime = column->GetFloat("BoatDriftOverSteerBailTime", profile->m_boat.m_driftOverSteerBailTime);
		profile->m_boat.m_driftOverSteerBailTrackTolerance = column->GetFloat("BoatDriftOverSteerBailTrackTolerance", profile->m_boat.m_driftOverSteerBailTrackTolerance);
		profile->m_boat.m_driftUnderSteerAngleEngage = column->GetFloat("BoatDriftUnderSteerAngleEngage", profile->m_boat.m_driftUnderSteerAngleEngage);
		profile->m_plane.m_steeringTargetTime = column->GetFloat("PlaneSteeringTargetTime", profile->m_plane.m_steeringTargetTime);
		profile->m_plane.m_steeringTargetDistMin = column->GetFloat("PlaneSteeringTargetDistMin", profile->m_plane.m_steeringTargetDistMin);
		profile->m_plane.m_steeringTargetDistMax = column->GetFloat("PlaneSteeringTargetDistMax", profile->m_plane.m_steeringTargetDistMax);
		profile->m_plane.m_driftSteerMaxAngle = column->GetFloat("PlaneDriftSteerMaxAngle", profile->m_plane.m_driftSteerMaxAngle);
		profile->m_plane.m_driftSteerMaxAngleCounter = column->GetFloat("PlaneDriftSteerMaxAngleCounter", profile->m_plane.m_driftSteerMaxAngleCounter);
		profile->m_plane.m_driftSteerAngleCounterEngage = column->GetFloat("PlaneDriftSteerAngleCounterEngage", profile->m_plane.m_driftSteerAngleCounterEngage);
		profile->m_plane.m_driftOverSteerAngleEngage = column->GetFloat("PlaneDriftOverSteerAngleEngage", profile->m_plane.m_driftOverSteerAngleEngage);
		profile->m_plane.m_driftOverSteerBailTime = column->GetFloat("PlaneDriftOverSteerBailTime", profile->m_plane.m_driftOverSteerBailTime);
		profile->m_plane.m_driftOverSteerBailTrackTolerance = column->GetFloat("PlaneDriftOverSteerBailTrackTolerance", profile->m_plane.m_driftOverSteerBailTrackTolerance);
		profile->m_plane.m_driftUnderSteerAngleEngage = column->GetFloat("PlaneDriftUnderSteerAngleEngage", profile->m_plane.m_driftUnderSteerAngleEngage);
	}

	sheet = GameDatabase::m_AIProfileExcelData.GetWorksheet(Hash("WeaponsProfile"));
	if (sheet == 0)
	{
		return;
	}
	count = sheet->m_columnCount;
	for (unsigned int i = 0; i < count; ++i)
	{
		Column* const column = sheet->GetColumnByIndex(i);
		if (column == 0 || column->m_nameHash == 0 || column->m_name == 0)
		{
			continue;
		}
		AIProfile_Weapons* const p = AddWeapons(column->m_nameHash);
		strcpy(p->m_name, column->m_name);
		p->m_aiLaunchCoolDownTime = column->GetFloat("AILaunchCoolDownTime", 5.0f);
		p->m_humanLaunchCoolDownTime = column->GetFloat("HumanLaunchCoolDownTime", 10.0f);
		p->m_aiHitCoolDownTime = column->GetFloat("AIHitCoolDownTime", 5.0f);
		p->m_humanHitCoolDownTime = column->GetFloat("HumanHitCoolDownTime", 10.0f);
		p->m_canTargetAI = column->GetInt("CanTargetAI", 1);
		p->m_canTargetHumans = column->GetInt("CanTargetHumans", 1);
		p->m_nonHomingMissile.m_minTimeBeforeUse = column->GetFloat("NonHomingMissileMinTimeBeforeUse", 0.0f);
		p->m_nonHomingMissile.m_maxTimeBeforeUse = column->GetFloat("NonHomingMissileMaxTimeBeforeUse", 0.0f);
		p->m_nonHomingMissile.m_aggroMultiplier = column->GetFloat("NonHomingMissileAggroMultiplier", 0.0f);
		p->m_nonHomingMissile.m_defensiveSkill = column->GetFloat("NonHomingMissileDefensiveSkill", 0.5f);
		GetProjectileAimingSetup(&p->m_nonHomingMissile.m_forwards, "NonHomingMissile", "Forwards", column);
		GetProjectileAimingSetup(&p->m_nonHomingMissile.m_backwards, "NonHomingMissile", "Backwards", column);
		p->m_firework.m_minTimeBeforeUse = column->GetFloat("FireworkMinTimeBeforeUse", 0.0f);
		p->m_firework.m_maxTimeBeforeUse = column->GetFloat("FireworkMaxTimeBeforeUse", 0.0f);
		p->m_firework.m_aggroMultiplier = column->GetFloat("FireworkAggroMultiplier", 0.0f);
		p->m_firework.m_defensiveSkill = column->GetFloat("FireworkDefensiveSkill", 0.5f);
		GetProjectileAimingSetup(&p->m_firework.m_forwards, "Firework", "Forwards", column);
		GetProjectileAimingSetup(&p->m_firework.m_backwards, "Firework", "Backwards", column);
		p->m_homingMissile.m_minTimeBeforeUse = column->GetFloat("HomingMissileMinTimeBeforeUse", 0.0f);
		p->m_homingMissile.m_maxTimeBeforeUse = column->GetFloat("HomingMissileMaxTimeBeforeUse", 0.0f);
		p->m_homingMissile.m_aggroMultiplier = column->GetFloat("HomingMissileAggroMultiplier", 0.0f);
		p->m_homingMissile.m_defensiveSkill = column->GetFloat("HomingMissileDefensiveSkill", 0.5f);
		GetProjectileAimingSetup(&p->m_homingMissile.m_forwards, "HomingMissile", "Forwards", column);
		GetProjectileAimingSetup(&p->m_homingMissile.m_backwards, "HomingMissile", "Backwards", column);
		// the UFO's times are read from the homing missile's cells.
		p->m_ufo.m_minTimeBeforeUse = column->GetFloat("HomingMissileMinTimeBeforeUse", 0.0f);
		p->m_ufo.m_maxTimeBeforeUse = column->GetFloat("HomingMissileMaxTimeBeforeUse", 0.0f);
		p->m_ufo.m_aggroMultiplier = column->GetFloat("UFOAggroMultiplier", 0.0f);
		p->m_ufo.m_defensiveSkill = column->GetFloat("UFODefensiveSkill", 0.5f);
		GetProjectileAimingSetup(&p->m_ufo.m_forwards, "UFO", "Forwards", column);
		GetProjectileAimingSetup(&p->m_ufo.m_backwards, "UFO", "Backwards", column);
		p->m_mine.m_minTimeBeforeUse = column->GetFloat("MineMinTimeBeforeUse", 0.0f);
		p->m_mine.m_maxTimeBeforeUse = column->GetFloat("MineMaxTimeBeforeUse", 0.0f);
		p->m_mine.m_maxDropDistanceFromRacingLine = column->GetFloat("MineMaxDropDistanceFromRacingLine", 0.0f);
		p->m_mine.m_minDropDistanceFromRacingLine = column->GetFloat("MineMinDropDistanceFromRacingLine", 0.0f);
		p->m_mine.m_aggroMultiplier = column->GetFloat("MineAggroMultiplier", 0.0f);
		p->m_mine.m_onlyUseWhenBehindTargetDistance = column->GetInt("MineOnlyUseWhenBehindTargetDistance", 0);
		p->m_mine.m_defensiveSkill = column->GetFloat("MineDefensiveSkill", 0.5f);
		p->m_mine.m_boostProbabilityDrop = column->GetFloat("BoostProbabilityDrop", 0.6f);
		p->m_mine.m_weaponPodProbabilityDrop = column->GetFloat("WeaponPodProbabilityDrop", 0.4f);
		p->m_mine.m_transformGateProbabilityDrop = column->GetFloat("TransformGateProbabilityDrop", 0.3f);
		GetProjectileAimingSetup(&p->m_mine.m_forwards, "Mine", "Forwards", column);
		p->m_shieldMinTimeBeforeUse = column->GetFloat("ShieldMinTimeBeforeUse", 0.0f);
		p->m_shieldMaxTimeBeforeUse = column->GetFloat("ShieldMaxTimeBeforeUse", 0.0f);
		p->m_shieldUseProbabilityWhenTargeted = column->GetFloat("ShieldUseProbabilityWhenTargeted", 0.0f);
		p->m_shieldMinCarsForUse = column->GetInt("ShieldMinCarsForUse", 0);
		p->m_shieldMaxCarsForUse = column->GetInt("ShieldMaxCarsForUse", 0);
		p->m_shieldUseProbabilityMinCars = column->GetFloat("ShiledUseProbabilityMinCars", 0.0f);
		p->m_shieldUseProbabilityMaxCars = column->GetFloat("ShieldUseProbabilityMaxCars", 0.0f);
		p->m_shieldUseOtherCarsMaxDist = column->GetFloat("ShieldUseOtherCarsMaxDist", 0.0f);
		p->m_shieldDefensiveSkill = column->GetFloat("ShieldDefensiveSkill", 0.5f);
		p->m_boostMinTimeBeforeUse = column->GetFloat("BoostMinTimeBeforeUse", 0.0f);
		p->m_boostMaxTimeBeforeUse = column->GetFloat("BoostMaxTimeBeforeUse", 0.0f);
		p->m_boostOnlyUseWhenBehindTargetDistance = column->GetInt("BoostOnlyUseWhenBehindTargetDistance", 0);
		p->m_boostDefensiveSkill = column->GetFloat("BoostDefensiveSkill", 0.5f);
		p->m_flippyMissile.m_minTimeBeforeUse = column->GetFloat("FlippyMissileMinTimeBeforeUse", 0.0f);
		p->m_flippyMissile.m_maxTimeBeforeUse = column->GetFloat("FlippyMissileMaxTimeBeforeUse", 0.0f);
		p->m_flippyMissile.m_aggroMultiplier = column->GetFloat("FlippyMissileAggroMultiplier", 0.0f);
		p->m_flippyMissile.m_defensiveSkill = column->GetFloat("FlippyMissileDefensiveSkill", 0.5f);
		GetProjectileAimingSetup(&p->m_flippyMissile.m_forwards, "FlippyMissile", "Forwards", column);
		GetProjectileAimingSetup(&p->m_flippyMissile.m_backwards, "FlippyMissile", "Backwards", column);
		p->m_blastMinTimeBeforeUse = column->GetFloat("BlastMinTimeBeforeUse", 0.0f);
		p->m_blastMaxTimeBeforeUse = column->GetFloat("BlastMaxTimeBeforeUse", 0.0f);
		p->m_blastMinCarsForUse = column->GetInt("BlastMinCarsForUse", 0);
		p->m_blastMaxCarsForUse = column->GetInt("BlastMaxCarsForUse", 0);
		// the shield's misspelt cell.
		p->m_blastUseProbabilityMinCars = column->GetFloat("ShiledUseProbabilityMinCars", 0.0f);
		p->m_blastUseProbabilityMaxCars = column->GetFloat("BlastUseProbabilityMaxCars", 0.0f);
		p->m_blastUseCarDistance = column->GetFloat("BlastUseCarDistance", 100.0f);
		p->m_blastDefensiveSkill = column->GetFloat("BlastDefensiveSkill", 0.5f);
		p->m_beesMinTimeBeforeUse = column->GetFloat("BeesMinTimeBeforeUse", 0.0f);
		p->m_beesMaxTimeBeforeUse = column->GetFloat("BeesMaxTimeBeforeUse", 0.0f);
		p->m_beesDefensiveSkill = column->GetFloat("BeesDefensiveSkill", 0.5f);
		p->m_beesAttackFirstPlaceProbability = column->GetFloat("BeesAttackFirstPlaceProbability", 0.5f);
	}

	sheet = GameDatabase::m_AIProfileExcelData.GetWorksheet(Hash("AbilitiesProfile"));
	if (sheet == 0)
	{
		return;
	}
	count = sheet->m_columnCount;
	for (unsigned int i = 0; i < count; ++i)
	{
		Column* const column = sheet->GetColumnByIndex(i);
		if (column == 0 || column->m_nameHash == 0 || column->m_name == 0)
		{
			continue;
		}
		AIProfile_Abilities* const p = static_cast<AIProfile_Abilities*>(AddAbilities(column->m_nameHash));
		strcpy(p->m_name, column->m_name);
		p->m_abilityBlocking = column->GetFloat("AbilityBlocking", 0.0f);
		p->m_abilitySideSwipe = column->GetFloat("AbilitySideSwipe", 0.0f);
		p->m_abilitySlipStream = column->GetFloat("AbilitySlipStream", 0.0f);
		p->m_abilityDrift = column->GetFloat("AbilityDrift", 0.0f);
		p->m_flippyMinSteeringError = column->GetFloat("FlippyMinSteeringError", 0.9f);
		p->m_flippyMaxSteeringError = column->GetFloat("FlippyMaxSteeringError", 1.0f);
		p->m_flippySpeedMul = column->GetFloat("FlippySppedMul", 1.0f);
		p->m_flippyErrorChangeTimeMin = column->GetFloat("FlippyErrorChangeTimeMin", 0.5f);
		p->m_flippyErrorChangeTimeMax = column->GetFloat("FlippyErrorChangeTimeMax", 1.5f);
	}

	// every "...ZoneProfile..." sheet is a chain of catch-up zones
	unsigned int numSheets = GameDatabase::m_AIProfileExcelData.m_worksheetCount;
	for (unsigned int s = 0; s < numSheets; ++s)
	{
		Worksheet* const zoneSheet = GameDatabase::m_AIProfileExcelData.GetWorksheetByIndex(s);
		if (zoneSheet == 0 || strstr(zoneSheet->m_name, "ZoneProfile") == 0)
		{
			continue;
		}
		AIProfile_CatchupZoneContainer* const container = AddCatchupZoneContainer(zoneSheet->m_nameHash);
		strcpy(container->m_name, zoneSheet->m_name);
		const unsigned int numColumns = zoneSheet->m_columnCount;
		bool first = true;
		AIProfile_CatchupZone* previous = 0;
		for (unsigned int i = 0; i < numColumns; ++i)
		{
			Column* const column = zoneSheet->GetColumnByIndex(i);
			if (column == 0 || column->m_nameHash == 0 || column->m_name == 0)
			{
				continue;
			}
			AIProfile_CatchupZone* zone;
			if (previous == 0)
			{
				zone = AddCatchupZone(column->m_nameHash);
			}
			else
			{
				zone = AddCatchupZone(column->m_nameHash);
				previous->m_pNextZone = zone;
			}
			strcpy(zone->m_name, column->m_name);
			if (container->m_pFirstZone == 0)
			{
				container->m_pFirstZone = zone;
			}
			zone->m_zoneStartDistance = column->GetFloat("ZoneStartDistance", 0.0f);
			zone->m_zoneEndDistance = column->GetFloat("ZoneEndDistance", 0.0f);
			zone->m_skillBonus = column->GetFloat("SkillBonus", 0.0f);
			zone->m_maxSkill = !(column->GetFloat("MaxSkill", 0.0f) <= 0.0f) ? column->GetFloat("MaxSkill", 0.0f) : 1.0f;
			zone->m_maxTimeInZone = column->GetFloat("MaxTimeInZone", 0.0f);
			zone->m_maxVehiclesInZone = column->GetInt("MaxVehiclesInZone", 0);
			if (zone->m_zoneStartDistance < container->m_startDistance || first)
			{
				container->m_startDistance = zone->m_zoneStartDistance;
			}
			if (container->m_endDistance < zone->m_zoneEndDistance || first)
			{
				container->m_endDistance = zone->m_zoneEndDistance;
			}
			first = false;
			previous = zone;
		}
	}

	// every "...OpponentsProfile..." sheet gives eleven opponents
	numSheets = GameDatabase::m_AIProfileExcelData.m_worksheetCount;
	for (unsigned int s = 0; s < numSheets; ++s)
	{
		Worksheet* const opponentSheet = GameDatabase::m_AIProfileExcelData.GetWorksheetByIndex(s);
		if (opponentSheet == 0 || strstr(opponentSheet->m_name, "OpponentsProfile") == 0)
		{
			continue;
		}
		AIProfile_OpponentContainer* const container = AddOpponentContainer(opponentSheet->m_nameHash);
		strcpy(container->m_name, opponentSheet->m_name);
		const unsigned int numColumns = opponentSheet->m_columnCount;
		for (unsigned int slot = 0; slot < 11; ++slot)
		{
			unsigned int index = slot;
			if (numColumns <= slot)
			{
				index = slot - numColumns;
			}
			Column* const column = opponentSheet->GetColumnByIndex(index);
			if (column == 0 || column->m_nameHash == 0 || column->m_name == 0)
			{
				continue;
			}
			AIProfile_Opponent* const p = AddOpponent(column->m_nameHash);
			strcpy(p->m_name, column->m_name);
			container->m_opponents[slot] = p;
			p->m_skills[0].m_default = column->GetFloat("DefaultSkillCar", 0.0f);
			p->m_skills[0].m_min = column->GetFloat("MinSkillCar", 0.0f);
			p->m_skills[0].m_max = column->GetFloat("MaxSkillCar", 0.0f);
			p->m_skills[2].m_default = column->GetFloat("DefaultSkillBoat", 0.0f);
			p->m_skills[2].m_min = column->GetFloat("MinSkillBoat", 0.0f);
			p->m_skills[2].m_max = column->GetFloat("MaxSkillBoat", 0.0f);
			p->m_skills[1].m_default = column->GetFloat("DefaultSkillAircraft", 0.0f);
			p->m_skills[1].m_min = column->GetFloat("MinSkillAircraft", 0.0f);
			p->m_skills[1].m_max = column->GetFloat("MaxSkillAircraft", 0.0f);
			p->m_aroundHumanAheadDistance = column->GetFloat("AroundHumanAheadDistance", 30.0f);
			p->m_aroundHumanBehindDistance = column->GetFloat("AroundHumanBehindDistance", -30.0f);
			p->m_aroundHumanSkill = column->GetFloat("AroundHumanSkill", 1.1f);
			p->m_segmentType = column->GetInt("SegmentType", 0);
			p->m_racePercentageTracker = column->GetInt("RacePercentageTracker", 0);
			p->m_tolerance = column->GetFloat("Tolerance", 0.0f);
			p->m_defaultSegmentTime = column->GetFloat("DefaultSegmentTime", p->m_defaultSegmentTime);
			p->m_segmentBlendTime = column->GetFloat("SegmentBlendTime", p->m_segmentBlendTime);
			p->m_pWeapons = static_cast<AIProfile_Weapons*>(FindByHash(ms_pWeapons, column->GetInt("WeaponsProfile", 0)));
			p->m_pWeaponsAllStar = static_cast<AIProfile_Weapons*>(FindByHash(ms_pWeapons, column->GetInt("WeaponsProfileAllStar", 0)));
			p->m_startBoostFailChance = column->GetFloat("StartBoostFailChance", 0.5f);
			p->m_startBoostLevel = column->GetInt("StartBoostLevel", RandGame.genrand_u32() % 3 + 1);
			if (p->m_pWeaponsAllStar == 0 && p->m_pWeapons != 0)
			{
				p->m_pWeaponsAllStar = p->m_pWeapons;
			}
			p->m_pAbilities = static_cast<AIProfile_Abilities*>(FindByHash(ms_pAbilities, column->GetInt("AbilitiesProfile", 0)));
			p->m_targetPlayer = column->GetInt("TargetPlayer", 0);
			p->m_pZones[0] = static_cast<AIProfile_CatchupZoneContainer*>(FindByHash(ms_pCatchupZoneContainer, column->GetInt("ZoneProfileCar", 0)));
			p->m_pZones[2] = static_cast<AIProfile_CatchupZoneContainer*>(FindByHash(ms_pCatchupZoneContainer, column->GetInt("ZoneProfileBoat", 0)));
			p->m_pZones[1] = static_cast<AIProfile_CatchupZoneContainer*>(FindByHash(ms_pCatchupZoneContainer, column->GetInt("ZoneProfileAircraft", 0)));
			p->m_pickShortestRouteProbability = column->GetFloat("PickShortestRouteProbability", 0.0f);
			p->m_pickShortestRouteTime = column->GetFloat("PickShortestRouteTime", 15.0f);

			// the catch-up segments "Segment1", "Segment2", ... while the column has them
			AIProfile_CatchupSegment* previous = 0;
			unsigned int previousIndex = 0;
			char cell[128];
			sprintf(cell, "Segment%u", 1);
			if (column->GetCellType(Hash(cell)) != 0)
			{
				unsigned int n = 1;
				do
				{
					AIProfile_CatchupSegment* const segment = AddCatchupSegment(Hash(cell));
					strcpy(segment->m_name, cell);
					segment->m_distance = column->GetFloat(Hash(cell), 0.0f);
					sprintf(cell, "Segment%uTime", n);
					if (column->GetCellType(Hash(cell)) != 0)
					{
						segment->m_time = column->GetFloat(Hash(cell), 0.0f);
					}
					sprintf(cell, "Segment%uPercentage", n);
					if (column->GetCellType(Hash(cell)) != 0)
					{
						segment->m_percentage = column->GetFloat(Hash(cell), 0.0f);
					}
					sprintf(cell, "Segment%uShortestRouteProbability", n);
					if (column->GetCellType(Hash(cell)) != 0)
					{
						segment->m_shortestRouteProbability = column->GetFloat(Hash(cell), -1.0f);
					}
					segment->m_pZones[0] = 0;
					segment->m_pZones[2] = 0;
					segment->m_pZones[1] = 0;
					sprintf(cell, "Segment%uZoneProfileCar", n);
					if (column->GetCellType(Hash(cell)) != 0)
					{
						segment->m_pZones[0] = static_cast<AIProfile_CatchupZoneContainer*>(FindByHash(ms_pCatchupZoneContainer, column->GetInt(cell, 0)));
					}
					sprintf(cell, "Segment%uZoneProfileBoat", n);
					if (column->GetCellType(Hash(cell)) != 0)
					{
						segment->m_pZones[2] = static_cast<AIProfile_CatchupZoneContainer*>(FindByHash(ms_pCatchupZoneContainer, column->GetInt(cell, 0)));
					}
					sprintf(cell, "Segment%uZoneProfileAircraft", n);
					if (column->GetCellType(Hash(cell)) != 0)
					{
						segment->m_pZones[1] = static_cast<AIProfile_CatchupZoneContainer*>(FindByHash(ms_pCatchupZoneContainer, column->GetInt(cell, 0)));
					}
					sprintf(cell, "Segment%uZoneProfileAll", n);
					if (column->GetCellType(Hash(cell)) != 0)
					{
						segment->m_pZones[0] = static_cast<AIProfile_CatchupZoneContainer*>(FindByHash(ms_pCatchupZoneContainer, column->GetInt(cell, 0)));
						segment->m_pZones[2] = static_cast<AIProfile_CatchupZoneContainer*>(FindByHash(ms_pCatchupZoneContainer, column->GetInt(cell, 0)));
						segment->m_pZones[1] = static_cast<AIProfile_CatchupZoneContainer*>(FindByHash(ms_pCatchupZoneContainer, column->GetInt(cell, 0)));
					}
					sprintf(cell, "Segment%uWeaponsProfile", n);
					if (column->GetCellType(Hash(cell)) != 0)
					{
						segment->m_pWeapons = static_cast<AIProfile_Weapons*>(FindByHash(ms_pWeapons, column->GetInt(cell, 0)));
					}
					if (previousIndex == 0)
					{
						p->m_pFirstSegment = segment;
					}
					if (previous != 0)
					{
						previous->m_pNextSegment = segment;
					}
					previousIndex = n;
					++n;
					previous = segment;
					sprintf(cell, "Segment%u", n);
				} while (column->GetCellType(Hash(cell)) != 0);
			}
		}
	}

	sheet = GameDatabase::m_AIProfileExcelData.GetWorksheet(Hash("GameProfile"));
	if (sheet == 0)
	{
		return;
	}
	count = sheet->m_columnCount;
	for (unsigned int i = 0; i < count; ++i)
	{
		Column* const column = sheet->GetColumnByIndex(i);
		if (column == 0 || column->m_nameHash == 0 || column->m_name == 0)
		{
			continue;
		}
		AIProfile_Game* const p = AddGame(column->m_nameHash);
		strcpy(p->m_name, column->m_name);
		p->m_pOpponents = static_cast<AIProfile_OpponentContainer*>(FindByHash(ms_pOpponentContainer, column->GetInt("OpponentsProfile", 0)));
		p->m_swapRacingLineTimeMin = column->GetFloat("SwapRacingLineTimeMin", 0.0f);
		p->m_swapRacingLineTimeMax = column->GetFloat("SwapRacingLineTimeMax", 0.0f);
	}
}
