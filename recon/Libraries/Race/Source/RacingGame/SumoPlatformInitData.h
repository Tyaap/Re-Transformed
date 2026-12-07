#pragma once
// Hand-written: what the game gives SumoPlatform::Init, copied whole to SumoPlatform. GameManager::OnPostManagersInitialised
// fills it: two NP title records (a communication id, then 288 bytes that start with the b9 dd e1 3b header of an NP communication
// signature: taken as the 160 byte signature and the 128 byte passphrase), the free space a save needs, a word and a wide text, and
// the three switches the platform reads. Nothing in the PC build reads the records.
// Guessed: the names and the signature / passphrase split. Not verified against the running game.

struct SumoNpCommunicationId
{
	char m_data[10];                    // +0x0 nine characters and the terminator
	unsigned char m_num;                // +0xA
	char m_dummy;                       // +0xB
};

struct SumoNpTitleRecord
{
	SumoNpCommunicationId m_id;       // +0x00
	unsigned char m_signature[160];     // +0x0C
	unsigned char m_passphrase[128];    // +0xAC
};

class SumoPlatformInitData
{
public:
	SumoNpTitleRecord m_titles[2];    // +0x000
	unsigned int m_freeSpaceRequiredKB; // +0x258
	unsigned int m_unknown25C;             // +0x25C (0x10111F00)
	wchar_t m_wideText260[9];           // +0x260 (L"b26a3421")
	unsigned char m_unknown272[0xE];     // +0x272
	int m_achievementsEnabled;          // +0x280
	int m_userInfoEnabled;              // +0x284
	int m_friendsEnabled;               // +0x288
};
