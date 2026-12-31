#pragma once
#include "GrandPrixTournamentTypes.h"

class GameConfig;

class GrandPrixTournament
{
public:
	static unsigned int m_CurrentRound;  // 0x00BD6AC8
	static unsigned int m_NumRacers;  // 0x00BD5530
	static unsigned int m_NumRounds;  // 0x00BD5534
	static unsigned char m_PlaceScores[12];  // 0x00B786C4
	static RoundRecord m_Rounds[20];  // 0x00BD5538
	static void Reset();  // 0x007225F0
	static void Init(GameConfig* config);  // 0x00722650
	static int GetPositionScore(unsigned int position);  // 0x00722710
	static int GetRacerScore(unsigned int racer, unsigned int round);  // 0x00722790
	static int GetRacerScore(unsigned int racer);  // 0x00722800
	static float GetRacerTime(unsigned int racer, int round);  // 0x00722890
	static unsigned int GetRacerPosition(int racer);  // 0x007229B0
	static unsigned char HasRacerCompletedSecondaryGoal(int racer, unsigned int round);  // 0x00722A70
	static unsigned int GetRoundTrackName(int round);  // 0x00722AA0
	static unsigned int GetRoundTrackHash(int round);  // 0x00722AC0
	static char* GetRoundTrackShortName(int round);  // 0x00722AE0
	static void SetRoundStandingsPosition(unsigned int position, unsigned int racer, unsigned int round);  // 0x00722AF0
	static unsigned int GetRoundStandingsPosition(unsigned int racer, unsigned int round);  // 0x00722B10
	static void SetRound(unsigned int round);  // 0x00722B40
	static void RoundComplete();  // 0x00722B50
	static unsigned int GetRacerInPosition(unsigned int position);  // 0x00722C00
};
