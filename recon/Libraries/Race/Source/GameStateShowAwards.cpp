// The end of game awards: the "AWARDS" scene shows up to five awards (the "GROUP_1_TO_3/4/5"
// layouts), each with the winner's name, the award's title, description, gamer score, number,
// sticker and the winner's three profile stickers. It stays for ten seconds (or until skipped,
// except online) and then quits the game; the host of a network game ends the game first.
//
// m_texts holds five CSizedStringGen per award (name,
// two unused, gamer score, number). The k* names and the locals are descriptive guesses.
#include "CSizedStringGen.inl"

#include "CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/GameManager.h"
#include "GameState_ShowAwards.h"
#include "ResourceManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/Race/Source/Frontend/cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include <stdio.h>
#include <string.h>
#include "ToolSceneManager.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/UIDataFunctions.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

CSceneHelper g_ShowAwards_stringsScene;                        // 0x00C4F5D0  "POST_RACE_STRINGS"
static CSceneHelper g_Awards;                               // 0x00C4F630  "AWARDS"

namespace
{
	const unsigned int kNumTexts = 25;
	const unsigned int kTextsPerAward = 5;
	const unsigned int kText_Name = 0;
	const unsigned int kText_GamerScore = 3;
	const unsigned int kText_Number = 4;
	const unsigned int kTextSize = 0x40;
	const int kMaxAwards = 5;
	const int kMinColumns = 3;
	const unsigned int kNumPlayerStickers = 3;

	enum
	{
		kStep_WaitResources,
		kStep_Showing,
		kStep_Shown,
		kStep_Hiding,
		kStep_Done,
		kStep_Failed
	};

	const float kShowTime = 10.0f;

	const char* const kAwardsResource = "ui\\frontend\\Awards\\Awards";
	const char* const kStickersResource = "ui\\frontend\\Stickers\\Stickers";
	const char* const kStickerScene = "STICKERSIMAGES";
}

void GameState_ShowAwards::OnEnter()
{
	CaptureFocus(m_focus);
	for (unsigned int i = 0; i < kNumTexts; ++i)
	{
		m_texts[i] = new CSizedStringGen(kTextSize);
	}
	OnLoadResources();
	m_timer.m_fLimit = kShowTime;
	m_timer.m_fDuration = kShowTime;
	m_timer.m_fElapsed = 0.0f;
	m_step = kStep_Failed;
	if (g_ShowAwards_stringsScene.CreateScene("POST_RACE_STRINGS", true, 0))
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("POST_RACE_STRINGS"), 0, false, 1, false, "{A}", Hash("CONTINUE"), 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		m_step = kStep_WaitResources;
	}
}

void GameState_ShowAwards::OnLoadResources()
{
	g_pResourceManager->LoadResource(SlStringT<char>(kAwardsResource), ::eResourceType_SumoTool, false);
	g_pResourceManager->LoadResource(SlStringT<char>(kStickersResource), ::eResourceType_SumoTool, false);
}

