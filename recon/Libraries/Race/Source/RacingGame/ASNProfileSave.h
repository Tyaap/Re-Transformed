#pragma once
// Hand-written. Records of the player's save data held by cASNProfile (0x92650 bytes),
// laid out from the reads and writes in cASNProfile::OnSave / OnLoad and the ghost
// functions. The names are descriptive.

// a saved entry and one value of it: an event and its stars, a racer and its mods or level, a
// grand prix and its best time
struct ProfileSavedPair
{
	unsigned int m_hash;
	union
	{
		unsigned int m_value;
		float m_time;                   // the grand prix best time
	};
};

// a grand prix and its four results (the grand prix info's +0x10 .. +0x1C)
struct ProfileSavedGP
{
	unsigned int m_hash;
	unsigned int m_results[4];
};

// a stored ghost (cASNProfile +0x203C, 0x30 of them): the track, its flags (bit 0: mirrored;
// bits 1-8: the format, 8 now), the time, the character, the leaderboard rank and the recording
struct ProfileGhost
{
	unsigned int m_track;
	unsigned int m_flags;
	float m_time;
	unsigned int m_character;
	unsigned int m_rank;
	char m_data[0x3000];
};

// the staff ghost level reached on a track (cASNProfile +0x923FC, 0x30 of them)
struct ProfileStaffGhost
{
	unsigned int m_track;
	unsigned int m_mirrored;
	int m_level;
};
