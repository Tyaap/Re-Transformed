// The scoring system's tuning statics and the per-move table, read from / written to the XML setup.
// The statics are the console build ScoringMoveSetup statics (the nested CrazyConga / Drift / Knockout /
// WiiUPursuit / Coop ones are flattened to g_ScoringMoveSetup_* here); their names are the XML
// names except debugDraw, whose static is renderDebugInfo. The move table is the console build
// scoringMoves (178 ScoringMove records); record 0, the id 0 and the id 0x4A are
// not serialised.
// The SlStringT temporaries that name the "Debug" and
// "DisplayDuration" child attributes are built and freed. Guessed: the
// move record's member names, kNumScoringMoves (ScoringMove::Move is named from the table's own move names).
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Race/Source/Frontend/AnnouncerShoutHashes.h"
#include "Libraries/Race/Source/RacingGame/ScoringMove.h"
#include "ScoringMoveSetup.h"
#include "SlPhysics/Common/SlXML.h"
#include "SlPhysics/Common/SlXMLAttribute.h"
#include "Libraries/Race/Source/VehicleAudioCarTweaks.h"
#include "Libraries/Race/Source/VehicleAudioBoatTweaks.h"
#include "Libraries/Race/Source/VehicleAudioPlaneTweaks.h"
#include "ScoringSystemSetup.h"
#include <stdio.h>
#include <new>
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "Libraries/Race/Source/WeaponFx.h"

class RacerInfo;

float ScoringMoveSetup::globalScoreMultiplier = 1.0f;                  // 0x00B86AFC
float ScoringMoveSetup::minDisplayTime = 1.0f;                         // 0x00B86BBC
float ScoringMoveSetup::maxDisplayTime = 3.0f;                       // 0x00B86C10
float ScoringMoveSetup::debugDrawPosX = 20.0f;                       // 0x00B86C14
float ScoringMoveSetup::debugDrawPosY = 400.0f;                      // 0x00B86C18
float ScoringMoveSetup::talliesDebugDrawPosX = 800.0f;               // 0x00B86C1C
float ScoringMoveSetup::talliesDebugDrawPosY = 260.0f;               // 0x00B86C20
float ScoringMoveSetup::jumpTimings[3] = { 1.5f, 2.0f, 2.5f };         // 0x00B86C24
float ScoringMoveSetup::revengeMaxTime = 3.0f;                       // 0x00B86C30
float ScoringMoveSetup::minTimeInAirForAirHit = 0.5f;                // 0x00B86C34
float ScoringMoveSetup::maxTimeForReverseHit = 5.0f;                 // 0x00B86C38
float ScoringMoveSetup::minCarScrapeDuration = 0.5f;                 // 0x00B86C3C
float ScoringMoveSetup::crashResetDuration = 0.5f;                   // 0x00B86C40
float ScoringMoveSetup::delayBetweenFirstPlaceHits = 3.0f;           // 0x00B86C44
float ScoringMoveSetup::maxTimeBetweenOvertakes = 2.0f;              // 0x00B86C48
float ScoringMoveSetup::maxTimeForPowerupHit = 5.0f;                 // 0x00B86C4C
float ScoringMoveSetup::minDistanceForLongshot = 50.0f;              // 0x00B86C50
float ScoringMoveSetup::minDistanceForReverseLongshot = 35.0f;       // 0x00B86C54
float ScoringMoveSetup::firstPlace1Timer = 15.0f;                    // 0x00B86C58
float ScoringMoveSetup::firstPlace2Timer = 30.0f;                    // 0x00B86C5C
float ScoringMoveSetup::firstPlace3Timer = 60.0f;                    // 0x00B86C60
unsigned int ScoringMoveSetup::minPlayersHitWithSwarm1 = 1;          // 0x00B86C64
unsigned int ScoringMoveSetup::minPlayersHitWithSwarm2 = 2;          // 0x00B86C68
unsigned int ScoringMoveSetup::minPlayersHitWithSwarm3 = 3;          // 0x00B86C6C
float ScoringMoveSetup::minBoostChainTimer1 = 5.0f;                  // 0x00B86C70
float ScoringMoveSetup::minBoostChainTimer2 = 8.0f;                  // 0x00B86C74
float ScoringMoveSetup::maxTimeBetweenStuntCombos = 3.0f;            // 0x00B86C78
unsigned int ScoringMoveSetup::minStuntsForCombo2 = 2;               // 0x00B86C7C
unsigned int ScoringMoveSetup::minStuntsForCombo3 = 3;               // 0x00B86C80
unsigned int ScoringMoveSetup::minPlayersHitWithBomb1 = 1;           // 0x00B86C84
unsigned int ScoringMoveSetup::minPlayersHitWithBlast1 = 1;          // 0x00B86C88
unsigned int ScoringMoveSetup::minPlayersHitWithBlast2 = 2;          // 0x00B86C8C
unsigned int ScoringMoveSetup::minPlayersHitWithBlast3 = 3;          // 0x00B86C90
unsigned int ScoringMoveSetup::minPlayersOvertakenWithBoost1 = 1;    // 0x00B86C94
unsigned int ScoringMoveSetup::minPlayersOvertakenWithBoost2 = 2;    // 0x00B86C98
unsigned int ScoringMoveSetup::minPlayersOvertakenWithBoost3 = 3;    // 0x00B86C9C
unsigned int ScoringMoveSetup::minPlayersOvertakenWithDrift1 = 1;    // 0x00B86CA0  (name guessed)
unsigned int ScoringMoveSetup::minPlayersOvertakenWithDrift2 = 2;    // 0x00B86CA4  (name guessed)
unsigned int ScoringMoveSetup::minPlayersOvertakenWithDrift3 = 3;    // 0x00B86CA8  (name guessed)
float ScoringMoveSetup::maxTimeForOvertakeRecovery = 1.0f;           // 0x00B86CAC
float ScoringMoveSetup::maxTimeBetweenAbsorbAndPayback = 2.5f;       // 0x00B86CB0
float ScoringMoveSetup::minDistanceAfterSwarmToEvade = 15.0f;        // 0x00B86CB8
float ScoringMoveSetup::Drift::minTimeBonusForDrift1 = 1.0f;                // 0x00B86CBC
float ScoringMoveSetup::Drift::minTimeBonusForDrift2 = 3.0f;                // 0x00B86CC0
float ScoringMoveSetup::Drift::minTimeBonusForDrift3 = 5.0f;                // 0x00B86CC4
unsigned int ScoringMoveSetup::CrazyConga::minDancersReturnedForGood = 2;        // 0x00B86CC8
unsigned int ScoringMoveSetup::CrazyConga::minDancersReturnedForGreat = 6;       // 0x00B86CCC
unsigned int ScoringMoveSetup::CrazyConga::minDancersReturnedForAwesome = 0xB;   // 0x00B86CD0
float ScoringMoveSetup::Knockout::maxTimeForLatePass = 5.0f;                   // 0x00B86CD4
float ScoringMoveSetup::WiiUPursuit::maxTimeToClassifyAsMultiKill = 0.5f;         // 0x00B86CD8
unsigned int ScoringMoveSetup::WiiUPursuit::minLivesToGetUntouched = 0xA;         // 0x00B86CDC
float ScoringMoveSetup::Coop::maxDistanceForStickTogether = 50.0f;            // 0x00B86CE0
unsigned int ScoringMoveSetup::renderDebugInfo;                             // 0x00C40398
unsigned int ScoringMoveSetup::printScoringMoveTallies;                     // 0x00C4039C
float ScoringMoveSetup::revengeMinTime;                                     // 0x00C403A0
float ScoringMoveSetup::minBoatScrapeDuration;                              // 0x00C403A4
float ScoringMoveSetup::minPlaneScrapeDuration;                             // 0x00C403A8

