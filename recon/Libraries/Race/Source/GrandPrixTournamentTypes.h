#pragma once
// One round of GrandPrixTournament::m_Rounds. Guessed: the record and member names.

struct RoundRecord
{
	unsigned int m_racerIds[12]; // +0x00 (12 = none)
	int m_finishState[12]; // +0x30
	float m_times[12]; // +0x60 (-1.0 = none)
	char m_secondaryGoal[12]; // +0x90
	unsigned int m_trackHash; // +0x9C
	char m_trackShortName[64]; // +0xA0
	unsigned int m_standings[12]; // +0xE0
	unsigned int m_trackWord; // +0x110
};
