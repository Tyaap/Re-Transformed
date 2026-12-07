#pragma once
// Hand-written. The all-stars mechanic mode's wave spawner (Race_GameTypeAllStarsMechanic,
// Libraries/Race/Source/RacingGame/Race_GameTypeAllStarsMechanic.cpp): once started it activates one free wave object
// of its type every m_interval seconds at its matrix until m_total have gone, then counts the
// wave in g_AllStarMechanic_Waves. The generated header of the mode includes this
// one (docs/Overrides.csv: hand).
// Layout from the mode constructor (timer and interval from one value, counters 0,
// identity matrix, state 4, mode and type 0) and the two functions below. Guessed: every name.
// Not verified against the running game.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

class AllStarMechanics_WaveSpawner;
namespace SlSimdMath { class SlVector4; }

class Race_GameTypeAllStarsMechanic;

class __declspec(align(16)) AllStarMechanics_WaveSpawner
{
public:
	// Update's steps (guessed names)
	enum State
	{
		State_Start = 0,
		State_Spawning = 1,
		State_Done = 2,
		State_Idle = 4
	};

	// no time, no waves, the identity matrix, idle (state 4), no mode and type 0
	AllStarMechanics_WaveSpawner()
	{
		m_timer = 0.0f;
		m_interval = 0.0f;
		m_total = 0;
		m_spawned = 0;
		m_matrix.row[0] = SlSimdMath::SlVector4(SlSimdMath::SlVec(SlSimdMath::cXAxis));
		m_matrix.row[1] = SlSimdMath::SlVector4(SlSimdMath::SlVec(SlSimdMath::cYAxis));
		m_matrix.row[2] = SlSimdMath::SlVector4(SlSimdMath::SlVec(SlSimdMath::cZAxis));
		m_matrix.row[3] = SlSimdMath::SlVector4(SlSimdMath::SlVec(SlSimdMath::cWAxis));
		m_state = State_Idle;
		m_waveType = 0;
		m_pMode = 0;
	}

	// activates the first free wave object of m_waveType at m_matrix with the place; false when
	// none is free
	bool SpawnWave(unsigned int place);                                     // 0x007AE690
	// state 0 starts, 1 spawns, 2 done (counted), 4 idle
	void Update(float dt);                                                  // 0x007AE700

	float m_timer;                                      // +0x00
	float m_interval;                                   // +0x04
	unsigned int m_total;                               // +0x08
	unsigned int m_spawned;                             // +0x0C
	SlSimdMath::SlMatrix4 m_matrix;                   // +0x10
	State m_state;                                      // +0x50
	Race_GameTypeAllStarsMechanic* m_pMode;           // +0x54 the mode itself (Init)
	int m_waveType;                                     // +0x58 AllStarMechanics_WaveObject::m_type
	unsigned int m_unknown5C;
};
