#pragma once
// MiniLeaderboardCache: one board's two cached rows for the mini leaderboard (the names are descriptive).
// cMiniLeaderboard::m_Cache holds ten of them, indexed by cMiniLeaderboard::m_uLeaderboardID.
struct MiniLeaderboardCache
{
	char m_names[2][50]; // +0x00 the two gamertags
	int m_ranks[2]; // +0x64
	unsigned int m_scores[2]; // +0x6C (a time in milliseconds in time modes)
};
