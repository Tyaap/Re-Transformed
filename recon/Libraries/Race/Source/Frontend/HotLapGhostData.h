#pragma once
// The hot lap globals cTimeAttackSelect fills before a time attack race and Race_GameTypeHotLap reads, g_online_spectre_data
// and g_online_friend_times (the ghost data is a copy of the leaderboard attachment; the name is the gamer tag).
// Guessed: the record and member names.

// the online ghost the hot lap races
struct HotLapSpectre
{
	float m_time; // +0x00 seconds
	unsigned int m_character; // +0x04 the leaderboard character (network id + 1)
	unsigned int m_rank; // +0x08
	void* m_pData; // +0x0C the ghost recording, 0 when none
	unsigned int m_racer; // +0x10 only ever cleared (cTimeAttackSelect); the ghost's racer is its recording header's
	unsigned int m_reserved[8]; // +0x14 cleared with the record
	char m_name[128]; // +0x34
};

// one of the friends faster than the player
struct HotLapFriendTime
{
	float m_time; // +0x00 seconds, 0 when the slot is free
	char m_name[128]; // +0x04
};

// one racer's two split times against the ghost (in Race_GameTypeHotLap, ten racers)
struct HotLapSplits
{
	float m_own[2]; // +0x00 the racer's times, -1 while open
	float m_ghost[2]; // +0x08 the staff ghost's times
	int m_shown[2]; // +0x10 set once the HUD showed the split
};
