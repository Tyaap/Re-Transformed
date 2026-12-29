#pragma once
// Records of the player's save data held by cASNProfile (0x92650 bytes).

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

// a grand prix and its four results (the grand prix info's)
struct ProfileSavedGP
{
	unsigned int m_hash;
	unsigned int m_results[4];
};

// ProfileGhost::m_flags. Guessed: the names.
enum
{
	kGhostFlag_Mirrored = 1,
	kGhostFlag_FormatMask = 0x1FE,  // the format of the recording
	kGhostFlag_Format = 8  // the one written now
};

// a stored ghost (0x30 of them in cASNProfile): the track, its flags (bit 0: mirrored;
// bits 1-8: the format, 8 now), the time, the character, the leaderboard rank and the recording
struct ProfileGhost
{
	unsigned int m_track;
	unsigned int m_flags;
	float m_time;
	unsigned int m_character;
	unsigned int m_rank;
	char m_data[12288];
};

// the staff ghost level reached on a track (0x30 of them in cASNProfile)
struct ProfileStaffGhost
{
	unsigned int m_track;
	unsigned int m_mirrored;
	int m_level;
};