void GameState_ShowAwards::OnUpdate()
{
	m_timer.m_fElapsed += SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	if (GetSceneManager() == 0 && m_step != kStep_Failed)
	{
		return;
	}
	CSceneHelper& scene = g_Awards;
	switch (m_step)
	{
	case kStep_WaitResources:
	{
		const bool ready = !g_pResourceManager->IsLoading(SlStringT<char>(kAwardsResource)) &&
			!g_pResourceManager->IsLoading(SlStringT<char>(kStickersResource));
		if (!ready)
		{
			break;
		}
		m_step = kStep_Failed;
		if (!scene.CreateScene("AWARDS", true, 0))
		{
			break;
		}
		scene.HideObject("GROUP_1_TO_3", true);
		scene.HideObject("GROUP_1_TO_4", true);
		scene.HideObject("GROUP_1_TO_5", true);

		int count = GetNumberOfAwardsToDisplay();
		if (count >= kMaxAwards)
		{
			count = kMaxAwards;
		}
		switch (count)
		{
		case 0:
		case 1:
		case 2:
		case 3:
			scene.ShowObject("GROUP_1_TO_3", true);
			// the three award layout hides the rows it does not use (but always keeps the first)
			for (int row = count + 1 < 2 ? 2 : count + 1; row <= 3; ++row)
			{
				char group[32];
				sprintf_s(group, sizeof(group), "GROUP_%d_1_TO_3", row);
				scene.HideObject(group, true);
			}
			break;
		case 4:
			scene.ShowObject("GROUP_1_TO_4", true);
			break;
		case 5:
			scene.ShowObject("GROUP_1_TO_5", true);
			break;
		default:
			scene.ShowObject("GROUP_1_TO_3", true);
			break;
		}

		const int columns = count < kMinColumns ? kMinColumns : count;
		int award = count;
		while (award != 0)
		{
			--award;
			CSizedStringGen** const texts = &m_texts[award * kTextsPerAward];
			char object[64];

			sprintf(object, "GAMERTAG_%d_1_TO_%d", award + 1, columns);
			strcpy_s(texts[kText_Name]->m_pBuffer, kTextSize, GetAwardsPlayerNameString(award));
			scene.ChangeObjectString(object, texts[kText_Name]);

			sprintf(object, "TITLE_TEXT_STRING_%d_1_TO_%d", award + 1, columns);
			scene.ChangeObjectString(object, GetAwardsAwardTitle(award), Hash("STICKERS"));

			sprintf(object, "AWARD_DESCRIPTION_%d_1_TO_%d", award + 1, columns);
			scene.ChangeObjectString(object, GetAwardsAwardDescription(award), Hash("STICKERS"));

			sprintf(object, "GAMER_SCORE_%d_1_TO_%d", award + 1, columns);
			strcpy_s(texts[kText_GamerScore]->m_pBuffer, kTextSize, GetAwardsAwardGamerScore(award));
			scene.ChangeObjectString(object, texts[kText_GamerScore]);

			sprintf(object, "AWARD_NUMBER_%d_1_TO_%d", award + 1, columns);
			strcpy_s(texts[kText_Number]->m_pBuffer, kTextSize, GetAwardsAwardNumber(award));
			scene.ChangeObjectString(object, texts[kText_Number]);

			sprintf(object, "AWARD_STICKER_%d_1_TO_%d", award + 1, columns);
			scene.SetNewTexture(object, GetAwardsAwardSticker(award), kStickerScene);

			unsigned int slot = kNumPlayerStickers;
			while (slot != 0)
			{
				--slot;
				sprintf(object, "GT_STICKER_%d_%d_1_TO_%d", slot + 1, award + 1, columns);
				scene.SetNewTexture(object, GetAwardsAwardPlayerSticker(award, slot), kStickerScene);
			}
		}
		scene.PlayObjectAnim("AWARDS", "ANIM_ON_START", "ANIM_ON_END", PLAYBACK_LINEAR, true);
		scene.WaitObjectAnim("AWARDS");
		m_step = kStep_Showing;
		break;
	}
	case kStep_Showing:
		if (scene.ObjectAnimFinished())
		{
			m_step = kStep_Shown;
		}
		break;
	case kStep_Shown:
		if (m_timer.m_fElapsed >= m_timer.m_fLimit ||
			(GetGameMode() != eGameMode_Online && InputSkip(cFrontEndManager::m_MasterPlayerDevice, 1, 1)))
		{
			scene.PlayObjectAnim("AWARDS", "ANIM_OFF_START", "ANIM_OFF_END", PLAYBACK_LINEAR, true);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
			m_step = kStep_Hiding;
		}
		break;
	case kStep_Hiding:
		if (scene.ObjectAnimFinished())
		{
			m_step = kStep_Done;
		}
		break;
	case kStep_Done:
	case kStep_Failed:
	{
		switch (GetGameMode())
		{
		case eGameMode_Online:
			if (Network_IsNetworkGame() && Network_AmIHost())
			{
				Network_EndGame();
			}
			// falls through: the awards scene goes in both modes
		case eGameMode_PartyPlay:
			if (ToolSceneManager()->IsSceneCreated(Hash("GRADS")))
			{
				ToolSceneManager()->KillScene(Hash("GRADS"));
			}
			break;
		}
		GameManager::ms_pSE_RTTI_SINGLETON->QuitGame();
		break;
	}
	}
}

void GameState_ShowAwards::OnExit()
{
	g_ShowAwards_stringsScene.Release();
	g_Awards.Release();
	for (unsigned int i = 0; i < kNumTexts; ++i)
	{
		delete m_texts[i];
	}
	ReleaseFocus(m_focus);
	g_pResourceManager->UnloadResource(SlStringT<char>(kStickersResource));
	g_pResourceManager->UnloadResource(SlStringT<char>(kAwardsResource));
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
}
