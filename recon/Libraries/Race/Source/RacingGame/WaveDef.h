#pragma once
#include "SeCore/Common/Se_TDataArray.h"
#include "WaveCar.h"
#include <xmmintrin.h>

// one traffic wave of the "traffic attack" mode (Race_GameTypeOvertake, an array new of
// count records of 0x20 bytes): its cars. The name OvertakeWaveData is the original's.
// Assumed: the member names and the two words after the array (never touched). Not verified against the running game.
struct OvertakeWaveData
{
	OvertakeWaveData();                                             // 0x0077C3A0
	~OvertakeWaveData();                                            // 0x0077C250

	Se_TDataArray<WaveCar> m_cars;                             // +0x00
	unsigned int m_unknown18[2];                                    // +0x18
};

// one step of the wave order (Race_GameTypeOvertake +0x4F4, 32 of them): the wave to spawn, how far
// ahead it spawns and the time bonus for reaching it (read by lap)
struct WaveSequenceEntry
{
	WaveSequenceEntry()
	{
		m_bonusTime = 0;
		m_targetTime = 0;
		m_distance = 0;
		m_wave = 0;
	}

	int m_wave;
	int m_distance;
	int m_targetTime;
	int m_bonusTime;
};

// the mode's tuning (Race_GameTypeOvertake::m_Setup), read from its setup worksheet column
// (PopulateSetup); the time bonuses and the remove distance are whole numbers there
struct OvertakeSetup
{
	int m_timeLimit;                         // +0x00 "Time_Limit"
	int m_targetScore;                       // +0x04 "Target_Score"
	__m128 m_phantomExtents;                 // +0x10 the traffic phantom's extents (x, y, z)
	float m_trafficSpeed;                    // +0x20 "Traffic_Speed"
	float m_timeBonusNormal;                 // +0x24 "Time_Bonus_Normal"
	float m_timeBonusWeaver;                 // +0x28 "Time_Bonus_Weaver"
	float m_timeBonusBlocker;                // +0x2C "Time_Bonus_Blocker"
	float m_timeBonusLink;                   // +0x30 "Time_Bonus_Link"
	float m_removeDistance;                  // +0x34 "Remove_Distance"
	float m_weaveSpeed;                      // +0x38 "Weave_Speed"
	float m_blockSpeed;                      // +0x3C "Block_Speed"
	int m_waves;                             // +0x40 "Waves": the wave sheet
	float m_rowSpacing;                      // +0x44 "Row_Spacing"
	float m_unknown48;                        // +0x48 never read
	float m_unknown4C;                        // +0x4C never read
};
