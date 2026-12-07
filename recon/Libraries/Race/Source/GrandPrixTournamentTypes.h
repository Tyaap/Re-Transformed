#pragma once
// Hand-written (docs/Overrides.csv: include;GrandPrixTournament;GrandPrixTournamentTypes.h): one round of
// GrandPrixTournament::m_Rounds (20 records of 0x114 bytes, 0x1590 bytes in all).
// Known (PC): the layout from Reset, Init, GetRacerScore, GetRacerTime, GetRoundTrackShortName and
// SetRoundStandingsPosition.
// Guessed: the record and member names. Not verified against the running game.

struct RoundRecord
{
	unsigned int m_racerIds[12];        // +0x00 (12 = none)
	int m_finishState[12];              // +0x30
	float m_times[12];                  // +0x60 (-1.0 = none)
	char m_secondaryGoal[12];           // +0x90
	unsigned int m_trackHash;           // +0x9C
	char m_trackShortName[0x40];        // +0xA0
	unsigned int m_standings[12];       // +0xE0
	unsigned int m_trackWord;           // +0x110
};
