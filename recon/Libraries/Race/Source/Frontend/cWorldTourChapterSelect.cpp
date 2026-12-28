#include "cWorldTourChapterSelect.h"
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Race/Source/RacingGame/c3dManager.h"
#include "cButtonBar.h"
#include "cCareerMenu.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cHeaderHelper.h"
#include "cLicence.h"
#include "cMouseMenuHelper.h"
#include "cProgressUnlockHelpers.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "cUnlockPopupHelper.h"
#include "cWorldTourSelectEvent.h"
#include "SlCore/Common/MemAllocNew.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "Libraries/Race/Source/GenHashTable_AnnouncerHashes.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "cFrontEndScene.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <new>
#include <stdio.h>
#include <string.h>
#include <vector>
#include <stdlib.h>

// The chapter selection of the world tour (scene CHAPTER_SELECT_NEW with the STAR_PANEL showing the stars earned, over
// the 3D islands). The camera moves between the chapters' islands; each chapter shows its title, backer, stars and the
// characters it unlocks. Coming back from an event that unlocked the next chapter (cWorldTourSelectEvent::m_bGoToChapterSelect),
// the scene moves on to the new chapter by itself and plays its unlock. Confirm goes on to the event select, back to the
// career menu.
// Members: the stars text ("earned/possible", 0x32 characters), the star count text (10), the page text ("n/count", 0x32),
// the idle time (the announcer prompts after 30 seconds), going back, and the rest, cleared by the constructor, unused.
// The sixth (bonus) chapter is available when its chapter info (the sixth pointer of the chapter table) says it is unlocked.

namespace
{
	// Guessed: the names. The scene's steps in m_postUpdateStep: its parts triggered off, waiting for them.
	enum
	{
		kPostStep_Close = 0,
		kPostStep_Closing = 1
	};

	const char* gCameraNode = "se_camera_frontend_shotcam"; // 0x00BB1408  "se_camera_frontend_shotcam"
	const char* gCameraAnimatorNode = "se_animator_frontend_shotcam"; // 0x00BB140C  "se_animator_frontend_shotcam"
	const char* gCameraAnimation = "mainmove%02d";   // 0x00BB1410  "mainmove%02d"
	const char* gTrophyLocators[6] = {
		"se_animator_suntrophy", "se_animator_blizzardtrophy", "se_animator_lavatrophy", "se_animator_geartrophy",
		"se_animator_moontrophy", "se_animator_galaxytrophy"
	};  // 0x00BB1414  "se_animator_suntrophy" ..
	const char* gTrophyIdles[6] = {
		"glassidle", "stoneidle", "bronzeidle", "silveridle",
		"goldidle", "allstaridle"
	};  // 0x00BB142C  "glassidle", "stoneidle", .. "allstaridle"
	const char* gTrophyUpgrades[6] = {
		"upgradesuntrophy", "upgradeblizzardtrophy", "upgradelavatrophy", "upgradegeartrophy",
		"upgrademoontrophy", "upgradegalaxytrophy"
	};  // 0x00BB1444  "upgradesuntrophy" ..
	const char* gCoinTos[6] = { "dummy", "tostone", "tobronze", "tosilver", "togold", "toallstar" }; // 0x00BB145C  "dummy", "tostone", .. "toallstar"
	const char* gCoinFroms[6] = { "glassto", "stoneto", "bronzeto", "silverto", "goldto", "allstarto" }; // 0x00BB1474  "glassto", "stoneto", .. "allstarto"
	const char* gGalaxyTrophyModelNode = "se_entity_root_galaxytrophy"; // 0x00BB148C  "se_entity_root_galaxytrophy"
	const char* gGalaxyUnlockNode = "se_animator_island06"; // 0x00BB1490  "se_animator_island06"
	const char* gGalaxyUnlockAnimation = "galaxyunlock"; // 0x00BB1494  "galaxyunlock"
	unsigned int gTrophys[6] = { 26, 27, 28, 29, 30, 31 }; // 0x00BB1498 (also the chapters' island assets)
	unsigned int gTrophyMaterials[6][2] = { { 78, 79 },{ 82, 156 },{ 84, 85 },{ 88, 156 },{ 90, 156 },{ 92, 156 } }; // 0x00BB14B0  0x9C: none
	unsigned int gTrophyCoinMaterials[6][3] = { { 2, 4, 6 },{ 10, 12, 14 },{ 18, 20, 22 },{ 26, 28, 30 },{ 34, 36, 38 },{ 42, 44, 46 } };  // 0x00BB14E0 (three a chapter)

	const unsigned int kChapters = 6;
	const unsigned int kCoinEffectAsset = 27;
	// Guessed: the names. The scene's steps in m_preUpdateStep: the first frame (the island camera off), its parts triggered
	// on, waiting for them; after the transition when a chapter has just been unlocked, the unlock's steps.
	enum
	{
		kStep_Begin = 0,
		kStep_Open = 1,
		kStep_Opening = 2,
		kStep_UnlockWait1 = 10,
		kStep_UnlockWait2 = 11,
		kStep_UnlockMove = 12,
		kStep_UnlockArrive = 13,
		kStep_UnlockAnim = 14
	};

	const unsigned int kTextureSlot = 4;

	const char* gCameraEntityNode = 0;  // 0x00C55F18  (no writer found)
}

