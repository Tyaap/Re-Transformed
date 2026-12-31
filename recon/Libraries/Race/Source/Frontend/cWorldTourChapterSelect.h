#pragma once
#include "cFrontEndScene.h"
#include "Libraries/Race/Source/RacingGame/c3dManager.h"

class CSizedStringGen;

class cWorldTourChapterSelect : public cFrontEndScene
{
public:
	virtual ~cWorldTourChapterSelect(); // 0x008BA650
	virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x008B98F0
	virtual void PreUpdate() override; // 0x008BB3D0
	virtual void Update() override; // 0x008BBB00
	virtual void PostUpdate() override; // 0x008B9960
	virtual void ClearData() override; // 0x008B9B40
	virtual void Finish() override; // 0x008B9BF0

	static unsigned int m_uiSelectedChapter;  // 0x00C55F1C
	unsigned int GetTrophyLocator(int offset);

	void OverrideGlobalsInfo();  // 0x008B9D10
	void SortOutArrows();  // 0x008B9D70
	void MoveNavPanel(bool forward, bool holding);  // 0x008B9E40
	void SortOutHighlighter();  // 0x008B9FC0
	void SetupTrophyCoins(int first, int second, bool forced);  // 0x008BA050
	static int GetCoin(unsigned int chapter);  // 0x008BA380
	cWorldTourChapterSelect();  // 0x008BA4A0
	void Setup3dScene();  // 0x008BA710
	void SortOutNavPanel();  // 0x008BA800
	void MoveCamera(unsigned int, bool forward);  // 0x008BAB20
	static void PlayUnlockAnimations(unsigned int chapter, bool flag);  // 0x008BAC50
	void OverrideChapterInfo();  // 0x008BB010

	CSizedStringGen* m_pStarsText; // +0x1C
	CSizedStringGen* m_pStarCountText; // +0x20
	CSizedStringGen* m_pPageText; // +0x24
	float m_idleTime; // +0x28
	bool m_back; // +0x2C
	unsigned int m_unknown30[7]; // +0x30
	static int m_CachedCoins[6];  // 0x00BB1528
	static unsigned int m_UnlockedChapter;  // 0x00C55F20
	static bool m_bPlayGalaxyUnlockAnimation;  // 0x00C55F24
	static SlStringT<char> m_CoinIdleNames[6];  // 0x00C55F68
	static c3dManager::ObjectAnimation m_CoinIdles[6];  // 0x00C56028
	static c3dManager::ObjectAnimation m_UpgradeAnimation;  // 0x00C56040
	static c3dManager::ObjectAnimation m_CoinAnimationFrom;  // 0x00C56044
	static c3dManager::ObjectAnimation m_CoinAnimationTo;  // 0x00C56048
	static c3dManager::ObjectAnimation m_GalaxyUnlockAnimation;  // 0x00C5604C
};

bool cWorldTourChapterSelect_UpdateUnlockAnimations();  // 0x008BADD0
void cWorldTourChapterSelect_ForgetAnimations();  // not in the original
