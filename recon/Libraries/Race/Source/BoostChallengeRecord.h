// One player's score record of the boost challenge mode (0x40 bytes, twelve of them from +0x124).
#pragma once

struct BoostChallengeRecord
{
	float m_timeLeft;           // +0x00 the boost timer, counting down while not boosting
	float m_timeGiven;          // +0x04 what the last gate gave
	float m_previousTime;       // +0x08 the first racer's time left at the last warning check
	char m_eliminated;          // +0x0C
	char m_pad0D[3];
	float m_eliminatedTime;     // +0x10
	unsigned int m_lap;         // +0x14
	unsigned int m_attemptCount;   // +0x18
	char m_showTimer;           // +0x1C
	char m_finished;            // +0x1D
	char m_resetLap;            // +0x1E
	char m_pad1F;
	float m_finishedTime;       // +0x20
	char m_boosting;            // +0x24
	char m_pad25[3];
	unsigned int m_gatesPassed; // +0x28
	float m_graceTime;          // +0x2C the time the timer does not run (and shows at least)
	unsigned int m_lapGates[4]; // +0x30 per lap: a bit for each gate passed
};