unsigned int g_cWorldTourChapterSelect_UnlockChapter;  // 0x00C55F20  the chapter PlayUnlockAnimations played
bool g_cWorldTourChapterSelect_UnlockFlag;  // 0x00C55F24  PlayUnlockAnimations' second argument
SlStringT<char> g_cWorldTourChapterSelect_GlassStates[6];  // 0x00C55F68  the trophy's idle animation
c3dManager::ObjectAnimation g_cWorldTourChapterSelect_TrophyStreams[6]; // 0x00C56028
c3dManager::ObjectAnimation g_cWorldTourChapterSelect_UpgradeAnimation; // 0x00C56040
c3dManager::ObjectAnimation g_cWorldTourChapterSelect_TrophyToAnimation; // 0x00C56044
c3dManager::ObjectAnimation g_cWorldTourChapterSelect_TrophyIdleAnimation; // 0x00C56048

int g_TrophyCoinForcedTypes[6] = { -1, -1, -1, -1, -1, -1 };  // 0x00BB1528 (-1 until set)

// The chapter trophy's upgrade, polled by the unlock pop-ups (cUnlockPopupHelper) until it says it has finished. It
// follows PlayUnlockAnimations.
c3dManager::ObjectAnimation g_cWorldTourChapterSelect_GalaxyAnimation; // 0x00C5604C

unsigned int cWorldTourChapterSelect::m_uiSelectedChapter;  // 0x00C55F1C

void cWorldTourChapterSelect::TouchMenu_AreaPressed(unsigned int area)
{
	const unsigned int page = area >> 8;
	const unsigned int chapter = area & 0xFF;
	if (page != 0)
	{
		return;
	}
	if (chapter == m_uiSelectedChapter)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, cFrontEndManager::Button_Accept);
	}
	else if (chapter > m_uiSelectedChapter)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, cFrontEndManager::Button_Right);
	}
	else
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, cFrontEndManager::Button_Left);
	}
}

// leaving: the header, bar, star panel and scene go off ("back" animations when going back), the
// touch helpers stop and the transition starts
void cWorldTourChapterSelect::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(m_back);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
		ToolSceneManager()->PlayObjectAnimByHash(Hash("STAR_PANEL\\MAINGROUP"), Hash("ON"), Hash("OFF"), PLAYBACK_LINEAR, true);
		if (m_back == 0)
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash("CHAPTER_SELECT_NEW\\MAINGROUP"), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, false);
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash("CHAPTER_SELECT_NEW\\MAINGROUP"), Hash("BACK_START"), Hash("BACK_END"), PLAYBACK_LINEAR, false);
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->ResetAreaStates();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->StartTransition();
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_LargePaneOff, OutputRouting_Main);
		m_postUpdateStep = kPostStep_Closing;
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished())
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("STAR_PANEL\\MAINGROUP")) != 0)
		{
			if (ToolSceneManager()->IsObjectAnimFinished(Hash("CHAPTER_SELECT_NEW\\MAINGROUP")) != 0 && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
			{
				NextState();
			}
		}
	}
}

void cWorldTourChapterSelect::ClearData()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	SceneManager* scenes = ToolSceneManager();
	scenes->KillScene(Hash("CHAPTER_SELECT_NEW"));
	scenes = ToolSceneManager();
	scenes->KillScene(Hash("STAR_PANEL"));
	scenes = ToolSceneManager();
	scenes->KillScene(Hash("POINTER_AREA"));
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->EnableIslandCamera(false);
}

// on to the event select (remembering every chapter's coin for its trophies), or back to the
// career menu
void cWorldTourChapterSelect::Finish()
{
	if (m_back != 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cCareerMenu", new ::cCareerMenu(), 3);
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cWorldTourSelectEvent", new ::cWorldTourSelectEvent(), 3);
	cWorldTourSelectEvent::m_bResetAssets = true;
	for (int chapter = 0; chapter < static_cast<int>(kChapters); ++chapter)
	{
		g_TrophyCoinForcedTypes[chapter] = ::cProgressUnlockHelpers::GetTrophyCoinType(static_cast<unsigned int>(chapter));
	}
}

void cWorldTourChapterSelect::OverrideGlobalsInfo()
{
	const unsigned int stars = static_cast<unsigned int>(FeGameDatabaseHelpers::GetStarsEarned());
	if (stars < 999)
	{
		CSizedStringGen* const text = m_pStarCountText;
		sprintf_s(text->m_pBuffer, 10, "%d", stars);
		ToolSceneManager()->ChangeTextObjectString(Hash("STAR_PANEL\\STAR_TEXT"), m_pStarCountText);
	}
}

void cWorldTourChapterSelect::SortOutArrows()
{
	SceneManager* scenes = ToolSceneManager();
	scenes->ShowObject(Hash("CHAPTER_SELECT_NEW\\ARROW_LEFT_GROUP"), true);
	scenes = ToolSceneManager();
	scenes->ShowObject(Hash("CHAPTER_SELECT_NEW\\ARROW_RIGHT_GROUP"), true);

	const unsigned int lastChapter = GameDatabase::m_pWTChapterInfo[5]->m_unlocked != 0 ? 5 : 4;
	if (m_uiSelectedChapter == 0)
	{
		ToolSceneManager()->HideObject(Hash("CHAPTER_SELECT_NEW\\ARROW_LEFT_GROUP"), true);
	}
	if (m_uiSelectedChapter == lastChapter)
	{
		ToolSceneManager()->HideObject(Hash("CHAPTER_SELECT_NEW\\ARROW_RIGHT_GROUP"), true);
	}
}

// slides the navigation panel to the next (forward) or previous chapter, or holds it on the
// selected one (holding), and takes the highlight off the selected node
void cWorldTourChapterSelect::MoveNavPanel(bool forward, bool holding)
{
	char from[50];
	char to[50];
	if (forward)
	{
		sprintf_s(from, sizeof(from), "POS_%d", m_uiSelectedChapter + 1);
		sprintf_s(to, sizeof(to), "POS_%d", m_uiSelectedChapter + 2);
	}
	else
	{
		sprintf_s(from, sizeof(from), "POS_%d", m_uiSelectedChapter + 1);
		sprintf_s(to, sizeof(to), "POS_%d", m_uiSelectedChapter);
	}
	if (!holding)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("CHAPTER_SELECT_NEW\\NAVIGATION_GROUP"), Hash(from), Hash(to), PLAYBACK_LINEAR, false);
	}
	else
	{
		sprintf_s(to, sizeof(to), "POS_%d", m_uiSelectedChapter + 1);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("CHAPTER_SELECT_NEW\\NAVIGATION_GROUP"), Hash(to), Hash(to), PLAYBACK_LINEAR, false);
	}
	sprintf_s(from, sizeof(from), "CHAPTER_SELECT_NEW\\NODE_%d", m_uiSelectedChapter + 1);
	ToolSceneManager()->PlayObjectAnimByHash(Hash(from), Hash("HILITE_OFF_START"), Hash("HILITE_OFF_END"), PLAYBACK_LINEAR, false);
}

