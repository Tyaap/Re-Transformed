#pragma once

class GPEventInfo
{
public:
	unsigned int m_nameHash; // +0x0
	const char* m_displayName; // +0x4
	unsigned int m_track; // +0x8
	unsigned int m_trackNameHash; // +0xC
	unsigned int m_trackImageHash; // +0x10
	bool m_mirrored; // +0x14
	int m_gameDifficulty; // +0x18
	bool m_loadCleared; // +0x1C
};

// the grand prix count
const unsigned int kNumGPs = 10;
const unsigned int kDlcGP = kNumGPs;            // the DLC cell, after the grand prix
const unsigned int kTracksPerGP = 4;
