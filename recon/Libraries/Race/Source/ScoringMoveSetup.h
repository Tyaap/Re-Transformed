#pragma once

class RacerInfo;
class ScoringMove;
class SlXMLAttribute;

class ScoringMoveSetup
{
public:
    static const int MaxJumpLevels;  // 0x00A19F2C
    static float crashResetDuration;  // 0x00B86C40
    static float debugDrawPosX;  // 0x00B86C14
    static float debugDrawPosY;  // 0x00B86C18
    static float delayBetweenFirstPlaceHits;  // 0x00B86C44
    static float firstPlace1Timer;  // 0x00B86C58
    static float firstPlace2Timer;  // 0x00B86C5C
    static float firstPlace3Timer;  // 0x00B86C60
    static float globalScoreMultiplier;  // 0x00B86AFC
    static float jumpTimings[3];  // 0x00B86C24
    static float maxDisplayTime;  // 0x00B86C10
    static float maxTimeBetweenAbsorbAndPayback;  // 0x00B86CB0
    static float maxTimeBetweenOvertakes;  // 0x00B86C48
    static float maxTimeBetweenStuntCombos;  // 0x00B86C78
    static float maxTimeForOvertakeRecovery;  // 0x00B86CAC
    static float maxTimeForPowerupHit;  // 0x00B86C4C
    static float maxTimeForReverseHit;  // 0x00B86C38
    static float minBoatScrapeDuration;  // 0x00C403A4
    static float minBoostChainTimer1;  // 0x00B86C70
    static float minBoostChainTimer2;  // 0x00B86C74
    static float minCarScrapeDuration;  // 0x00B86C3C
    static float minDisplayTime;  // 0x00B86BBC
    static float minDistanceAfterSwarmToEvade;  // 0x00B86CB8
    static float minDistanceForLongshot;  // 0x00B86C50
    static float minDistanceForReverseLongshot;  // 0x00B86C54
    static float minPlaneScrapeDuration;  // 0x00C403A8
    static unsigned int minPlayersHitWithBlast1;  // 0x00B86C88
    static unsigned int minPlayersHitWithBlast2;  // 0x00B86C8C
    static unsigned int minPlayersHitWithBlast3;  // 0x00B86C90
    static unsigned int minPlayersHitWithBomb1;  // 0x00B86C84
    static unsigned int minPlayersHitWithSwarm1;  // 0x00B86C64
    static unsigned int minPlayersHitWithSwarm2;  // 0x00B86C68
    static unsigned int minPlayersHitWithSwarm3;  // 0x00B86C6C
    static unsigned int minPlayersOvertakenWithBoost1;  // 0x00B86C94
    static unsigned int minPlayersOvertakenWithBoost2;  // 0x00B86C98
    static unsigned int minPlayersOvertakenWithBoost3;  // 0x00B86C9C
    static unsigned int minPlayersOvertakenWithDrift1;  // 0x00B86CA0
    static unsigned int minPlayersOvertakenWithDrift2;  // 0x00B86CA4
    static unsigned int minPlayersOvertakenWithDrift3;  // 0x00B86CA8
    static unsigned int minStuntsForCombo2;  // 0x00B86C7C
    static unsigned int minStuntsForCombo3;  // 0x00B86C80
    static float minTimeInAirForAirHit;  // 0x00B86C34
    static unsigned int printScoringMoveTallies;  // 0x00C4039C
    static unsigned int renderDebugInfo;  // 0x00C40398
    static float revengeMaxTime;  // 0x00B86C30
    static float revengeMinTime;  // 0x00C403A0
    static float talliesDebugDrawPosX;  // 0x00B86C1C
    static float talliesDebugDrawPosY;  // 0x00B86C20
    static ScoringMove scoringMoves[178];
    ScoringMoveSetup(const RacerInfo *) {}
    struct Coop { static float maxDistanceForStickTogether; };
    struct Drift { static float minTimeBonusForDrift1; static float minTimeBonusForDrift2; static float minTimeBonusForDrift3; };
    struct CrazyConga { static unsigned int minDancersReturnedForGood; static unsigned int minDancersReturnedForGreat; static unsigned int minDancersReturnedForAwesome; };
    struct Knockout { static float maxTimeForLatePass; };
    struct WiiUPursuit { static float maxTimeToClassifyAsMultiKill; static unsigned int minLivesToGetUntouched; };
    static void SerialiseStatics(SlXMLAttribute*, unsigned int);  // 0x0075EC90
};