// highlights the selected chapter's node (its "off" animation backwards)
void cWorldTourChapterSelect::SortOutHighlighter()
{
	char node[50];
	sprintf_s(node, sizeof(node), "CHAPTER_SELECT_NEW\\NODE_%d", m_uiSelectedChapter + 1);
	ToolSceneManager()->PlayObjectAnimByHash(Hash(node), Hash("HILITE_OFF_END"), Hash("HILITE_OFF_START"), PLAYBACK_LINEAR, false);
}

// the island asset of the chapter that far from the selected one, or none outside the chapters
unsigned int cWorldTourChapterSelect::GetTrophyLocator(int offset)
{
	const int chapter = static_cast<int>(m_uiSelectedChapter) + offset;
	if (chapter < 0 || chapter >= static_cast<int>(GameDatabase::m_uNumWTChapters))
	{
		return c3dManager::kNoAsset;
	}
	return gTrophys[chapter];
}

void cWorldTourChapterSelect::SetupTrophyCoins(int first, int second, bool forced)
{
	first = static_cast<int>(m_uiSelectedChapter) + first;
	second = static_cast<int>(m_uiSelectedChapter) + second;
	if (first >= 0 && first < static_cast<int>(GameDatabase::m_uNumWTChapters))
	{
		const int type = forced ? g_TrophyCoinForcedTypes[first] : ::cProgressUnlockHelpers::GetTrophyCoinType(static_cast<unsigned int>(first));
		const unsigned int slot = c3dManager::GetMaterialSlot(gTrophyCoinMaterials[first][0]);
		if (type == 3 || type == 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetMaterial(gTrophys[first], gTrophyCoinMaterials[first][0], slot);
		}
		else if (type == 1)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetMaterial(gTrophys[first], gTrophyCoinMaterials[first][1], slot);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(gTrophys[first], gTrophyCoinMaterials[first][1], kTextureSlot, static_cast<unsigned int>(type));
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(gTrophys[first], gTrophyCoinMaterials[first][1], kTextureSlot, static_cast<unsigned int>(type));
		}
		else if (type == 2)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetMaterial(gTrophys[first], gTrophyCoinMaterials[first][1], slot);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(gTrophys[first], gTrophyCoinMaterials[first][1], kTextureSlot, static_cast<unsigned int>(type));
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(gTrophys[first], gTrophyCoinMaterials[first][1], kTextureSlot, static_cast<unsigned int>(type));
		}
		else if (type == 4)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetMaterial(gTrophys[first], gTrophyCoinMaterials[first][1], slot);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(gTrophys[first], gTrophyCoinMaterials[first][1], kTextureSlot, 3);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(gTrophys[first], gTrophyCoinMaterials[first][1], kTextureSlot, 3);
		}
		else if (type == 5)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetMaterial(gTrophys[first], gTrophyCoinMaterials[first][2], slot);
		}
	}
	if (second >= 0 && second < static_cast<int>(GameDatabase::m_uNumWTChapters))
	{
		const int type = ::cProgressUnlockHelpers::GetTrophyCoinType(static_cast<unsigned int>(second));
		const unsigned int slot = c3dManager::GetMaterialSlot(gTrophyCoinMaterials[second][0]);
		if (type == 3 || type == 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetMaterial(gTrophys[second], gTrophyCoinMaterials[second][0] + 1, slot);
		}
		else if (type == 1)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetMaterial(gTrophys[second], gTrophyCoinMaterials[second][1] + 1, slot);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(gTrophys[second], gTrophyCoinMaterials[second][1] + 1,
				kTextureSlot, static_cast<unsigned int>(type));
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(gTrophys[second], gTrophyCoinMaterials[second][1] + 1,
				kTextureSlot, static_cast<unsigned int>(type));
		}
		else if (type == 2)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetMaterial(gTrophys[second], gTrophyCoinMaterials[second][1] + 1, slot);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(gTrophys[second], gTrophyCoinMaterials[second][1] + 1,
				kTextureSlot, static_cast<unsigned int>(type));
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(gTrophys[second], gTrophyCoinMaterials[second][1] + 1,
				kTextureSlot, static_cast<unsigned int>(type));
		}
		else if (type == 4)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetMaterial(gTrophys[second], gTrophyCoinMaterials[second][1] + 1, slot);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(gTrophys[second], gTrophyCoinMaterials[second][1] + 1, kTextureSlot, 3);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(gTrophys[second], gTrophyCoinMaterials[second][1] + 1, kTextureSlot, 3);
		}
		else if (type == 5)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetMaterial(gTrophys[second], gTrophyCoinMaterials[second][2] + 1, slot);
		}
	}
}

