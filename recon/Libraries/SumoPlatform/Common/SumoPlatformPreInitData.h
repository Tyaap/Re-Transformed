#pragma once
// One title id of the game (the console builds' disc and network ids): the id, the id of the title
// it belongs to (a network release's disc title) and the parental level. A table of them ends with
// an all-zero entry. Guessed: the names.
struct SumoPlatformTitleId
{
	const char* m_titleId;                  // +0x0
	const char* m_masterTitleId;            // +0x4
	int m_parentalLevel;                    // +0x8
};

// What SumoPlatform::PreInit keeps a copy of (ten words). GameManager::OnCreate sets only the last two.
class SumoPlatformPreInitData
{
public:
	unsigned int m_reserved[8];              // +0x00
	const SumoPlatformTitleId* m_titleIds; // +0x20
	bool m_useSteam;                        // +0x24
};
