#pragma once
// FeLicenceInfo: the licence screen's numbers (hand-written; the names are descriptive). 0x40
// bytes. FeGameDatabaseHelpers::GetLicenceInfo fills the local player's copy; the
// network sends it as is, and cLicence keeps the other player's copy (m_pOpponent).
// Not verified against the running game.
struct FeLicenceInfo
{
	unsigned int m_stickerIds[3];       // +0x00 the three stickers on the licence (profile +0x1DEC)
	float m_complete;                   // +0x0C the game complete percentage
	unsigned int m_charactersUnlocked;  // +0x10
	int m_stars;                        // +0x14
	int m_stickersAwarded;              // +0x18
	int m_gpsWon;                       // +0x1C
	int m_modsWon;                      // +0x20
	int m_staffGhostsBeaten;            // +0x24
	unsigned int m_favouriteCharacter;  // +0x28 (a character hash)
	float m_timePlayed;                 // +0x2C (profile +0x1DE0)
	unsigned int m_numCharacters;       // +0x30
	unsigned int m_maxStickers;         // +0x34 (100, 120 with the Metal Sonic / OutRun pack)
	int m_maxMods;                      // +0x38
	int m_maxStaffGhosts;               // +0x3C
};
