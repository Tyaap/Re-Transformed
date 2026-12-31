#pragma once
// What the game gives SumoPlatform::Init, copied whole to SumoPlatform. GameManager::OnPostManagersInitialised fills
// it: the NP (PlayStation Network) communication id, signature and passphrase of two titles, the free space a save
// needs, the game server id and access key of NEX (the Wii U's online service), and the three switches the platform
// reads. Nothing in the PC build reads the NP or the NEX data.
// Guessed: the names; the NP structures have the SDK's sizes and member names.

struct SumoNpCommunicationId
{
	char m_data[9]; // +0x0
	char m_term; // +0x9
	unsigned char m_num; // +0xA
	char m_dummy; // +0xB
};

struct SumoNpTitle
{
	SumoNpCommunicationId m_commId; // +0x00
	unsigned char m_commSignature[160]; // +0x0C
	unsigned char m_commPassphrase[128]; // +0xAC
};

class SumoPlatformInitData
{
public:
	SumoNpTitle m_npTitles[2]; // +0x000
	unsigned int m_freeSpaceRequiredKB; // +0x258
	unsigned int m_nexGameServerId; // +0x25C
	wchar_t m_nexAccessKey[9]; // +0x260 eight hex digits and the terminator
	unsigned char m_unknown272[0xE]; // +0x272
	int m_achievementsEnabled; // +0x280
	int m_userInfoEnabled; // +0x284
	int m_friendsEnabled; // +0x288
};
