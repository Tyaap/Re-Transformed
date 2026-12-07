#pragma once
// A column of the tablet pursuit's tuning sheet ("WiiU_Pursuit_Tuning"): one per event class and round
// (g_Race_GameTypePursuit_ClassTables, four classes of three rounds).
struct PursuitClassTuning
{
	int m_badNickHealth;            // +0x00
	char m_unknown4[0x4];
	float m_time;                   // +0x08
	int m_startingLives;            // +0x0C
	int m_totalRounds;              // +0x10
	float m_startingDistance;       // +0x14
	float m_boostDistance;          // +0x18
	float m_boostAcceleration;      // +0x1C
	float m_classCMinSpeed;         // +0x20
	float m_classCMaxSpeed;         // +0x24
	float m_classBMinSpeed;         // +0x28
	float m_classBMaxSpeed;         // +0x2C
	float m_classAMinSpeed;         // +0x30
	float m_classAMaxSpeed;         // +0x34
	float m_classASMinSpeed;        // +0x38
	float m_classASMaxSpeed;        // +0x3C
	float m_vehicleSkill;           // +0x40
	float m_vehicleTargetDistance;  // +0x44
	float m_attackTimeMin;          // +0x48
	float m_attackTimeMax;          // +0x4C
	float m_endRoundTimeBonus;      // +0x50
	int m_ghostHealth;              // +0x54
	float m_reloadTimeMine;         // +0x58
	int m_ammoMine;                 // +0x5C
	float m_fireDelayMine;          // +0x60
	float m_durationMine;           // +0x64
	int m_weaponHitsMine;           // +0x68
	float m_startDelayMine;         // +0x6C
	float m_reloadTimeBarrier;      // +0x70
	int m_ammoBarrier;              // +0x74
	float m_fireDelayBarrier;       // +0x78
	int m_minGapsInBarrier;         // +0x7C
	int m_maxGapsInBarrier;         // +0x80
	int m_randomBarrierGap;         // +0x84
	float m_durationBarrier;        // +0x88
	int m_weaponHitsBarrier;        // +0x8C
	float m_startDelayBarrier;      // +0x90
	float m_reloadTimeImpulse;      // +0x94
	int m_ammoImpulse;              // +0x98
	float m_fireDelayImpulse;       // +0x9C
	float m_speedImpulse;           // +0xA0
	float m_durationImpulse;        // +0xA4
	int m_weaponHitsImpulse;        // +0xA8
	float m_startDelayImpulse;      // +0xAC
	int m_fuelSize;                 // +0xB0
};

extern PursuitClassTuning g_Race_GameTypePursuit_ClassTables[4][3];  // 0x00C4A648
