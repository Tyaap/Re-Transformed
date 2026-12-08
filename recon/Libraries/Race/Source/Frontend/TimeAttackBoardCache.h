#pragma once
// One time attack leaderboard page as cached by cTimeAttackSelect (m_caches) and the copy of the chosen one in
// cTimeAttackSelect::m_SelectedLeaderboardCache. The count is -1 until the board was read; scores are times in
// milliseconds. Guessed: the record and member names.

struct TimeAttackBoardCache
{
	int m_count; // +0x000 records cached (at most ten), -1 when never read
	int m_playerRow; // +0x004 the player's record, -1 when not on the page
	char m_names[10][50]; // +0x008
	unsigned int m_ranks[10]; // +0x1FC
	unsigned int m_scores[10]; // +0x224 milliseconds
	unsigned int m_characters[10]; // +0x24C network ids + 1 (0 none)
	unsigned char m_hasGhost[10]; // +0x274
	unsigned int m_onlineIds[10][4]; // +0x280
};