// the chapter trophy's material from the stars of its events: 5 every event at four stars or more,
// 4 every event at three, 3 every event at two, 2 every event at one, and the mixes in between;
// otherwise the "played" flag of the last event with a star
int cWorldTourChapterSelect::GetCoin(unsigned int chapter)
{
	const WTChapterInfo* const info = GameDatabase::m_pWTChapterInfo[chapter];
	int one = 0;
	int two = 0;
	int three = 0;
	int four = 0;
	char flag = 0;
	for (unsigned int node = 0; node < info->m_numNodes; ++node)
	{
		const WTBaseNodeInfo* const record = &info->m_nodes[node];
		if (record->m_islandType == Hash("Event"))
		{
			const unsigned int stars = record->m_stars;
			if (stars > 3)
			{
				++four;
			}
			if (stars > 2)
			{
				++three;
			}
			if (stars > 1)
			{
				++two;
			}
			if (stars != 0)
			{
				flag = record->m_endNode;
				++one;
			}
		}
	}
	const int events = info->m_numEvents;
	if (four == events)
	{
		return 5;
	}
	if (three == events)
	{
		return 4;
	}
	if (two == events)
	{
		return 3;
	}
	if (one == events)
	{
		return 2;
	}
	if (four + three == events)
	{
		return 4;
	}
	if (three + two == events)
	{
		return 3;
	}
	if (two + one == events)
	{
		return 2;
	}
	if (four + three + two == events)
	{
		return 3;
	}
	if (three + two + one == events || four + three + two + one == events)
	{
		return 2;
	}
	return flag != 0;
}

cWorldTourChapterSelect::cWorldTourChapterSelect()
{
	for (unsigned int word = 0; word < 7; ++word)
	{
		m_unknown30[word] = 0;
	}
	m_pStarsText = new CSizedStringGen(50);
	m_pStarCountText = new CSizedStringGen(10);
	m_pPageText = new CSizedStringGen(50);
	m_idleTime = 0.0f;
	m_back = 0;
}

cWorldTourChapterSelect::~cWorldTourChapterSelect()
{
	delete m_pStarsText;
	delete m_pStarCountText;
	delete m_pPageText;
}

// every island with its materials, the coins of the selected chapter and the next, and the two
// islands for navigation
void cWorldTourChapterSelect::Setup3dScene()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayFrontEndShotCamera();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ResetAssets();
	for (unsigned int chapter = 0; chapter < kChapters; ++chapter)
	{
		for (unsigned int i = 0; i < 2; ++i)
		{
			if (gTrophyMaterials[chapter][i] != 156)
			{
				c3dManager* const islands = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager;
				islands->SetAssetMaterial(gTrophys[chapter], gTrophyMaterials[chapter][i],
					c3dManager::GetMaterialSlot(gTrophyMaterials[chapter][i]));
			}
		}
	}
	SetupTrophyCoins(0, 1, true);
	const unsigned int next = GetTrophyLocator(1);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->AttachAssetsForNavigation(GetTrophyLocator(0), next);
}

// every chapter's node (highlighted when unlocked), state and link to the next chapter; coming
// back to unlock a chapter, the last unlocked one still shows locked, then the highlighter's loop
// and the arrows
void cWorldTourChapterSelect::SortOutNavPanel()
{
	char object[50];
	unsigned int lastUnlocked = 0;
	for (unsigned int chapter = 0; chapter < kChapters; ++chapter)
	{
		sprintf_s(object, sizeof(object), "CHAPTER_SELECT_NEW\\NODE_%d", chapter + 1);
		if (GameDatabase::m_pWTChapterInfo[chapter]->m_unlocked != 0)
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("HILITE_ON_END"), Hash("HILITE_ON_END"), PLAYBACK_LINEAR, true);
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("HILITE_ON_START"), Hash("HILITE_ON_START"), PLAYBACK_LINEAR, true);
		}
		sprintf_s(object, sizeof(object), "CHAPTER_SELECT_NEW\\NODE_STATE_%d", chapter + 1);
		if (!(GameDatabase::m_pWTChapterInfo[chapter]->m_unlocked != 0))
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("LOCKED"), Hash("LOCKED"), PLAYBACK_LINEAR, true);
		}
		else
		{
			lastUnlocked = chapter;
			ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("UNLOCKED"), Hash("UNLOCKED"), PLAYBACK_LINEAR, true);
		}
		const WTChapterInfo* const next = GameDatabase::m_pWTChapterInfo[chapter + 1];
		if (chapter != kChapters - 1 && next != 0)
		{
			sprintf_s(object, sizeof(object), "CHAPTER_SELECT_NEW\\LINK_STATE_%d", chapter + 1);
			if (next->m_unlocked != 0)
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("UNLOCKED"), Hash("UNLOCKED"), PLAYBACK_LINEAR, true);
			}
			else
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("LOCKED"), Hash("LOCKED"), PLAYBACK_LINEAR, true);
			}
		}
	}
	if (cWorldTourSelectEvent::m_bGoToChapterSelect)
	{
		sprintf_s(object, sizeof(object), "CHAPTER_SELECT_NEW\\LINK_STATE_%d", lastUnlocked);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("LOCKED"), Hash("LOCKED"), PLAYBACK_LINEAR, true);
		sprintf_s(object, sizeof(object), "CHAPTER_SELECT_NEW\\NODE_%d", lastUnlocked + 1);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("HILITE_ON_START"), Hash("HILITE_ON_START"), PLAYBACK_LINEAR, true);
	}
	ToolSceneManager()->PlayObjectAnimByHash(Hash("CHAPTER_SELECT_NEW\\HIGHLIGHTER_ANIMS"), Hash("ARROW_LOOP_START"),
		Hash("ARROW_LOOP_START"), Hash("ARROW_LOOP_END"), PLAYBACK_LINEAR, -1, true);
	SortOutArrows();
}

