#pragma once
#include "TimeAttackBoardCache.h"
#include "cFrontEndScene.h"

namespace SumoNet { class NetOnlineId; }
class CSizedStringGen;
class TrackInfo;

class cTimeAttackSelect : public cFrontEndScene
{
public:
	virtual ~cTimeAttackSelect(); // 0x00872E50
	virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x00878010
	virtual void PreUpdate() override; // 0x00876BF0
	virtual void Update() override; // 0x00877110
	virtual void PostUpdate() override; // 0x00878130
	virtual void ClearData() override; // 0x00872900
	virtual void Finish() override; // 0x008729A0

	static unsigned int m_uiSelectedTA;  // 0x00C52D58
	static unsigned int m_uiSelectedTATrack;  // 0x00C52D5C
	static TimeAttackBoardCache m_SelectedLeaderboardCache;  // 0x00C52D60

	bool IsTrackSelectable(unsigned int gp, unsigned int track);  // 0x00867780
	cTimeAttackSelect();  // 0x00872190
	void UpdateLeaderboardCache();  // 0x008724C0
	void PopulateFriendTimesList();  // 0x00872630
	void GetLeaderboardFriendTimes();  // 0x00872700
	void SetupSpectreMetaData(int record);  // 0x00872730
	void SetupGhost();  // 0x00872890
	void HideAllTrackStuff();  // 0x00872A90
	void ClearSlots(bool gpScene);  // 0x00872B90
	void GetLeaderboardAttachment();  // 0x00872E90
	void UpdateProfileRank();  // 0x00872F10
	void OverrideTrackTextures(bool gpScene);  // 0x00873070
	TrackInfo* GetSelectedTrack();  // 0x00873B80
	void SetTrackNewToFalse();  // 0x00873CA0
	void HideAllGpStuff();  // 0x00873E30
	void OverrideInfoOffline(bool gpScene);  // 0x00874180
	void AttachIslands(bool forward);  // 0x00874980
	void OverrideInfoMixed(bool gpScene);  // 0x00874A30
	void Setup3dScene();  // 0x008757A0
	void GetLeaderboard();  // 0x00875810
	void LeaderboardUpdate();  // 0x00875870
	void OverrideTrophyTextures();  // 0x00875BF0
	void Navigate(unsigned int direction);  // 0x00875FD0
	bool NavigateTrack(unsigned int direction);  // 0x00876550
	bool IsGPSelectable(unsigned int gp);  // 0x008786D0

	bool m_goBack; // +0x1C
	char m_endGroup[50]; // +0x1D
	float m_idleTime; // +0x50
	CSizedStringGen* m_gamertagTexts[5]; // +0x54
	CSizedStringGen* m_timeTexts[5]; // +0x68
	CSizedStringGen* m_rankTexts[5]; // +0x7C
	CSizedStringGen* m_splitTexts[5]; // +0x90
	int m_boardState; // +0xA4
	TimeAttackBoardCache m_caches[50]; // +0xA8
	int m_selectedBoard; // +0x9CE8
	int m_readBoard; // +0x9CEC
	int m_list; // +0x9CF0
	char m_unknown9CF4[0x4];
	int m_ghostRecord; // +0x9CF8
	int m_ghostsLeft; // +0x9CFC
	unsigned char m_staffBeaten; // +0x9D00
	int m_pagesBack; // +0x9D04
	TrackInfo* m_pShownTrack; // +0x9D08
	char m_unknown9D0C[0x4];
};

int Leaderboards_StartReadAttachment(int filter, int board, int list, SumoNet::NetOnlineId* id);  // 0x00703DC0
int Leaderboards_UpdateReadAttachment(int board, int record);  // 0x00703DF0
bool Leaderboards_HasAttachment(int board, int record);  // 0x00704210

struct HotLapSpectre;
extern HotLapSpectre g_online_spectre_data[1];  // 0x00C53080  the ghost fetched by cTimeAttackSelect