namespace
{
	const int kMaxJumpLevels = 3;
	const int kNumScoringMoves = 178;
}

ScoringSystemSetup::ScoringSystemSetup(const RacerInfo* racerInfo)
	: m_racerInfo(racerInfo), m_moveSetup(racerInfo)
{
}

void ScoringMoveSetup::SerialiseStatics(SlXMLAttribute* parent, unsigned int flags)
{
	if (parent != 0)
	{
		parent->CreateChildAttribute(SlStringT<char>("Debug"));
		SlXML::AccessBool(parent, "debugDraw", &ScoringMoveSetup::renderDebugInfo, flags);
		SlXML::AccessF32(parent, "debugDrawPosX", &ScoringMoveSetup::debugDrawPosX, flags, 0.0f, 1000.0f, 1.0f);
		SlXML::AccessF32(parent, "debugDrawPosY", &ScoringMoveSetup::debugDrawPosY, flags, 0.0f, 1000.0f, 1.0f);
		SlXML::AccessBool(parent, "printScoringMoveTallies", &ScoringMoveSetup::printScoringMoveTallies, flags);
		SlXML::AccessF32(parent, "talliesDebugDrawPosX", &ScoringMoveSetup::talliesDebugDrawPosX, flags, 0.0f, 1000.0f, 1.0f);
		SlXML::AccessF32(parent, "talliesDebugDrawPosY", &ScoringMoveSetup::talliesDebugDrawPosY, flags, 0.0f, 1000.0f, 1.0f);
		SlXML::AccessGap(parent, "ScoreMultiplier", flags);
		SlXML::AccessF32(parent, "globalScoreMultiplier", &ScoringMoveSetup::globalScoreMultiplier, flags, 0.0f, 10.0f, 0.01f);
		parent->CreateChildAttribute(SlStringT<char>("DisplayDuration"));
		SlXML::AccessF32(parent, "minDisplayTime", &ScoringMoveSetup::minDisplayTime, flags, 0.0f, 10.0f, 0.1f);
		SlXML::AccessF32(parent, "maxDisplayTime", &ScoringMoveSetup::maxDisplayTime, flags, 0.0f, 10.0f, 0.1f);
		SlXML::AccessGap(parent, "JumpTimings", flags);
		for (int level = 0; level < kMaxJumpLevels; ++level)
		{
			char name[256];
			sprintf_s(name, sizeof(name), "JumpLevel_%d", level);
			SlXML::AccessF32(parent, name, &ScoringMoveSetup::jumpTimings[level], flags, 0.0f, 10.0f, 0.1f);
		}
		SlXML::AccessGap(parent, "Timings", flags);
		SlXML::AccessF32(parent, "revengeMinTime", &ScoringMoveSetup::revengeMinTime, flags, 0.0f, 30.0f, 0.1f);
		SlXML::AccessF32(parent, "revengeMaxTime", &ScoringMoveSetup::revengeMaxTime, flags, 0.0f, 30.0f, 0.1f);
		SlXML::AccessF32(parent, "minTimeInAirForAirHit", &ScoringMoveSetup::minTimeInAirForAirHit, flags, 0.0f, 10.0f, 0.1f);
		SlXML::AccessF32(parent, "maxTimeForReverseHit", &ScoringMoveSetup::maxTimeForReverseHit, flags, 0.0f, 10.0f, 0.1f);
		SlXML::AccessF32(parent, "minCarScrapeDuration", &ScoringMoveSetup::minCarScrapeDuration, flags, 0.0f, 10.0f, 0.1f);
		SlXML::AccessF32(parent, "minBoatScrapeDuration", &ScoringMoveSetup::minBoatScrapeDuration, flags, 0.0f, 10.0f, 0.1f);
		SlXML::AccessF32(parent, "minPlaneScrapeDuration", &ScoringMoveSetup::minPlaneScrapeDuration, flags, 0.0f, 10.0f, 0.1f);
		SlXML::AccessF32(parent, "crashResetDuration", &ScoringMoveSetup::crashResetDuration, flags, 0.0f, 10.0f, 0.1f);
		SlXML::AccessF32(parent, "delayBetweenFirstPlaceHits", &ScoringMoveSetup::delayBetweenFirstPlaceHits, flags, 0.0f, 30.0f, 0.1f);
		SlXML::AccessF32(parent, "maxTimeBetweenOvertakes", &ScoringMoveSetup::maxTimeBetweenOvertakes, flags, 0.0f, 30.0f, 0.1f);
		SlXML::AccessF32(parent, "maxTimeForPowerupHit", &ScoringMoveSetup::maxTimeForPowerupHit, flags, 0.0f, 30.0f, 0.1f);
		SlXML::AccessF32(parent, "minBoostChainTimer1", &ScoringMoveSetup::minBoostChainTimer1, flags, 1.0f, 120.0f, 1.0f);
		SlXML::AccessF32(parent, "minBoostChainTimer2", &ScoringMoveSetup::minBoostChainTimer2, flags, 1.0f, 120.0f, 1.0f);
		SlXML::AccessF32(parent, "firstPlace1Timer", &ScoringMoveSetup::firstPlace1Timer, flags, 1.0f, 120.0f, 1.0f);
		SlXML::AccessF32(parent, "firstPlace2Timer", &ScoringMoveSetup::firstPlace2Timer, flags, 1.0f, 120.0f, 1.0f);
		SlXML::AccessF32(parent, "firstPlace3Timer", &ScoringMoveSetup::firstPlace3Timer, flags, 1.0f, 120.0f, 1.0f);
		SlXML::AccessF32(parent, "maxTimeBetweenStuntCombos", &ScoringMoveSetup::maxTimeBetweenStuntCombos, flags, 1.0f, 30.0f, 0.1f);
		SlXML::AccessU32(parent, "minStuntsForCombo2", &ScoringMoveSetup::minStuntsForCombo2, flags, 1, 10);
		SlXML::AccessU32(parent, "minStuntsForCombo3", &ScoringMoveSetup::minStuntsForCombo3, flags, 1, 10);
		SlXML::AccessF32(parent, "maxTimeForOvertakeRecovery", &ScoringMoveSetup::maxTimeForOvertakeRecovery, flags, 0.1f, 10.0f, 0.1f);
		SlXML::AccessF32(parent, "maxTimeBetweenAbsorbAndPayback", &ScoringMoveSetup::maxTimeBetweenAbsorbAndPayback, flags, 0.1f, 10.0f, 0.1f);
		SlXML::AccessGap(parent, "Misc", flags);
		SlXML::AccessF32(parent, "minDistanceForLongshot", &ScoringMoveSetup::minDistanceForLongshot, flags, 1.0f, 100.0f, 0.5f);
		SlXML::AccessF32(parent, "minDistanceForReverseLongshot", &ScoringMoveSetup::minDistanceForReverseLongshot, flags, 1.0f, 100.0f, 0.5f);
		SlXML::AccessGap(parent, "Weapons", flags);
		SlXML::AccessU32(parent, "minPlayersHitWithSwarm1", &ScoringMoveSetup::minPlayersHitWithSwarm1, flags, 1, 10);
		SlXML::AccessU32(parent, "minPlayersHitWithSwarm2", &ScoringMoveSetup::minPlayersHitWithSwarm2, flags, 1, 10);
		SlXML::AccessU32(parent, "minPlayersHitWithSwarm3", &ScoringMoveSetup::minPlayersHitWithSwarm3, flags, 1, 10);
		SlXML::AccessU32(parent, "minPlayersHitWithBomb1", &ScoringMoveSetup::minPlayersHitWithBomb1, flags, 1, 10);
		SlXML::AccessU32(parent, "minPlayersHitWithBlast1", &ScoringMoveSetup::minPlayersHitWithBlast1, flags, 1, 10);
		SlXML::AccessU32(parent, "minPlayersHitWithBlast2", &ScoringMoveSetup::minPlayersHitWithBlast2, flags, 1, 10);
		SlXML::AccessU32(parent, "minPlayersHitWithBlast3", &ScoringMoveSetup::minPlayersHitWithBlast3, flags, 1, 10);
		SlXML::AccessU32(parent, "minPlayersOvertakenWithBoost1", &ScoringMoveSetup::minPlayersOvertakenWithBoost1, flags, 1, 10);
		SlXML::AccessU32(parent, "minPlayersOvertakenWithBoost2", &ScoringMoveSetup::minPlayersOvertakenWithBoost2, flags, 1, 10);
		SlXML::AccessU32(parent, "minPlayersOvertakenWithBoost3", &ScoringMoveSetup::minPlayersOvertakenWithBoost3, flags, 1, 10);
		SlXML::AccessF32(parent, "minDistanceAfterSwarmToEvade", &ScoringMoveSetup::minDistanceAfterSwarmToEvade, flags, 1.0f, 100.0f, 0.1f);
		SlXML::AccessGap(parent, "CrazyConga", flags);
		SlXML::AccessU32(parent, "minDancersReturnedForGood", &ScoringMoveSetup::CrazyConga::minDancersReturnedForGood, flags, 1, 20);
		SlXML::AccessU32(parent, "minDancersReturnedForGreat", &ScoringMoveSetup::CrazyConga::minDancersReturnedForGreat, flags, 1, 20);
		SlXML::AccessU32(parent, "minDancersReturnedForAwesome", &ScoringMoveSetup::CrazyConga::minDancersReturnedForAwesome, flags, 1, 20);
		SlXML::AccessGap(parent, "DriftChallenge", flags);
		SlXML::AccessF32(parent, "minTimeBonusForDrift1", &ScoringMoveSetup::Drift::minTimeBonusForDrift1, flags, 1.0f, 100.0f, 0.1f);
		SlXML::AccessF32(parent, "minTimeBonusForDrift2", &ScoringMoveSetup::Drift::minTimeBonusForDrift2, flags, 1.0f, 100.0f, 0.1f);
		SlXML::AccessF32(parent, "minTimeBonusForDrift3", &ScoringMoveSetup::Drift::minTimeBonusForDrift3, flags, 1.0f, 100.0f, 0.1f);
		SlXML::AccessGap(parent, "Knockout", flags);
		SlXML::AccessF32(parent, "maxTimeForLatePass", &ScoringMoveSetup::Knockout::maxTimeForLatePass, flags, 0.0f, 100.0f, 0.1f);
		SlXML::AccessGap(parent, "WiiUPursuit", flags);
		SlXML::AccessF32(parent, "maxTimeToClassifyAsMultiKill", &ScoringMoveSetup::WiiUPursuit::maxTimeToClassifyAsMultiKill, flags, 0.0f, 100.0f, 0.1f);
		SlXML::AccessU32(parent, "minLivesToGetUntouched", &ScoringMoveSetup::WiiUPursuit::minLivesToGetUntouched, flags, 1, 20);
		SlXML::AccessGap(parent, "Coop", flags);
		SlXML::AccessF32(parent, "maxDistanceForStickTogether", &ScoringMoveSetup::Coop::maxDistanceForStickTogether, flags, 0.0f, 500.0f, 0.1f);
		SlXMLAttribute* group = SlXML::AccessAttribute(parent, "MoveVO", flags, 1);
		SlXML::AccessGap(group, "MoveVO", flags);
		for (int i = 1; i < kNumScoringMoves; ++i)
		{
			ScoringMove& move = scoringMoves[i];
			if (move.m_id != ScoringMove::kMove_ALLSTAR_MEDAL && move.m_id != 0)
			{
				SlXML::AccessBool(group, move.m_name, &move.m_shoutByLevel, flags);
			}
		}
		group = SlXML::AccessAttribute(parent, "MoveScores", flags, 1);
		SlXML::AccessGap(group, "MoveScores", flags);
		for (int i = 1; i < kNumScoringMoves; ++i)
		{
			ScoringMove& move = scoringMoves[i];
			if (move.m_id != ScoringMove::kMove_ALLSTAR_MEDAL && move.m_id != 0)
			{
				SlXML::AccessS32(group, move.m_name, &move.m_score, flags, 0, 1000);
			}
		}
		group = SlXML::AccessAttribute(parent, "MoveLevels", flags, 1);
		SlXML::AccessGap(group, "MoveLevels", flags);
		for (int i = 1; i < kNumScoringMoves; ++i)
		{
			ScoringMove& move = scoringMoves[i];
			if (move.m_id != ScoringMove::kMove_ALLSTAR_MEDAL && move.m_id != 0)
			{
				SlXML::AccessU32(group, move.m_name, &move.m_level, flags, 0, 2);
			}
		}
		group = SlXML::AccessAttribute(parent, "AllStarValues", flags, 1);
		SlXML::AccessGap(group, "AllStarValues", flags);
		for (int i = 1; i < kNumScoringMoves; ++i)
		{
			ScoringMove& move = scoringMoves[i];
			if (move.m_id != ScoringMove::kMove_ALLSTAR_MEDAL && move.m_id != 0)
			{
				SlXML::AccessU32(group, move.m_name, &move.m_allStarValue, flags, 0, 10);
			}
		}
	}
}