// the camera moves to the next (forward) or previous chapter's island
void cWorldTourChapterSelect::MoveCamera(unsigned int, bool forward)
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ResetAssets();
	unsigned int from;
	unsigned int to;
	if (!forward)
	{
		to = GetTrophyLocator(0);
		from = GetTrophyLocator(-1);
	}
	else
	{
		to = GetTrophyLocator(1);
		from = GetTrophyLocator(0);
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->AttachAssetsForNavigation(from, to);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayNavigationAnimation(forward);
}

// the chapter trophy's idle for its coin, remembered as its glass state
void cWorldTourChapterSelect_PlayTrophyIdle(unsigned int chapter)
{
	const char* const idle = gTrophyIdles[cWorldTourChapterSelect::GetCoin(chapter)];
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayObjectAnimationOnNode(g_cWorldTourChapterSelect_TrophyStreams[chapter], gTrophyLocators[chapter], idle, true, true);
	g_cWorldTourChapterSelect_GlassStates[chapter] = idle;
}

// not in the original: the front end's package is about to go, and the animations held here with it (the next trophy
// upgrade stopped the last session's, writing into freed memory)
void cWorldTourChapterSelect_ForgetAnimations()
{
	for (unsigned int chapter = 0; chapter < 6; ++chapter)
	{
		g_cWorldTourChapterSelect_TrophyStreams[chapter].m_pStream = 0;
	}
	g_cWorldTourChapterSelect_UpgradeAnimation.m_pStream = 0;
	g_cWorldTourChapterSelect_TrophyToAnimation.m_pStream = 0;
	g_cWorldTourChapterSelect_TrophyIdleAnimation.m_pStream = 0;
	g_cWorldTourChapterSelect_GalaxyAnimation.m_pStream = 0;
}

// the chapter trophy's upgrade: the island's upgrade animation, the trophy's change from its
// glass state (the matching "...to" animation, "glassto" without one) and the chapter camera
void cWorldTourChapterSelect::PlayUnlockAnimations(unsigned int chapter, bool flag)
{
	const SlStringT<char>& state = g_cWorldTourChapterSelect_GlassStates[chapter];
	g_cWorldTourChapterSelect_UpgradeAnimation.m_pStream = 0;
	g_cWorldTourChapterSelect_TrophyToAnimation.m_pStream = 0;
	g_cWorldTourChapterSelect_TrophyIdleAnimation.m_pStream = 0;
	const char* glass = gTrophyIdles[0];
	if (state.m_pData != 0 && state.m_pData[0] != 0)
	{
		glass = state.AsChar();
	}
	const char* change = gCoinFroms[0];
	for (unsigned int i = 0; i < 6; ++i)
	{
		if (strcmp(gTrophyIdles[i], glass) == 0)
		{
			change = gCoinFroms[i];
			break;
		}
	}
	g_cWorldTourChapterSelect_UnlockFlag = flag;
	SeInstanceAnimationStreamNode*& stream = g_cWorldTourChapterSelect_TrophyStreams[chapter].m_pStream;
	if (stream != 0)
	{
		stream->Stop();
		stream->m_weight = 0.0f;
		stream = 0;
	}
	char animator[64];
	sprintf_s(animator, sizeof(animator), "se_animator_island%02d", chapter + 1);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayObjectAnimationOnNode(g_cWorldTourChapterSelect_UpgradeAnimation, animator, gTrophyUpgrades[chapter], true, false);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayObjectAnimationOnNode(g_cWorldTourChapterSelect_TrophyToAnimation, gTrophyLocators[chapter], change, true, false);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayCameraAnimation("se_entity_camerachapter01", "se_animator_camerachapter01", "se_camera_maincamerachapter01",
		gTrophyUpgrades[chapter], true);
	g_cWorldTourChapterSelect_UnlockChapter = chapter;
}

