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
    static void Init(GameConfig*);  // 0x00722650 [fp-callers]
    static int GetPositionScore(unsigned int);  // 0x00722710
    static int GetRacerScore(unsigned int, unsigned int);  // 0x00722790
    static int GetRacerScore(unsigned int);  // 0x00722800
    static float GetRacerTime(unsigned int, int);  // 0x00722890 [file-fp]
    static int GetRacerPosition(int);  // 0x007229B0
    static unsigned char HasRacerCompletedSecondaryGoal(int, unsigned int);  // 0x00722A70
    static unsigned int GetRoundTrackName(int);  // 0x00722AA0
    static unsigned int GetRoundTrackHash(int);  // 0x00722AC0
    static char * GetRoundTrackShortName(int);  // 0x00722AE0 [file-fp]
    static void SetRoundStandingsPosition(unsigned int, unsigned int, unsigned int);  // 0x00722AF0
    static unsigned int GetRoundStandingsPosition(unsigned int, unsigned int);  // 0x00722B10
    static void SetRound(unsigned int);  // 0x00722B40 [file-fp]
    static void RoundComplete();  // 0x00722B50
    static unsigned int GetRacerInPosition(unsigned int);  // 0x00722C00
};
