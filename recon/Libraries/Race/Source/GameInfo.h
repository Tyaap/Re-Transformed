#pragma once

class Column;

class GameInfo
{
public:
	GameInfo()
		: m_topSpeedManagementEnabled(0), m_minDistance(200.0f), m_maxDistance(1000.0f), m_leadHumanTopSpeedMul(1.0f),
		  m_lastHumanTopSpeedMul(1.0f)
	{
	}
	void Populate(Column* column);  // 0x006D9630

	unsigned int m_nameHash; // +0x0
	const char* m_pDisplayName; // +0x4
	char* m_pName; // +0x8
	unsigned int m_syncNetwork : 1; // +0xC
	unsigned int m_showTrackIntro : 1;
	unsigned int m_showInstructions : 1;
	unsigned int m_showGrid : 1;
	unsigned int m_showResults : 1;
	int m_numLaps; // +0x10
	int m_countdownLength; // +0x14
	int m_postRaceCountdownTime; // +0x18
	int m_timeLimit; // +0x1C
	int m_scoreLimit; // +0x20
	int m_coopInventory; // +0x24
	unsigned int m_allowBoostStart : 1; // +0x28
	int m_allowRollingStart; // +0x2C
	unsigned int m_allowAutoBoostStart : 1; // +0x30
	const char* m_pDefaultTrack; // +0x34
	unsigned int m_mode; // +0x38
	unsigned int m_subMode; // +0x3C
	bool m_availableInFrontEnd; // +0x40
	bool m_availableInCustomGame; // +0x41
	bool m_unlocked; // +0x42
	unsigned int m_flags; // +0x44
	unsigned char m_placePoints[12]; // +0x48
	unsigned int m_topSpeedManagementEnabled; // +0x54
	float m_minDistance; // +0x58
	float m_maxDistance; // +0x5C
	float m_leadHumanTopSpeedMul; // +0x60
	float m_lastHumanTopSpeedMul; // +0x64
};