// the trophy's change (from the coin's "to..." animation, none for "dummy") then its idle; with
// the flag set (the last chapter) the galaxy island's unlock follows: its trophy shown, the
// unlock and its camera, the sixth join opened, and the shot camera moves back to the chapter
bool cWorldTourChapterSelect_UpdateTrophyUnlock()
{
	if ((g_cWorldTourChapterSelect_TrophyToAnimation.m_pStream != 0 &&
		g_cWorldTourChapterSelect_TrophyToAnimation.m_pStream->m_playing == 0) &&
		g_cWorldTourChapterSelect_TrophyIdleAnimation.m_pStream == 0)
	{
		const char* const change = gCoinTos[cWorldTourChapterSelect::GetCoin(g_cWorldTourChapterSelect_UnlockChapter)];
		if (strcmp(change, gCoinTos[0]) == 0)
		{
			cWorldTourChapterSelect_PlayTrophyIdle(g_cWorldTourChapterSelect_UnlockChapter);
			return true;
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayObjectAnimationOnNode(g_cWorldTourChapterSelect_TrophyIdleAnimation,
			gTrophyLocators[g_cWorldTourChapterSelect_UnlockChapter],
			change, true, false);
	}
	if (!g_cWorldTourChapterSelect_UnlockFlag)
	{
		if (g_cWorldTourChapterSelect_TrophyIdleAnimation.m_pStream != 0 && g_cWorldTourChapterSelect_TrophyIdleAnimation.m_pStream->m_playing == 0)
		{
			cWorldTourChapterSelect_PlayTrophyIdle(g_cWorldTourChapterSelect_UnlockChapter);
			return true;
		}
		return false;
	}
	if ((g_cWorldTourChapterSelect_TrophyIdleAnimation.m_pStream != 0 &&
		g_cWorldTourChapterSelect_TrophyIdleAnimation.m_pStream->m_playing == 0) &&
		g_cWorldTourChapterSelect_GalaxyAnimation.m_pStream == 0)
	{
		SeGraphNode* const trophy = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->FindSceneNode(gGalaxyTrophyModelNode);
		if (trophy != 0)
		{
			trophy->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayObjectAnimationOnNode(g_cWorldTourChapterSelect_GalaxyAnimation, gGalaxyUnlockNode,
			gGalaxyUnlockAnimation, true, false);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayCameraAnimation("se_entity_camerachapter01", "se_animator_camerachapter01", "se_camera_maincamerachapter01",
			gGalaxyUnlockAnimation, true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->UnlockJoin(5, true);
	}
	if (g_cWorldTourChapterSelect_GalaxyAnimation.m_pStream != 0 && g_cWorldTourChapterSelect_GalaxyAnimation.m_pStream->m_playing == 0)
	{
		cWorldTourChapterSelect_PlayTrophyIdle(g_cWorldTourChapterSelect_UnlockChapter);
		char animation[16];
		sprintf_s(animation, sizeof(animation), gCameraAnimation, cWorldTourChapterSelect::m_uiSelectedChapter);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayCameraAnimationLooped(gCameraEntityNode, gCameraAnimatorNode, gCameraNode,
			animation);
		return true;
	}
	return false;
}

// the selected chapter's title (or "locked"), backer, stars, the characters it unlocks (half
// unlocked until earned) and the page number
void cWorldTourChapterSelect::OverrideChapterInfo()
{
	const WTChapterInfo* const info = GameDatabase::m_pWTChapterInfo[m_uiSelectedChapter];
	if (info->m_unlocked == 0)
	{
		ToolSceneManager()->ChangeTextObjectString(Hash("CHAPTER_SELECT_NEW\\CHAPTER_TITLE"), Hash("LOCKED"));
	}
	else
	{
		ToolSceneManager()->ChangeTextObjectString(Hash("CHAPTER_SELECT_NEW\\CHAPTER_TITLE"), Hash(info->m_sumoToolRefString));
	}
	ToolSceneManager()->SetNewTexture(Hash("CHAPTER_SELECT_NEW\\CHAPTER_BACKER"), static_cast<unsigned int>(info->m_backgroundHash));
	const int possible = FeGameDatabaseHelpers::GetStarsPossibleInChapterIndex(m_uiSelectedChapter);
	const int earned = FeGameDatabaseHelpers::GetStarsEarnedInChapterIndex(m_uiSelectedChapter);
	CSizedStringGen* const stars = m_pStarsText;
	sprintf_s(stars->m_pBuffer, 50, "%d/%d", earned, possible);
	ToolSceneManager()->ChangeTextObjectString(Hash("CHAPTER_SELECT_NEW\\STARS_EARNED_TEXT"), stars);
	const std::vector<RacerInfo*> racers = FeGameDatabaseHelpers::GetWTChapterCharacterUnlocks(m_uiSelectedChapter, true);
	const unsigned int count = static_cast<unsigned int>(racers.size());
	char object[50];
	if (count < 2)
	{
		for (unsigned int slot = count + 1; slot < 3; ++slot)
		{
			sprintf_s(object, sizeof(object), "CHAPTER_SELECT_NEW\\CHARACTER_%d", slot);
			ToolSceneManager()->HideObject(Hash(object), true);
		}
	}
	for (unsigned int slot = 0; slot < count; ++slot)
	{
		sprintf_s(object, sizeof(object), "CHAPTER_SELECT_NEW\\CHARACTER_%d", slot + 1);
		ToolSceneManager()->ShowObject(Hash(object), true);
		sprintf_s(object, sizeof(object), "CHAPTER_SELECT_NEW\\CHAR_%d", slot + 1);
		const RacerInfo* const racer = racers[slot];
		if (racer->m_unlocked == 0)
		{
			ToolSceneManager()->SetNewTexture(Hash(object), Hash("HalfUnlocked_Normal.tga"));
		}
		else
		{
			ToolSceneManager()->SetNewTexture(Hash(object), racer->m_charSelectIconHash);
		}
	}
	if (count == 1)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("CHAPTER_SELECT_NEW\\CHARACTER_NUMBER"), Hash("1_CHAR"), Hash("1_CHAR"), PLAYBACK_LINEAR, true);
	}
	else if (count == 2)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("CHAPTER_SELECT_NEW\\CHARACTER_NUMBER"), Hash("2_CHAR"), Hash("2_CHAR"), PLAYBACK_LINEAR, true);
	}
	CSizedStringGen* const page = m_pPageText;
	sprintf_s(page->m_pBuffer, 50, "%d/%d", m_uiSelectedChapter + 1, (GameDatabase::m_pWTChapterInfo[5]->m_unlocked != 0 ? 5 : 4) + 1);
	ToolSceneManager()->ChangeTextObjectString(Hash("CHAPTER_SELECT_NEW\\PAG_IND_TEXT"), page);
}

