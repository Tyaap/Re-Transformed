#pragma once
// MiniLeaderboardCache: one board's two cached rows for the mini leaderboard (hand-written; the
// names are descriptive). 0x74 bytes; cMiniLeaderboard::m_Cache holds ten of them
// (the constructor clears 0x488 bytes), indexed by cMiniLeaderboard::m_uLeaderboardID.
// Not verified against the running game.
struct MiniLeaderboardCache
{
	char m_names[2][0x32];      // +0x00 the two gamertags
	int m_ranks[2];             // +0x64
	unsigned int m_scores[2];   // +0x6C (a time in milliseconds in time modes)
};
