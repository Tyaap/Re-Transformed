#pragma once
// Hand-written: the settings of a target smash difficulty (the table, 0xC bytes each).
// Not verified against the running game.
struct TargetSmashDifficulty
{
	float m_timeAllowed;                    // +0x0
	int m_targetScore;                      // +0x4
	unsigned int m_ghostMode;               // +0x8
};

// the mode's tuning (Race_GameTypeTargetSmash::m_Setup,
// 0x48 bytes), read from its setup worksheet column (PopulateSetup); the time limit is a whole number there.
// Nothing reads the first word or the later fields (their values are the original's data).
struct TargetSmashSetup
{
	float m_unknown0;                        // +0x00 never read
	float m_timeLimit;                       // +0x04 "Time_Limit"
	int m_targetScore;                       // +0x08 "Target_Score"
	int m_targetValues[4];                   // +0x0C "Target_1_Value" .. "Target_4_Value"
	int m_unknown1C[9];                       // +0x1C never read
	unsigned int m_ghostRacers;              // +0x40 the ghost mode ModeUpdate sets
	float m_regenerateTime;                  // +0x44 a smashed target comes back after it
};
