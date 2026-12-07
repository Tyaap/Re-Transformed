#pragma once
// Hand-written. The setup records of Bad Nick's tank (PursuitVehicle) in the pursuit game mode, laid out
// from the reads and writes in Race_GameTypePursuit::PopulateSetup / SetPursuitVariables and
// PursuitVehicle's attack functions. The names are descriptive.

// one round of the chase (PursuitVehicle +0x268, 3 of them): how long the tank stays exposed and
// its two speeds
struct PursuitRoundInfo
{
	float m_skill;
	float m_targetDistance;
	float m_exposedTime;
	float m_exposedTimeRange;
	float m_speedA;
	float m_speedB;
	float m_unknown18;
};

// one attack of a round (PursuitVehicle +0x2BC, 4 per round: mine, barrier, impulse and a spare):
// its kind (0 mine, 1 barrier, 2 impulse), the waves and their timing, and the kind's settings
struct PursuitAttackDef
{
	// Guessed: the prefix (the kinds are the Attack_Mine / Attack_Barrier / Attack_Impulse attacks)
	enum
	{
		kKind_Mine = 0,
		kKind_Barrier = 1,
		kKind_Impulse = 2
	};

	int m_kind;
	unsigned int m_numWaves;
	char m_unknown8[0x4];
	float m_interval;
	float m_lead;
	char m_unknown14[0x8];
	float m_impulseSpeed;
	float m_mineTrackDistance;
	char m_unknown24[0x4];
	unsigned int m_hits;
	float m_impulseAccuracy;
	int m_minGaps;
	int m_maxGaps;
	unsigned int m_barrierOffset;
	char m_unknown3C[0x4];
};

// one step of a health level's attack cycle (PursuitVehicle +0xCBC, 32 per level)
struct PursuitAttackCycle
{
	unsigned int m_attack;      // 3 = none, just stay exposed for m_time
	unsigned int m_exposed;
	unsigned int m_param;
	float m_time;
};
// a racer's record in the pursuit (Race_GameTypePursuit +0x2554, one per racer)
struct PursuitRacerRecord
{
	float m_outOfRangeTime;     // out of range of the tank
	int m_eliminated;
	int m_hits;                 // hits taken
	int m_shots;                // weapons shot
	int m_tankShots;            // shots at the tank
	int m_unknown14;
	float m_timer;              // immunity after a hit
};

// a used time pickup (Race_GameTypePursuit +0x28A0, 32 of them): its node and the time it stays away
class TriggerPhantomInstanceNode;
struct PursuitUsedPickup
{
	PursuitUsedPickup() : m_time(0.0f), m_pNode(0) {}

	float m_time;
	TriggerPhantomInstanceNode* m_pNode;
};