// the music and the coins remembered for the trophies, then the scene comes on (without the bonus
// chapter until it is available) with the touch areas and the button bar; once on: the unlock
// popups and the announcer, or (a chapter just unlocked) the move to the new chapter, its unlock
// animations and the coin effect
void cWorldTourChapterSelect::PreUpdate()
{
	char object[50];
	const int step = m_preUpdateStep;
	if (step == kStep_Begin)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->DisableIslandCamera(true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(cFrontEndManager::FE_Music_WorldTour, OutputRouting_Main);
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_LargePaneOn, OutputRouting_Main);
		for (int chapter = 0; chapter < static_cast<int>(kChapters); ++chapter)
		{
			if (g_TrophyCoinForcedTypes[chapter] == -1)
			{
				g_TrophyCoinForcedTypes[chapter] = ::cProgressUnlockHelpers::GetTrophyCoinType(static_cast<unsigned int>(chapter));
			}
		}
		m_preUpdateStep = kStep_Open;
		return;
	}
	if (step == kStep_Open)
	{
		if (static_cast<char>(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_inTransition) != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}
		Setup3dScene();
		cHeaderHelper* const header = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader;
		header->SetDetails(Hash("MENUSCENE"), Hash("TITLE_CHAPTER_SELECT"), Hash("SELECTACHAPTER"), 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		ToolSceneManager()->CreateScene(Hash("CHAPTER_SELECT_NEW"), true, 0);
		ToolSceneManager()->CreateScene(Hash("STAR_PANEL"), true, 0);
		ToolSceneManager()->CreateScene(Hash("POINTER_AREA"), true, 0);
		OverrideGlobalsInfo();
		OverrideChapterInfo();
		ToolSceneManager()->PlayObjectAnimByHash(Hash("STAR_PANEL\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("CHAPTER_SELECT_NEW\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, false);
		SortOutHighlighter();
		SortOutNavPanel();
		MoveNavPanel(true, true);
		unsigned int count = 6;
		if (GameDatabase::m_pWTChapterInfo[5]->m_unlocked == 0)
		{
			ToolSceneManager()->HideObject(Hash("CHAPTER_SELECT_NEW\\NODE_6"), true);
			ToolSceneManager()->HideObject(Hash("CHAPTER_SELECT_NEW\\LINK_GROUP_5"), true);
			count = 5;
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("CHAPTER_SELECT_NEW\\GLASS_CYAN_%d"), 0, 1,
			::cTouchMenuArea::AreaType_Touch, count, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("POINTER_AREA\\RIGHT_POINTER"),
			::cFrontEndManager::Button_Accept, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cMouseMenuHelper* const mouse = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper;
		mouse->m_pListener = this;
		mouse->Start();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
		cButtonBar* const bar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
		const unsigned int licence = Hash("LICENCE");
		const unsigned int back = Hash("BACK");
		const unsigned int select = Hash("SELECT");
		bar->SetText(Hash("MENUSCENE"), 0, true, 3, false, "{A}", select, "{B}", back, "{Y}", licence, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		m_preUpdateStep = kStep_Opening;
		return;
	}
	if (step == kStep_Opening)
	{
		if (!cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() || !cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished())
		{
			return;
		}
		const unsigned int group = Hash("CHAPTER_SELECT_NEW\\MAINGROUP");
		if (::GetSceneManager()->IsObjectAnimFinished(group) == 0 || !cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
		{
			return;
		}
		if (cWorldTourSelectEvent::m_bGoToChapterSelect)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
			m_preUpdateStep = kStep_UnlockWait1;
			return;
		}
		cUnlockPopupHelper::m_FromScreenHash = Hash("cWorldTourChapterSelect");
		if (::cProgressUnlockHelpers::GetNumberOfFrontendUnlocks() != 0)
		{
			cUnlockPopupHelper* const popup = new (kMemAlloc) cUnlockPopupHelper();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cUnlockPopupHelper", popup, 55);
		}
		cUnlockPopupHelper::m_bJustTriggeredUnlockPopup = false;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
		Announcer::PlayAnnouncerShout(HASH_Tour_Select, 0, 0, 2000);
		NextState();
		return;
	}
	if (step == kStep_UnlockWait1)
	{
		m_preUpdateStep = kStep_UnlockWait2;
		return;
	}
	if (step == kStep_UnlockWait2)
	{
		m_preUpdateStep = kStep_UnlockMove;
		return;
	}
	if (step == kStep_UnlockMove)
	{
		MoveCamera(m_uiSelectedChapter + 1, true);
		MoveNavPanel(true, false);
		m_idleTime = 0.0f;
		m_uiSelectedChapter += 1;
		SortOutArrows();
		SortOutHighlighter();
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_Navigate, OutputRouting_Main);
		m_preUpdateStep = kStep_UnlockArrive;
		return;
	}
	if (step == kStep_UnlockArrive)
	{
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->IsNavigating() != 0)
		{
			return;
		}
		Announcer::PlayAnnouncerShout(HASH_NewTour_Unlocked, 0, 0, 2000);
		sprintf_s(object, sizeof(object), "CHAPTER_SELECT_NEW\\NODE_%d", m_uiSelectedChapter + 1);
		::GetSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("UNLOCK_START"), Hash("UNLOCK_END"), PLAYBACK_LINEAR, true);
		sprintf_s(object, sizeof(object), "CHAPTER_SELECT_NEW\\LINK_GROUP_%d", m_uiSelectedChapter);
		::GetSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("UNLOCK_START"), Hash("UNLOCK_END"), PLAYBACK_LINEAR, true);
		// the coin switch effect on the second chapter island comes on (flags bits 0..2)
		SeGraphNode* const root = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->GetAssetRootNode(kCoinEffectAsset);
		if (root != 0)
		{
			const SePtr<SeGraphNode > effect(root->FindNodeByName("Coin_switch_effect_PS").Get());
			if (effect.Get() != 0)
			{
				effect->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, 0);
			}
		}
		SetupTrophyCoins(0, 1, false);
		m_preUpdateStep = kStep_UnlockAnim;
		return;
	}
	if (step == kStep_UnlockAnim)
	{
		// the link's unlock, started last in the step before
		sprintf_s(object, sizeof(object), "CHAPTER_SELECT_NEW\\LINK_GROUP_%d", m_uiSelectedChapter);
		const unsigned int group = Hash(object);
		if (::GetSceneManager()->IsObjectAnimFinished(group) == 0)
		{
			return;
		}
		cWorldTourSelectEvent::m_bGoToChapterSelect = false;
		NextState();
	}
}

