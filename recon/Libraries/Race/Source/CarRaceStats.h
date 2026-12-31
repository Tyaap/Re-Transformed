#pragma once
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"

class Racer;
class VehicleStartInfo;

class RacerStats
{
public:
	~RacerStats();  // 0x0075B850
	float GetLapTime(unsigned int lap);
	void Reset(unsigned int keepResults);  // 0x006AE280
	void Init(int position, int numLaps);  // 0x006AE3A0
	void SetCurrentLap(int lap, unsigned int resetMarks);  // 0x006AE3D0
	void UpdateLapTime(float time);  // 0x006AE440
	float GetCurrentTrackDistance(unsigned int forPositions);  // 0x006AE460
	int GetLapPosition(unsigned int lapsAgo);  // 0x006AE490
	unsigned int GetIsMyRaceComplete();  // 0x006AE4B0
	void SetFruitMachineChallenge(int challenge, int target);  // 0x006AE4E0
	void ModifyFruitMachineChallenge(int move, int count);  // 0x006AEEE0
	int GetFruitMachineChallengeSuccess();  // 0x006AEF00
	RacerStats(Racer* racer);  // 0x006AEF20
	float GetCurrentLapTime();  // 0x006AEF50
	float CalculateCurrentRaceDistance();  // 0x006AEFC0
	static float GetCurrentTrackDistance(float trackDistance, int lap, unsigned int driveMode);  // 0x006AF0C0
	float GetDistanceToStartFinishLineMetres();  // 0x006AF160
	float GetDistanceFromStartFinishLineMetres();  // 0x006AF250
	float GetRaceDistanceInMetresTo(Racer* other);  // 0x006AF330
	void UpdateLaps();  // 0x006AF5B0
	float GetRacePercentage() const;  // 0x006AF700
	void Update();  // 0x006AF790

	Racer* m_pRacer; // +0x0
	int m_numLaps; // +0x4
	int m_currentLap; // +0x8
	int m_checkpoint; // +0xC
	int m_position; // +0x10
	int m_shownPosition; // +0x14
	int m_lapsDone; // +0x18
	float m_lastLapTime; // +0x1C
	float m_bestLapTime; // +0x20
	float m_unknown24; // +0x24
	float m_finishTime; // +0x28
	float m_raceDistance; // +0x2C
	float m_positionDistance; // +0x30
	unsigned int m_newBestLap; // +0x34
	float m_lapTimes[3]; // +0x38
	unsigned int m_unknown44[4]; // +0x44
	unsigned int m_lapCheckpointCounts[4]; // +0x54
	int m_lapPositions[3]; // +0x64
	int m_beforeStartLine; // +0x70
	unsigned int m_unknown74; // +0x74
	float m_unknown78; // +0x78
	float m_immuneTime; // +0x7C
	int m_weaponsFired; // +0x80
	int m_weaponHits; // +0x84
	unsigned int m_unknown88; // +0x88
	int m_fruitItem; // +0x8C
	int m_challengeType; // +0x90
	char m_unknown94[0x4];
	int m_challengeProgress; // +0x98
	unsigned int m_unknown9C; // +0x9C
	unsigned int m_challengeTarget; // +0xA0
	float m_timerA4; // +0xA4
	float m_surviveTime; // +0xA8
	unsigned int m_laps; // +0xAC
	int m_score; // +0xB0
	int m_rankChange; // +0xB4
	unsigned int m_stunts; // +0xB8
	unsigned char m_lives; // +0xBC
	unsigned char m_startLives; // +0xBD
	unsigned char m_ghostLives; // +0xBE
	char m_team; // +0xBF
	unsigned char m_numChaos; // +0xC0
	unsigned char m_unknownC1; // +0xC1
	unsigned char m_overtakeStreak; // +0xC2
	char m_padC3[0x1];
	char m_unknownC4[0x4];
	unsigned int m_finished; // +0xC8
	unsigned int m_medalsCollected; // +0xCC
	unsigned int m_failedDriftBoosts; // +0xD0
	unsigned int m_unknownD4[4]; // +0xD4
	float m_swirlTime; // +0xE4
	unsigned int m_isLast; // +0xE8
	NavRacingLineLocation m_location; // +0xF0
	VehicleStartInfo* m_pStartInfo; // +0x140
};
