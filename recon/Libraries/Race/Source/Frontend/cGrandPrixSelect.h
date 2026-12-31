#pragma once
#include "cFrontEndScene.h"
#include "Libraries/Race/Source/RacingGame/c3dManager.h"

class CSizedStringGen;

class cGrandPrixSelect : public cFrontEndScene
{
public:
	virtual ~cGrandPrixSelect(); // 0x008568A0
	virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x008561C0
	virtual void PreUpdate() override; // 0x00857860
	virtual void Update() override; // 0x00857D90
	virtual void PostUpdate() override; // 0x00857FA0
	virtual void ClearData() override; // 0x00856230
	virtual void Finish() override; // 0x008562C0

	static unsigned int m_uiSelectedGP;  // 0x00C51D44

	cGrandPrixSelect();  // 0x00856040
	void SortOutArrows();  // 0x008563A0
	void MoveNavPanel(bool forward, bool holding);  // 0x00856480
	void SortOutHighlighter();  // 0x008565F0
	static void GetUpgradeAnimationNodes(unsigned int cup, char* animatorName, char* animationName, unsigned int bufferSize);  // 0x00856680
	void SetupTrophyMaterials(unsigned int cup);  // 0x00856700
	void SetCoinMaterial(unsigned int asset, int kind, unsigned int material, unsigned int slot, unsigned int texture);  // 0x00856800
	static void PlayUnlockAnimations(unsigned int cup);  // 0x00856950
	void SetupTrophyCoins(int first, int second);  // 0x00856C20
	void Setup3dScene();  // 0x00856D00
	void MoveCamera(unsigned int cup, bool forward);  // 0x00856DA0
	bool IsGPSelectable();  // 0x00856E80
	void OverrideInfo();  // 0x00856F60
	void SortOutNavPanel();  // 0x00857340
	void Navigate(unsigned int move);  // 0x00857730

	bool m_back; // +0x1C
	float m_idleTime; // +0x20
	CSizedStringGen* m_pBestTimeText; // +0x24
	CSizedStringGen* m_pPageText; // +0x28
	static unsigned int m_uiCurrentGP;  // 0x00C51D48
	static unsigned int m_uiCurrentGPRace;  // 0x00C51D4C
	static unsigned int m_UnlockedGP;  // 0x00C51D50
	static c3dManager::ObjectAnimation m_UpgradeAnimation;  // 0x00C51D94
	static SlStringT<char> m_CoinIdleNames[10];  // 0x00C51D98
	static c3dManager::ObjectAnimation m_CoinIdles[10];  // 0x00C51ED8
	static c3dManager::ObjectAnimation m_CoinAnimationFrom;  // 0x00C51F00
	static c3dManager::ObjectAnimation m_CoinAnimationTo;  // 0x00C51F04
};

void MiniLeaderboard_Hide();  // 0x00856020
bool cGrandPrixSelect_UpdateUnlockAnimations();  // 0x00856B10
