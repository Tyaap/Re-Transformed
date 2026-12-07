#pragma once
// Hand-written (docs/Overrides.csv: include;cTimeAttackSelect;TimeAttackBoardCache.h): one time attack
// leaderboard page as cached by cTimeAttackSelect (m_caches, fifty of them) and the copy of
// the chosen one in cTimeAttackSelect::m_SelectedLeaderboardCache. The PC build has no class for it.
// Known (PC): the 0x320-byte layout from cTimeAttackSelect::cTimeAttackSelect,
// UpdateLeaderboardCache and cLoadingScreen::OverrideTAInfoMixed (the count is -1 until the board was
// read; scores are times in milliseconds).
// Guessed: the record and member names. Not verified against the running game.

struct TimeAttackBoardCache
{
	int m_count;                                    // +0x000 records cached (at most ten), -1 when never read
	int m_playerRow;                                // +0x004 the player's record, -1 when not on the page
	char m_names[10][0x32];                         // +0x008
	unsigned int m_ranks[10];                       // +0x1FC
	unsigned int m_scores[10];                      // +0x224 milliseconds
	unsigned int m_characters[10];                  // +0x24C network ids + 1 (0 none)
	unsigned char m_hasGhost[10];                   // +0x274
	char m_pad27E[0x2];
	unsigned int m_onlineIds[10][4];                // +0x280
};