const int ScoringMoveSetup::MaxJumpLevels = 3;          // 0x00A19F2C  (3)

// zero-initialised data of this file (formerly mirrored from the executable)
unsigned int g_OnReloadHash = SlStringIdHash<9>::Calc("OnReload", kFnvOffsetBasis);                                              // 0x00C40334

// The move table's dynamic initializer: every record built in place with its move, score, name,
// text, level, enabled flag, total, audience event, all-star value, shout and shout-by-level flag
// (the records have no destructor to register).
ScoringMove ScoringMoveSetup::scoringMoves[178] =
{
	ScoringMove(0, 0, 0, 0, 0, 0, 1, 32, 0, 0, 0),
	ScoringMove(1, 20, "MACHINE_GUN_HIT", "Machine Gun Hit", 1, 0, 0, 29, 0, HASH_Scoring_Level2, 0),
	ScoringMove(2, 20, "POWERUP_BLAST", "Blast Hit!", 0, 1, 0, 28, 0, HASH_Race_L2_Combo, 0),
	ScoringMove(3, 50, "POWERUP_BLAST_DOUBLE", "Double Blast!", 1, 1, 0, 29, 0, HASH_Race_L2_Blast, 0),
	ScoringMove(4, 100, "POWERUP_BLAST_TRIPLE", "Triple Blast!", 2, 1, 0, 30, 1, HASH_Race_L3_Blast, 0),
	ScoringMove(5, 10, "POWERUP_BOOST_OVERTAKE_1", "Good Boost!", 0, 1, 1, 32, 0, 0, 0),
	ScoringMove(6, 20, "POWERUP_BOOST_OVERTAKE_2", "Great Boost!", 1, 1, 1, 29, 0, HASH_Race_L2_Boost, 0),
	ScoringMove(7, 50, "POWERUP_BOOST_OVERTAKE_3", "Awesome Boost!", 2, 1, 1, 30, 1, HASH_Race_L3_Boost, 0),
	ScoringMove(8, 20, "POWERUP_BOOST_RECOVERY", "Recovery!", 1, 1, 1, 29, 0, HASH_Race_L3_Recovery, 0),
	ScoringMove(9, 20, "1ST_PLACE_ATTACK_HIT", "Hit 1st Place", 1, 1, 0, 29, 0, 0, 1),
	ScoringMove(10, 20, "POWERUP_BOMB", "Bomb Hit", 0, 1, 0, 28, 0, 0, 0),
	ScoringMove(11, 15, "POWERUP_BOMB_FORWARD", "Blowfish Hotshot!", 2, 1, 0, 30, 1, HASH_Scoring_Level3, 0),
	ScoringMove(12, 10, "POWERUP_CLEANBOOST", "Clean Boost", 0, 1, 1, 32, 0, 0, 0),
	ScoringMove(13, 10, "POWERUP_HOMINGWEAPON", "Homing Weapon Hit", 0, 1, 0, 32, 0, 0, 0),
	ScoringMove(14, 50, "POWERUP_ICECANNON_FULLYSHOT", "Freeze!", 1, 1, 0, 29, 0, HASH_Race_L2_Freeze, 0),
	ScoringMove(15, 25, "POWERUP_ICECANNON_SCATTERSHOT", "Scatter Shot!", 1, 1, 0, 29, 0, HASH_Race_L2_ScatterShot, 0),
	ScoringMove(16, 5, "POWERUP_ICECANNON_HIT", "Ice Cannon Hit!", 0, 1, 0, 32, 0, 0, 0),
	ScoringMove(17, 10, "POWERUP_BEES_HIT", "Swarm Hit!", 0, 1, 0, 28, 0, 0, 0),
	ScoringMove(18, 50, "POWERUP_BEES_DOUBLE", "Double Swarm", 1, 1, 0, 29, 0, HASH_Race_L2_Swarm, 0),
	ScoringMove(19, 75, "POWERUP_BEES_TRIPLE", "Triple Swarm", 2, 1, 0, 30, 1, HASH_Race_L3_Swarm, 0),
	ScoringMove(20, 50, "POWERUP_FLIPPY_SURVIVED", "Survived Flippy!", 1, 1, 1, 29, 0, HASH_Race_L2_SurvivedFlippy, 0),
	ScoringMove(21, 50, "POWERUP_SHIELD_PAYBACK", "Payback!", 1, 1, 0, 29, 0, HASH_Race_L2_Payback, 0),
	ScoringMove(22, 20, "POWERUP_SKILLSHOT_BLINDFIRE", "Blind Fire", 1, 1, 0, 29, 0, HASH_Scoring_Level2, 0),
	ScoringMove(23, 50, "POWERUP_SKILLSHOT_LONGREVERSE", "Reverse Long Shot", 2, 1, 0, 30, 1, HASH_Race_L3_ReverseLongShot, 0),
	ScoringMove(24, 50, "POWERUP_SKILLSHOT_LONGSHOT", "Long Shot", 2, 1, 0, 30, 1, HASH_Race_L3_LongShot, 0),
	ScoringMove(25, 10, "POWERUP_WARP_HIT", "Warp Speed", 1, 1, 0, 29, 0, HASH_Scoring_Level2, 0),
	ScoringMove(26, 15, "POWERUP_WARP_STEAL", "Warp Steal", 1, 1, 0, 29, 0, HASH_Race_L2_WarpSteal, 0),
	ScoringMove(27, 15, "POWERUP_WARP_TRIPLE", "Triple UFO Hit!", 1, 1, 0, 29, 0, HASH_Scoring_Level2, 0),
	ScoringMove(28, 15, "POWERUP_FIREWORK_HIT", "Firework Hit!", 1, 1, 0, 32, 0, HASH_Scoring_Level2, 0),
	ScoringMove(29, 50, "RACE_FIRSTPLACE", "1st Place!", 1, 1, 1, 29, 0, HASH_Race_L2_1st, 0),
	ScoringMove(30, 35, "RACE_SECONDPLACE", "2nd Place!", 0, 1, 1, 28, 0, 0, 0),
	ScoringMove(31, 25, "RACE_THIRDPLACE", "3rd Place!", 0, 1, 1, 28, 0, 0, 0),
	ScoringMove(32, 60, "RACE_FIRSTPLACE_1", "Owning the Race!", 2, 1, 1, 30, 1, HASH_Race_L2_OwningTheRace, 0),
	ScoringMove(33, 75, "RACE_FIRSTPLACE_2", "Ruling the Race!", 2, 1, 1, 30, 1, HASH_Race_L3_Ruling, 0),
	ScoringMove(34, 100, "RACE_FIRSTPLACE_3", "Dominating!", 2, 1, 1, 30, 1, HASH_Race_L3_Dominating, 0),
	ScoringMove(35, 10, "RACE_OVERTAKE", "Overtake", 0, 1, 1, 32, 0, 0, 0),
	ScoringMove(36, 15, "RACE_OVERTAKE_DRIFTOVERTAKE", "Drift Overtake", 0, 0, 1, 28, 0, 0, 0),
	ScoringMove(37, 50, "RACE_OVERTAKE_SUPERDRIFTOVERTAKE", "Super Drift Overtake", 1, 0, 1, 29, 0, HASH_Race_L3_SuperDriftOvertake, 0),
	ScoringMove(38, 100, "RACE_OVERTAKE_MEGADRIFTOVERTAKE", "Mega Drift Overtake", 2, 0, 1, 30, 1, HASH_Race_L3_MegaDriftOvertake, 0),
	ScoringMove(39, 20, "SKILLSHOT_AIRHIT", "Air Hit", 1, 1, 0, 29, 0, HASH_Race_L2_AirShot, 0),
	ScoringMove(40, 10, "SKILLSHOT_POWERUPHIT", "Defender", 0, 1, 0, 29, 0, 0, 0),
	ScoringMove(41, 10, "SKILLSHOT_DRIFTHIT", "Drift Hit", 0, 1, 0, 28, 0, HASH_Race_L2_DriftHit, 0),
	ScoringMove(42, 10, "SKILLSHOT_REVERSEHIT", "Reverse Hit", 0, 1, 0, 28, 0, 0, 0),
	ScoringMove(43, 10, "TECHNICAL_DRIFT_1", "Drift Level 1", 0, 1, 1, 32, 0, 0, 0),
	ScoringMove(44, 10, "TECHNICAL_DRIFT_2", "Drift Level 2", 0, 1, 1, 32, 0, 0, 0),
	ScoringMove(45, 20, "TECHNICAL_DRIFT_3", "Drift Level 3", 1, 1, 1, 32, 0, 0, 0),
	ScoringMove(46, 40, "TECHNICAL_CLEANLAP", "Clean Lap", 2, 1, 1, 30, 1, HASH_Race_L3_CleanLap, 0),
	ScoringMove(47, 20, "TECHNICAL_BLOCKED", "Blocked!", 1, 1, 0, 29, 0, HASH_Weapon_Block, 0),
	ScoringMove(48, 40, "TECHNICAL_EVADED", "Evaded!", 2, 1, 1, 30, 1, HASH_Weapon_Evade, 0),
	ScoringMove(49, 40, "TECHNICAL_CAUGHT_WEAPON", "Nice Catch!", 2, 1, 1, 30, 1, HASH_Scoring_Level2, 0),
	ScoringMove(50, 40, "TECHNICAL_SUPER_PICKUP", "Super Pickup!", 2, 1, 1, 30, 1, HASH_Weapon_SuperPickUp, 0),
	ScoringMove(51, 25, "TECHNICAL_EVADE_BOOST", "Boost Escape!", 0, 1, 1, 29, 0, HASH_Race_L2_BoostEscape, 0),
	ScoringMove(52, 10, "TECHNICAL_SWITCHDRIFT", "Switch-Drift!", 0, 1, 1, 32, 0, 0, 0),
	ScoringMove(53, 25, "TECHNICAL_EVADE_BEES", "Evaded Swarm!", 0, 1, 1, 28, 0, HASH_Race_L2_EvadedSwarm, 0),
	ScoringMove(54, 10, "BOAT_BOOST_GATE", "Boost Gate", 0, 1, 1, 32, 0, 0, 0),
	ScoringMove(55, 10, "PLANE_BOOST_RING", "Boost Ring", 0, 1, 1, 32, 0, 0, 0),
	ScoringMove(56, 10, "TECHNICAL_JUMP_1", "Jump Level 1", 0, 1, 1, 32, 0, 0, 0),
	ScoringMove(57, 10, "TECHNICAL_JUMP_2", "Great Jump!", 0, 1, 1, 28, 0, 0, 0),
	ScoringMove(58, 20, "TECHNICAL_JUMP_3", "Super Jump!", 1, 1, 1, 29, 0, 0, 0),
	ScoringMove(59, 10, "TECHNICAL_STUNT_ROLL_1", "Barrel Roll!", 0, 1, 1, 32, 0, 0, 0),
	ScoringMove(60, 20, "TECHNICAL_STUNT_ROLL_2", "Double Roll!", 1, 1, 1, 29, 0, HASH_Race_L2_Roll, 0),
	ScoringMove(61, 40, "TECHNICAL_STUNT_ROLL_3", "Triple Roll!", 2, 1, 1, 30, 1, HASH_Race_L3_Roll, 0),
	ScoringMove(62, 150, "TECHNICAL_STUNT_ROLL_4", "Multi-Roll!", 2, 1, 1, 30, 1, HASH_Scoring_Level3, 0),
	ScoringMove(63, 10, "TECHNICAL_STUNT_FLIP_1", "Great Flip!", 0, 1, 1, 32, 0, 0, 0),
	ScoringMove(64, 20, "TECHNICAL_STUNT_FLIP_2", "Double Flip!", 1, 1, 1, 29, 0, HASH_Race_L2_Flip, 0),
	ScoringMove(65, 40, "TECHNICAL_STUNT_FLIP_3", "Triple Flip!", 2, 1, 1, 30, 1, HASH_Race_L3_Flip, 0),
	ScoringMove(66, 150, "TECHNICAL_STUNT_FLIP_4", "Multi-Flip!", 2, 1, 1, 30, 1, HASH_Scoring_Level3, 0),
	ScoringMove(67, 60, "TECHNICAL_STUNT_COMBO2", "Great Combo!", 1, 1, 1, 29, 0, HASH_Race_L2_Combo, 0),
	ScoringMove(68, 100, "TECHNICAL_STUNT_COMBO3", "Awesome Combo!", 2, 1, 1, 30, 1, HASH_Race_L3_Combo, 0),
	ScoringMove(69, 50, "TECHNICAL_STUNT_TRANSFORM", "Transform Boost!", 1, 1, 1, 29, 0, HASH_Race_L2_TransformBoost, 0),
	ScoringMove(71, 20, "ALLSTAR_OVERTAKE", "All Star Speed", 1, 0, 1, 29, 0, HASH_Scoring_Level2, 0),
	ScoringMove(70, 40, "ALLSTAR_HIT", "All Star Smash", 2, 0, 0, 30, 1, HASH_Scoring_Level3, 0),
	ScoringMove(72, 20, "ALLSTAR_OVERTAKE_X", "All Star Speed", 1, 0, 1, 29, 0, HASH_Scoring_Level2, 0),
	ScoringMove(73, 0, "ALLSTAR_DEMO_ACTIVATE", "All Star! (coming soon)", 2, 1, 1, 30, 1, HASH_Mod_AllStar, 0),
	ScoringMove(74, 100, "ALLSTAR_MEDAL", "All Star Medal", 0, 1, 1, 32, 1, 0, 0),
	ScoringMove(75, 40, "AGRESSIVE_DOUBLEBLAST", "Double Blast!", 2, 0, 0, 30, 1, HASH_Race_L2_Blast, 0),
	ScoringMove(76, 40, "AGRESSIVE_TRIPLEBLAST", "Triple Blast!", 2, 0, 0, 30, 1, HASH_Race_L3_Blast, 0),
	ScoringMove(77, 40, "AGRESSIVE_FIVEINAROW", "Five in a Row!", 2, 0, 0, 30, 1, HASH_Scoring_Level3, 0),
	ScoringMove(78, 40, "AGRESSIVE_REVENGE", "Revenge!", 2, 1, 1, 30, 1, HASH_Race_L2_Revenge, 0),
	ScoringMove(79, 50, "CHALLENGE_COMPLETE", "Challenge Complete!", 2, 1, 2, 30, 1, HASH_Race_L3_ChallengeComplete, 0),
	ScoringMove(80, -10, "CHALLENGE_FAILED", "Challenge Failed", 2, 1, 2, 30, 1, HASH_Scoring_Level3, 0),
	ScoringMove(81, 0, "TIME_ADDED", "Time Added!", 2, 1, 1, 32, 1, HASH_Scoring_Level3, 0),
	ScoringMove(82, 10, "NEAR_MISS_BOOST1", "Risk Boost!", 0, 1, 1, 28, 0, HASH_Race_RiskBoost, 0),
	ScoringMove(83, 20, "NEAR_MISS_BOOST2", "Danger Boost!", 1, 1, 1, 29, 0, HASH_Race_DangerBoost, 0),
	ScoringMove(84, 40, "NEAR_MISS_BOOST3", "Reckless Boost!", 2, 1, 1, 30, 1, HASH_Race_RecklessBoost, 0),
	ScoringMove(85, 50, "BATTLE_TAKEDOWN", "Takedown!", 1, 1, 0, 29, 0, 0, 0),
	ScoringMove(86, 100, "BATTLE_RESURECTED", "Resurrected!", 2, 1, 1, 30, 1, HASH_Battle_Resurrected, 0),
	ScoringMove(87, 100, "BATTLE_LASTMANSTANDING", "Last Man Standing!", 2, 1, 1, 30, 1, HASH_RaceEnd_OneLeft, 0),
	ScoringMove(88, 10, "BATTLE_HIT", "Enemy Hit!", 0, 1, 0, 32, 0, 0, 0),
	ScoringMove(89, 25, "BOOSTCHALLENGE_CHAIN", "Boost Chain!", 0, 1, 1, 28, 0, 0, 0),
	ScoringMove(90, 50, "BOOSTCHALLENGE_SUPERCHAIN", "Super Chain!", 1, 1, 1, 29, 0, 0, 0),
	ScoringMove(91, 75, "BOOSTCHALLENGE_LAPCOMPLETE", "Lap Complete!", 1, 0, 1, 29, 0, 0, 0),
	ScoringMove(92, 50, "BOOSTCHALLENGE_CHECKPOINT_PASSED", "Checkpoint!", 1, 1, 1, 32, 0, 0, 0),
	ScoringMove(93, 75, "CAPTURECHAO_DELIVERCHAO", "Chao Delivered!", 1, 1, 1, 30, 1, 0, 0),
	ScoringMove(94, 20, "CAPTURECHAO_DROPCHAO", "Chao Dropped!", 0, 1, 1, 28, 0, 0, 0),
	ScoringMove(95, 20, "CAPTURECHAO_GRABCHAO", "Got the Chao!", 1, 1, 1, 29, 0, 0, 0),
	ScoringMove(96, 50, "CAPTURECHAO_STEALCHAO", "Chao Steal!", 1, 1, 1, 29, 0, 0, 0),
	ScoringMove(97, 10, "CRAZYCONGA_COLLECTED", "Collected", 0, 0, 1, 28, 0, 0, 0),
	ScoringMove(98, 25, "CRAZYCONGA_GOODRETURN", "Good Return", 1, 1, 1, 29, 0, 0, 0),
	ScoringMove(99, 50, "CRAZYCONGA_GREATRETURN", "Great Return", 1, 1, 1, 29, 0, 0, 0),
	ScoringMove(100, 75, "CRAZYCONGA_AWESOMERETURN", "Awesome Return", 2, 1, 1, 30, 1, 0, 0),
	ScoringMove(101, 10, "CRAZYCONGA_BREAK", "Break!", 0, 1, 0, 28, 0, 0, 0),
	ScoringMove(102, 50, "CRAZYCONGA_STEAL", "Steal!", 0, 1, 1, 28, 0, 0, 0),
	ScoringMove(103, 10, "DRIFTCHALLENGE_TIME_BONUS_1", "Checkpoint!", 0, 1, 1, 28, 0, 0, 0),
	ScoringMove(104, 25, "DRIFTCHALLENGE_TIME_BONUS_2", "Good Checkpoint!", 0, 1, 1, 28, 0, 0, 0),
	ScoringMove(105, 50, "DRIFTCHALLENGE_TIME_BONUS_3", "Great Checkpoint!", 1, 1, 1, 29, 0, 0, 0),
	ScoringMove(106, 50, "GOLDENAXE_CAPTURED", "Captured!", 2, 0, 1, 30, 1, 0, 0),
	ScoringMove(107, 25, "GOLDENAXE_ESCAPED", "Escaped!", 1, 0, 1, 29, 0, 0, 0),
	ScoringMove(108, 75, "GOLDENAXE_LASTCHICKENSTANDING", "Last Chicken Standing!", 1, 0, 1, 30, 0, 0, 0),
	ScoringMove(109, 75, "JETSETTAG_BEATHIT", "Beat Hit!", 1, 0, 1, 29, 0, 0, 0),
	ScoringMove(110, 25, "JETSETTAG_DROPPEDCAN", "Can Dropped!", 1, 0, 1, 29, 0, 0, 0),
	ScoringMove(111, 25, "JETSETTAG_GOTCAN", "Got a Can!", 1, 0, 1, 29, 0, 0, 0),
	ScoringMove(112, 75, "JETSETTAG_TAGGED", "Tagged!", 2, 0, 1, 30, 1, 0, 0),
	ScoringMove(113, 75, "KNOCKOUT_LATEPASS", "Late Pass!", 1, 0, 1, 29, 0, 0, 0),
	ScoringMove(114, 50, "KNOCKOUT_PASSEDBOMB", "Bomb Passed!", 0, 0, 1, 28, 0, 0, 0),
	ScoringMove(115, 25, "KNOCKOUT_SAFEPASS", "Safe Pass!", 0, 0, 1, 32, 0, 0, 0),
	ScoringMove(116, 10, "MONKEYBALL_BALLHIT", "Ball Hit!", 0, 1, 1, 28, 0, 0, 0),
	ScoringMove(117, 50, "MONKEYBALL_CRUSHED", "Crushed!", 1, 1, 1, 29, 0, 0, 0),
	ScoringMove(118, 100, "MONKEYBALL_LASTMANSTANDING", "Last Man Standing!", 2, 1, 1, 30, 1, 0, 0),
	ScoringMove(119, 75, "MONKEYBALL_RESTORE", "Restored!", 2, 1, 1, 30, 1, 0, 0),
	ScoringMove(120, 15, "PURSUIT_BREAKTHROUGH", "Breaking Through!", 0, 1, 0, 28, 0, 0, 0),
	ScoringMove(121, 100, "PURSUIT_HITBADNIK", "Badnik Smashed!", 0, 1, 0, 28, 0, 0, 0),
	ScoringMove(122, 10, "PURSUIT_SURVIVEDWAVE", "Survived Wave!", 0, 0, 1, 28, 0, 0, 0),
	ScoringMove(123, 25, "RINGRACE_CLEARED", "Ring Cleared!", 0, 1, 1, 32, 0, 0, 0),
	ScoringMove(124, 50, "RINGRACE_OVERTAKE", "Overtake!", 1, 0, 1, 29, 0, 0, 0),
	ScoringMove(125, 50, "SHINOBI_CONVERTED_1", "Shinobi!", 1, 1, 1, 29, 0, 0, 0),
	ScoringMove(126, 75, "SHINOBI_CONVERTED_2", "Silent Fury!", 1, 1, 1, 29, 0, 0, 0),
	ScoringMove(127, 100, "SHINOBI_CONVERTED_3", "Ninja Master!", 2, 1, 1, 30, 1, 0, 0),
	ScoringMove(128, 75, "SHINOBI_ASSASSIN", "Assassin!", 2, 1, 1, 30, 1, 0, 0),
	ScoringMove(129, 100, "SHINOBI_LASTMANSTANDING", "Last Man Standing!", 2, 1, 1, 30, 1, 0, 0),
	ScoringMove(130, 10, "SHINOBI_HIT", "Shinobi Hit!", 0, 1, 1, 32, 0, 0, 0),
	ScoringMove(131, 10, "SOA_GUNSHIPDOWN", "Gunship Down!", 0, 0, 0, 28, 0, 0, 0),
	ScoringMove(132, 35, "SOA_CRUISERDOWN", "Cruiser Down!", 0, 0, 0, 28, 0, 0, 0),
	ScoringMove(133, 75, "SOA_IRONCLADDOWN", "Ironclad Down!", 1, 0, 0, 29, 0, 0, 0),
	ScoringMove(134, 75, "SOA_WAVECLEAR", "Wave Clear!", 0, 0, 1, 28, 0, 0, 0),
	ScoringMove(135, 25, "SOA_COLLECTOR", "Weapon Collector!", 0, 0, 1, 32, 0, 0, 0),
	ScoringMove(136, 10, "SWAG_ENEMYDOWN", "EnemyDown!", 0, 0, 0, 28, 0, 0, 0),
	ScoringMove(137, 50, "SWAG_RETURN", "Swag Returned!", 0, 0, 1, 28, 0, 0, 0),
	ScoringMove(138, 20, "SWAG_SAVED", "Swag Saved!", 0, 0, 0, 28, 0, 0, 0),
	ScoringMove(139, 75, "SWAG_WAVECLEAR", "Wave Clear!", 0, 0, 1, 28, 0, 0, 0),
	ScoringMove(140, 25, "TRAFFICATTACK_LINKBROKEN", "Link Smash!", 0, 1, 1, 28, 0, 0, 0),
	ScoringMove(141, 10, "VS_OVERTAKE", "Overtake!", 0, 1, 1, 32, 0, 0, 0),
	ScoringMove(142, 25, "VS_BEATAI", "Beat down!", 2, 1, 1, 30, 1, 0, 0),
	ScoringMove(143, 75, "VS_DOMINATED", "Dominated!", 2, 1, 1, 30, 1, 0, 0),
	ScoringMove(144, 15, "WIIUPURSUIT_ENEMYHIT", "Enemy Hit!", 0, 0, 0, 28, 0, 0, 0),
	ScoringMove(145, 40, "WIIUPURSUIT_DOUBLEHIT", "Double Hit!", 1, 0, 0, 29, 0, 0, 0),
	ScoringMove(146, 65, "WIIUPURSUIT_TRIPLEHIT", "Triple Hit!", 1, 0, 0, 29, 0, 0, 0),
	ScoringMove(147, 100, "WIIUPURSUIT_QUADRUPLEHIT", "QUADRUPLE Hit!", 2, 0, 0, 30, 1, 0, 0),
	ScoringMove(148, 200, "ENDING_BATTLE_SOLESURVIVOR", "Sole Survivor!", 3, 1, 2, 32, 0, 0, 0),
	ScoringMove(149, 200, "ENDING_BOOSTCHALLENGE_CLEAN_RACE", "Clean Race!", 3, 0, 2, 32, 0, 0, 0),
	ScoringMove(150, 25, "ENDING_BOOSTCHALLENGE_TIMEREMAINING", "Time Bonus!", 3, 1, 2, 32, 0, 0, 0),
	ScoringMove(151, 200, "ENDING_CAPTRUETHECHAO_PERFECTWIN", "Perfect Win!", 3, 1, 2, 32, 0, 0, 0),
	ScoringMove(152, 200, "ENDING_CRAZYCONGA_BESTCOMBO", "Best Combo", 3, 1, 2, 32, 0, 0, 0),
	ScoringMove(153, 200, "ENDING_DIFTCHALLENGE_PERFECTDRIFT", "Perfect Drift Score", 3, 1, 2, 32, 0, 0, 0),
	ScoringMove(154, 200, "ENDING_GOLDENAXE_CAUGHTTHEMALL", "Caught Them All", 3, 0, 2, 32, 0, 0, 0),
	ScoringMove(155, 200, "ENDING_GOLDENAXE_FIRSTESCAPE", "First To Escape", 3, 0, 2, 32, 0, 0, 0),
	ScoringMove(156, 200, "ENDING_GP_SERIESLEADER", "Series Leader", 3, 1, 2, 32, 0, 0, 0),
	ScoringMove(157, 200, "ENDING_JETSETTAG_ELIMINATEBEAT", "Eliminated Beat", 3, 0, 2, 32, 0, 0, 0),
	ScoringMove(158, 200, "ENDING_JETSETTAG_UNTOUCHABLE", "Untouchable", 3, 0, 2, 32, 0, 0, 0),
	ScoringMove(159, 200, "ENDING_KNOCKOUT_CARRIEDBOMB", "Carried the Bomb", 3, 0, 2, 32, 0, 0, 0),
	ScoringMove(160, 200, "ENDING_MONKEYBALL_CAUGHTTHEMALL", "Caught Them All", 3, 1, 2, 32, 0, 0, 0),
	ScoringMove(161, 200, "ENDING_MONKEYBALL_SOLESURVIVOR", "Sole Survivor", 3, 1, 2, 32, 0, 0, 0),
	ScoringMove(162, 200, "ENDING_PURSUIT_TANKBUSTER", "Tank Buster", 3, 1, 2, 32, 0, 0, 0),
	ScoringMove(163, 200, "ENDING_RACE_LAPLEADER", "Lap Leader", 3, 1, 2, 32, 0, 0, 0),
	ScoringMove(164, 200, "ENDING_RINGRACE_FIRSTFINISH", "First To Finish", 3, 1, 2, 32, 0, 0, 0),
	ScoringMove(165, 200, "ENDING_SHINOBI_MOSTCAPTURES", "Most Captures", 3, 1, 2, 32, 0, 0, 0),
	ScoringMove(166, 200, "ENDING_SHINOBI_SOLESURVIVOR", "Sole Survivor", 3, 1, 2, 32, 0, 0, 0),
	ScoringMove(167, 200, "ENDING_SOA_TOPGUN", "Top Gun", 3, 0, 2, 32, 0, 0, 0),
	ScoringMove(168, 200, "ENDING_COOP_STICK_TOGETHER", "Stick Together!", 3, 1, 2, 32, 0, 0, 0),
	ScoringMove(169, 300, "ENDING_COOP_TEAMWORK", "Team work", 3, 1, 2, 32, 0, 0, 0),
	ScoringMove(170, 500, "ENDING_COOP_FRIENDLY", "Friendly", 3, 1, 2, 32, 0, 0, 0),
	ScoringMove(171, 200, "ENDING_SWAG_TOPGUN", "Top Gun", 3, 0, 2, 32, 0, 0, 0),
	ScoringMove(172, 200, "ENDING_TIMEATTACK_BEATGHOST", "Beat the Ghost", 3, 1, 2, 32, 0, 0, 0),
	ScoringMove(173, 200, "ENDING_TRAFFICATTACK_UNTOUCHED", "Untouched", 3, 1, 2, 32, 0, 0, 0),
	ScoringMove(174, 200, "ENDING_VERSUS_PERFECTWIN", "Perfect Win", 3, 1, 2, 32, 0, 0, 0),
	ScoringMove(175, 200, "ENDING_WIIUPURSUIT_TANKBUSTER", "Tank Buster", 3, 0, 2, 32, 0, 0, 0),
	ScoringMove(176, 200, "ENDING_WIIUPURSUIT_UNTOUCHED", "Untouched", 3, 0, 2, 32, 0, 0, 0),
	ScoringMove(177, 1, "SPECIAL_STICKER_AWARDED", "Sticker Awarded: ", 2, 1, 2, 32, 0, HASH_PostRace_StickersUnlocked, 0)
};    // 0x00C403E8
