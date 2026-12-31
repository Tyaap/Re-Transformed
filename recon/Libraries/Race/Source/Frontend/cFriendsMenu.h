#pragma once
#include "SlInput/Common/SlSingleTouchTracker.h"
#include "cMouseMenuHelper.h"
#include "cTouchMenuHelper.h"
#include "cTouchAreaList.h"
#include "cFrontEndScene.h"

class CSizedStringGen;

class cFriendsMenu : public cFrontEndScene
{
public:
	virtual ~cFriendsMenu(); // 0x0074F2C0
	virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x0074EEF0
	virtual void PreUpdate() override; // 0x0074F810
	virtual void Update() override; // 0x0074FE80
	virtual void PostUpdate() override; // 0x0074DDD0
	virtual void ClearData() override; // 0x0074DED0
	virtual void Finish() override; // 0x0074DF20

	static bool m_bTriggeredFriends;
	static unsigned int m_uLeaderboardID;  // 0x00BE03A8
	static unsigned int m_uLeaderboardMode;  // 0x00BE03A4

	void ChangeSelection(unsigned int row);  // 0x0074DC80
	void SetCursor();  // 0x0074DF30
	void ClearSlots(int first);  // 0x0074E180
	void OverrideInfo();  // 0x0074E440
	void PageUp();  // 0x0074EBF0
	void PageDown();  // 0x0074EC30
	void SetNextFilterButton();  // 0x0074EC90
	int GetTrackNameHash(int board);  // 0x0074ED40
	static void SetLeaderboard(unsigned int mode, unsigned int board);  // 0x0074ED90
	cFriendsMenu();  // 0x0074EF60
	int GetGPNameHash(int index);  // 0x0074F300
	int GetTrackHash(int board);  // 0x0074F360
	void UpdateProfileRank();  // 0x0074F3D0
	void SetNextFilter();  // 0x0074F470
	void SetSubtitle();  // 0x0074F590
	bool ChangeFilter();  // 0x0074F780

	unsigned char m_goBack; // +0x1C
	CSizedStringGen* m_pSubtitle; // +0x20
	CSizedStringGen* m_posTexts[10]; // +0x24
	CSizedStringGen* m_gamertagTexts[10]; // +0x4C
	CSizedStringGen* m_winsTexts[10]; // +0x74
	CSizedStringGen* m_lossesTexts[10]; // +0x9C
	CSizedStringGen* m_scoreTexts[10]; // +0xC4
	char m_prefix[32]; // +0xEC
	char m_column[32]; // +0x10C
	int m_unknown12C; // +0x12C
	int m_tableSize; // +0x130
	unsigned int m_selection; // +0x134
	int m_filter; // +0x138
	int m_nextFilter; // +0x13C
	bool m_reading; // +0x140
	bool m_lostShown; // +0x141
	int m_friendsSize; // +0x144
	cMouseMenuHelper m_mouseHelper; // +0x148
	cTouchMenuHelper m_touchHelper; // +0x168
	cTouchAreaList m_areas; // +0x17C
	SlSingleTouchTracker m_tracker; // +0x1E80
	static const char* m_FilterSubtitleHash[3];  // 0x00B7CDA8
	static const char* m_FilterButtonText[3];  // 0x00B7CDC0
	static const char* m_FilterTitleHash[3];  // 0x00B7CD90
	static const char* m_FilterSubtitleObjectHash[3];  // 0x00B7CD9C
};