// confirm (an unlocked chapter: the announcer says its name), back, left / right between the
// chapters (not while the camera moves), the licence; the announcer prompts after 30 idle seconds
void cWorldTourChapterSelect::Update()
{
	if (cUnlockPopupHelper::m_bTriggeredUnlockPopup || cLicence::m_bTriggeredLicence)
	{
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
	if (m_state != kSceneState_Update)
	{
		return;
	}
	OverrideChapterInfo();
	const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
	bool moved = false;
	if ((buttons & cFrontEndManager::Button_Accept) != 0)
	{
		if (!(GameDatabase::m_pWTChapterInfo[m_uiSelectedChapter]->m_unlocked != 0))
		{
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_Error, OutputRouting_Main);
		}
		else
		{
			m_idleTime = 0.0f;
			Announcer::PlayAnnouncerShout(
				GameDatabase::m_pWTChapterInfo[m_uiSelectedChapter]->m_audio, 0, 0, 2000);
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
			NextState();
		}
	}
	else if ((buttons & cFrontEndManager::Button_Cancel) != 0)
	{
		m_idleTime = 0.0f;
		m_back = 1;
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_Back, OutputRouting_Main);
		NextState();
	}
	else if ((buttons & cFrontEndManager::Button_Right) != 0)
	{
		if (m_uiSelectedChapter < static_cast<unsigned int>(GameDatabase::m_pWTChapterInfo[5]->m_unlocked != 0 ? 5 : 4) &&
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->IsCameraAnimating() == 0)
		{
			SetupTrophyCoins(0, 1, false);
			MoveCamera(m_uiSelectedChapter + 1, true);
			MoveNavPanel(true, false);
			m_idleTime = 0.0f;
			m_uiSelectedChapter += 1;
			moved = true;
		}
	}
	else if ((buttons & cFrontEndManager::Button_Left) != 0)
	{
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->IsCameraAnimating() == 0 && m_uiSelectedChapter != 0)
		{
			SetupTrophyCoins(-1, 0, false);
			m_idleTime = 0.0f;
			MoveCamera(m_uiSelectedChapter, false);
			MoveNavPanel(false, false);
			m_uiSelectedChapter -= 1;
			moved = true;
		}
	}
	else if ((buttons & cFrontEndManager::Button_Y) != 0)
	{
		m_idleTime = 0.0f;
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
		cLicence::SetLicenceType(false, 0);
		cLicence* const licence = new (kMemAlloc) cLicence();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", licence, 55);
	}
	else
	{
		m_idleTime += SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime;
		if (m_idleTime > kIdlePromptTime)
		{
			Announcer::PlayAnnouncerShout(HASH_Tour_Select, 0, 0, 2000);
			m_idleTime = 0.0f;
		}
	}
	if (moved)
	{
		SortOutArrows();
		SortOutHighlighter();
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_Navigate, OutputRouting_Main);
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->UpdateNavigationAnimation();
}
