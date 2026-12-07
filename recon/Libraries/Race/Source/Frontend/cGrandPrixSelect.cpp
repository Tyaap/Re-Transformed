#include "Libraries/Race/Source/Frontend/cGrandPrixSelect.h"
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/Frontend/cGameDatabaseHelpers.h"
#include "GPEventInfo.h"

#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "Libraries/SumoPlatform/Common/SumoFriendList.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoUser.h"
#include "Libraries/SumoPlatform/Common/SumoUserManager.h"

#include "Libraries/Race/Source/RacingGame/c3dManager.h"
#include "cButtonBar.h"
#include "cCareerMenu.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cGrandPrixDiffSelect.h"
#include "cHeaderHelper.h"
#include "cLicence.h"
#include "cMiniLeaderboard.h"
#include "Libraries/Race/Source/LeaderboardFEHelpers.h"
#include "cMouseMenuHelper.h"
#include "cProgressUnlockHelpers.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "cUnlockPopupHelper.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include <new>
#include <stdio.h>
#include <vector>
#include "AnnouncerShoutHashes.h"
#include <stdlib.h>
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include <float.h>
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Frontend/cFrontEndScene.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

unsigned int g_cGrandPrixSelect_DefaultGP;                                   // 0x00C51D48  Hash("GP1") once
unsigned int g_cGrandPrixSelect_DefaultGPEvent;                              // 0x00C51D4C  Hash("gp1ev1") once
unsigned int g_cGrandPrixSelect_UnlockCup;                                   // 0x00C51D50  the cup PlayUnlockAnimations played
::c3dManager::ObjectAnimation g_cGrandPrixSelect_UpgradeAnimation; // 0x00C51D94
unsigned int g_OnLaunchHash = SlStringIdHash<9>::Calc("OnLaunch", kFnvOffsetBasis);                                              // 0x00C51D28
SlStringT<char> g_cGrandPrixSelect_GlassStates[10];                       // 0x00C51D98  the trophy's glass animation
::c3dManager::ObjectAnimation g_cGrandPrixSelect_TrophyStreams[10]; // 0x00C51ED8
::c3dManager::ObjectAnimation g_cGrandPrixSelect_TrophyToAnimation; // 0x00C51F00
::c3dManager::ObjectAnimation g_cGrandPrixSelect_TrophyIdleAnimation; // 0x00C51F04
namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: the first frame (the island camera off), its parts triggered on, waiting for them.
	enum
	{
		kPreStep_Begin = 0,
		kPreStep_Open = 1,
		kPreStep_Opening = 2
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: its parts triggered off, waiting for them.
	enum
	{
		kPostStep_Close = 0,
		kPostStep_Closing = 1
	};

	const char* gTrophyIdles[4][3] = { { "bronzeidle01", "bronzeidle02", "bronzeidle03" },{ "silveridle01", "silveridle02", "silveridle03" },{ "goldidle01", "goldidle02", "goldidle03" },{ "allstaridle01", "allstaridle02", "allstaridle03" } }; // 0x00BA2B34  "bronzeidle01" .. "allstaridle03"
	const char* gCoinTos[4][3] = { { "tobronze01", "tobronze02", "tobronze03" },{ "tosilver01", "tosilver02", "tosilver03" },{ "togold01", "togold02", "togold03" },{ "toallstar01", "toallstar02", "toallstar03" } }; // 0x00BA2B64  "tobronze01" .. "toallstar03"
	const char* gCoinFroms[4][3] = { { "bronzeto01", "bronzeto02", "bronzeto03" },{ "silverto01", "silverto02", "silverto03" },{ "goldto01", "goldto02", "goldto03" },{ "allstarto01", "allstarto02", "allstarto03" } }; // 0x00BA2B94  "bronzeto01" .. "allstarto03"
	unsigned int gTrophys[10] = { 0x20, 0x21, 0x22, 0x23, 0x24, 0x20, 0x21, 0x22, 0x23, 0x24 }; // 0x00BA2BC4  0x20..0x24, twice
	unsigned int gCoinTextures[13] = { 5, 8, 7, 6, 0xB, 0xA, 9, 0xE, 0xD, 0xC, 0x11, 0x10, 0xF }; // 0x00BA2BEC  per trophy coin type
	unsigned int gDefaultTrophyMaterials[10][2] = { { 0x66, 0x67 },{ 0x72, 0x73 },{ 0x7E, 0x7F },{ 0x8A, 0x8B },{ 0x96, 0x97 },{ 0x66, 0x67 },{ 0x72, 0x73 },{ 0x7E, 0x7F },{ 0x8A, 0x8B },{ 0x96, 0x97 } }; // 0x00BA2C20
	unsigned int gTrophyCoinMaterials[10][3] = { { 0x30, 0x32, 0x34 },{ 0x36, 0x38, 0x3A },{ 0x3C, 0x3E, 0x40 },{ 0x42, 0x44, 0x46 },{ 0x48, 0x4A, 0x4C },{ 0x30, 0x32, 0x34 },{ 0x36, 0x38, 0x3A },{ 0x3C, 0x3E, 0x40 },{ 0x42, 0x44, 0x46 },{ 0x48, 0x4A, 0x4C } }; // 0x00BA2C70

	const unsigned int kBestTimeTextSize = 0x40;
	const unsigned int kPageTextSize = 0x32;

	const unsigned int kCups = 10;
	const unsigned int kFirstMirrorCup = 5;
}

// shows the mini leaderboard unless it is up
void MiniLeaderboard_Show()
{
	if (!cMiniLeaderboard::m_bOn)
	{
		cMiniLeaderboard::m_bShow = true;
	}
}

// hides the mini leaderboard if it is up
void MiniLeaderboard_Hide()
{
	if (cMiniLeaderboard::m_bOn)
	{
		cMiniLeaderboard::m_bHide = true;
	}
}

cGrandPrixSelect::cGrandPrixSelect()
{
	m_idleTime = 0.0f;
	m_back = 0;
	if (g_cGrandPrixSelect_DefaultGP == 0)
	{
		g_cGrandPrixSelect_DefaultGP = Hash("GP1");
	}
	if (g_cGrandPrixSelect_DefaultGPEvent == 0)
	{
		g_cGrandPrixSelect_DefaultGPEvent = Hash("gp1ev1");
	}
	m_pBestTimeText = new CSizedStringGen(kBestTimeTextSize);
	m_pPageText = new CSizedStringGen(kPageTextSize);
}

void cGrandPrixSelect::TouchMenu_AreaPressed(unsigned int area)
{
	// touching the selected cup selects it, another one scrolls towards it
	const unsigned int page = area >> 8;
	const unsigned int cup = area & 0xFF;
	if (page != 0)
	{
		return;
	}
	if (cup == m_uiSelectedGP)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, ::cFrontEndManager::Button_Accept);
	}
	else if (cup > m_uiSelectedGP)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, ::cFrontEndManager::Button_Right);
	}
	else
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, ::cFrontEndManager::Button_Left);
	}
}

void cGrandPrixSelect::ClearData()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	SceneManager* scenes = ToolSceneManager();
	scenes->KillScene(Hash("GRAND_PRIX_SELECT_NEW"));
	scenes = ToolSceneManager();
	scenes->KillScene(Hash("POINTER_AREA"));
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->EnableIslandCamera(false);
}

// on to the class selection, or back to the career menu
void cGrandPrixSelect::Finish()
{
	if (m_back == 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cGrandPrixDiffSelect", new ::cGrandPrixDiffSelect(), 3);
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cCareerMenu", new ::cCareerMenu(), 3);
}
void cGrandPrixSelect::SortOutArrows()
{
	const unsigned int lastCup = FeGameDatabaseHelpers::IsGPUnlockedByIndex(5) ? 9 : 4;

	SceneManager* scenes = ToolSceneManager();
	scenes->ShowObject(Hash("GRAND_PRIX_SELECT_NEW\\ARROW_LEFT_GROUP"), true);
	scenes = ToolSceneManager();
	scenes->ShowObject(Hash("GRAND_PRIX_SELECT_NEW\\ARROW_RIGHT_GROUP"), true);

	if (m_uiSelectedGP == 0)
	{
		ToolSceneManager()->HideObject(Hash("GRAND_PRIX_SELECT_NEW\\ARROW_LEFT_GROUP"), true);
	}
	if (m_uiSelectedGP == lastCup)
	{
		ToolSceneManager()->HideObject(Hash("GRAND_PRIX_SELECT_NEW\\ARROW_RIGHT_GROUP"), true);
	}
}

// slides the navigation panel to the next (forward) or previous cup, or holds it on the selected
// one (holding), and takes the highlight off the selected node
void cGrandPrixSelect::MoveNavPanel(bool forward, bool holding)
{
	char from[50];
	char to[50];
	if (holding)
	{
		sprintf_s(from, 0x32, "POS_%d", m_uiSelectedGP + 1);
		sprintf_s(to, 0x32, "POS_%d", m_uiSelectedGP + 1);
	}
	else if (forward)
	{
		sprintf_s(from, 0x32, "POS_%d", m_uiSelectedGP + 1);
		sprintf_s(to, 0x32, "POS_%d", m_uiSelectedGP + 2);
	}
	else
	{
		sprintf_s(from, 0x32, "POS_%d", m_uiSelectedGP + 1);
		sprintf_s(to, 0x32, "POS_%d", m_uiSelectedGP);
	}
	{
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int endHash = Hash(to);
		const unsigned int startHash = Hash(from);
		scenes->PlayObjectAnimByHash(Hash("GRAND_PRIX_SELECT_NEW\\NAVIGATION_GROUP"), startHash, endHash, PLAYBACK_LINEAR, false);
	}
	sprintf_s(from, 0x32, "GRAND_PRIX_SELECT_NEW\\NODE_%d", m_uiSelectedGP + 1);
	{
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int endHash = Hash("HILITE_OFF_END");
		const unsigned int startHash = Hash("HILITE_OFF_START");
		scenes->PlayObjectAnimByHash(Hash(from), startHash, endHash, PLAYBACK_LINEAR, false);
	}
}

// highlights the selected cup's node (its "off" animation backwards)
void cGrandPrixSelect::SortOutHighlighter()
{
	char node[50];
	sprintf_s(node, 0x32, "GRAND_PRIX_SELECT_NEW\\NODE_%d", m_uiSelectedGP + 1);
	ToolSceneManager()->PlayObjectAnimByHash(Hash(node), Hash("HILITE_OFF_END"), Hash("HILITE_OFF_START"), PLAYBACK_LINEAR, false);
}

void cGrandPrixSelect::GetUpgradeAnimationNodes(unsigned int cup, char* animatorName, char* animationName, unsigned int bufferSize)
{
	if (m_uiSelectedGP < 5)
	{
		if (animatorName != 0)
		{
			sprintf_s(animatorName, bufferSize, "se_animator_island%02d", cup + 1);
		}
		if (animationName != 0)
		{
			sprintf_s(animationName, bufferSize, "upgradeisland%02d", cup + 1);
		}
	}
	else
	{
		// the mirrored cups
		if (animatorName != 0)
		{
			sprintf_s(animatorName, bufferSize, "se_animator_island%02d_reverse", cup - 4);
		}
		if (animationName != 0)
		{
			sprintf_s(animationName, bufferSize, "upgradeisland%02d_reflect", cup - 4);
		}
	}
}

// the cup's trophy gets the two materials of the medal won (the plain trophy without one)
void cGrandPrixSelect::SetupTrophyMaterials(unsigned int cup)
{
	unsigned int first = 0;
	switch (::cProgressUnlockHelpers::GetGPTrophyCoinType(cup))
	{
	case 0:
		first = 0x60;
		break;
	case 1:
	case 2:
	case 3:
		first = 0x62;
		break;
	case 4:
	case 5:
	case 6:
		first = 100;
		break;
	case 7:
	case 8:
	case 9:
		first = 0x66;
		break;
	case 10:
	case 11:
	case 12:
		first = 0x68;
		break;
	}
	unsigned int second;
	if (cup < kFirstMirrorCup)
	{
		first += cup * 0xC;
		second = first + 1;
	}
	else
	{
		cup -= kFirstMirrorCup;
		if (first != 0x60)
		{
			// the mirrored trophies keep the plain second material
			first += cup * 0xC;
			second = cup * 0xC + 0x5F;
		}
		else
		{
			first = (cup * 3 + 0x18) * 4;
			second = first + 1;
		}
	}
	::c3dManager* islands = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager;
	islands->SetAssetMaterial(gTrophys[cup], first, ::c3dManager::GetMaterialSlot(gDefaultTrophyMaterials[cup][0]));
	islands = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager;
	islands->SetAssetMaterial(gTrophys[cup], second, ::c3dManager::GetMaterialSlot(gDefaultTrophyMaterials[cup][1]));
}

// a trophy coin's material and texture (kind 1 sets the texture of slot 4 twice, kind 2 slot 0)
void cGrandPrixSelect::SetCoinMaterial(unsigned int asset, int kind, unsigned int material, unsigned int slot, unsigned int texture)
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetMaterial(asset, material, slot);
	if (kind == 1)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(asset, material, 4, texture);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(asset, material, 4, texture);
		return;
	}
	if (kind == 2)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetAssetTexture(asset, material, 0, texture);
	}
}

cGrandPrixSelect::~cGrandPrixSelect()
{
	delete m_pBestTimeText;
	delete m_pPageText;
}

// the trophy upgrade of a cup: the island's upgrade animation, the trophy's change from its glass
// state (the matching "...to" animation, "glassto01" without one) and the trophy camera
void cGrandPrixSelect::PlayUnlockAnimations(unsigned int cup)
{
	char animator[64];
	char animation[64];
	GetUpgradeAnimationNodes(cup, animator, animation, 0x40);
	g_cGrandPrixSelect_UpgradeAnimation.m_pStream = 0;
	g_cGrandPrixSelect_TrophyToAnimation.m_pStream = 0;
	g_cGrandPrixSelect_TrophyIdleAnimation.m_pStream = 0;
	const char* glass;
	if (g_cGrandPrixSelect_GlassStates[cup].m_pData == 0 || g_cGrandPrixSelect_GlassStates[cup].m_pData[0] == 0)
	{
		glass = "glassidle01";
	}
	else
	{
		glass = g_cGrandPrixSelect_GlassStates[cup].AsChar();
	}
	const char* change = "glassto01";
	for (unsigned int medal = 0; medal < 4; ++medal)
	{
		bool found = false;
		for (unsigned int i = 0; i < 3; ++i)
		{
			if (strcmp(gTrophyIdles[medal][i], glass) == 0)
			{
				change = gCoinFroms[medal][i];
				found = true;
				break;
			}
		}
		if (found)
		{
			break;
		}
	}
	SeInstanceAnimationStreamNode*& stream = g_cGrandPrixSelect_TrophyStreams[cup].m_pStream;
	if (stream != 0)
	{
		stream->Stop();
		stream->m_weight = 0.0f;
		stream = 0;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayObjectAnimationOnNode(g_cGrandPrixSelect_UpgradeAnimation, animator, animation, true, false);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayObjectAnimationOnDerivedNode(g_cGrandPrixSelect_TrophyToAnimation, animator, change, true, false);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayCameraAnimation("se_entity_gpmaincam", "se_animator_cameratrophygp", "se_camera_maincameratrophygp", animation, true);
	g_cGrandPrixSelect_UnlockCup = cup;
}

// once the trophy's change has finished: its idle for the best podium of the highest class;
// true once that idle has finished (or there is none to play)
bool cGrandPrixSelect_UpdateTrophyIdle()
{
	if (g_cGrandPrixSelect_TrophyToAnimation.m_pStream != 0 && g_cGrandPrixSelect_TrophyToAnimation.m_pStream->m_playing == 0 &&
		g_cGrandPrixSelect_TrophyIdleAnimation.m_pStream == 0)
	{
		char animator[64];
		if (cGrandPrixSelect::m_uiSelectedGP < 5)
		{
			sprintf_s(animator, 0x40, "se_animator_island%02d", g_cGrandPrixSelect_UnlockCup + 1);
		}
		else
		{
			sprintf_s(animator, 0x40, "se_animator_island%02d_reverse", g_cGrandPrixSelect_UnlockCup - 4);
		}
		int difficulty = 3;
		unsigned int position;
		for (;;)
		{
			position = FeGameDatabaseHelpers::GetGpBestPositionByIndex(g_cGrandPrixSelect_UnlockCup, difficulty);
			if (position != 0 && position < 4)
			{
				break;
			}
			if (--difficulty < 0)
			{
				return true;
			}
		}
		const char* const idle = gCoinTos[difficulty][position - 1];
		if (idle == 0)
		{
			return true;
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayObjectAnimationOnDerivedNode(g_cGrandPrixSelect_TrophyIdleAnimation, animator, idle, true, false);
	}
	return g_cGrandPrixSelect_TrophyIdleAnimation.m_pStream != 0 && g_cGrandPrixSelect_TrophyIdleAnimation.m_pStream->m_playing == 0;
}

// the coins of two cups (relative to the selected one; the second takes the coin's second
// material)
void cGrandPrixSelect::SetupTrophyCoins(int first, int second)
{
	const unsigned int a = m_uiSelectedGP + first;
	const unsigned int b = m_uiSelectedGP + second;
	if (a <= kCups - 1)
	{
		const int type = ::cProgressUnlockHelpers::GetGPTrophyCoinType(a);
		const unsigned int slot = ::c3dManager::GetMaterialSlot(gTrophyCoinMaterials[a][0]);
		int kind = 0;
		if (type != 0)
		{
			kind = static_cast<unsigned int>(type - 1) <= 8 ? 1 : 2;
		}
		SetCoinMaterial(gTrophys[a], kind, gTrophyCoinMaterials[a][kind], slot,
			gCoinTextures[type]);
	}
	if (b <= kCups - 1)
	{
		const int type = ::cProgressUnlockHelpers::GetGPTrophyCoinType(b);
		const unsigned int slot = ::c3dManager::GetMaterialSlot(gTrophyCoinMaterials[b][0]);
		int kind = 0;
		if (type != 0)
		{
			kind = static_cast<unsigned int>(type - 1) <= 8 ? 1 : 2;
		}
		SetCoinMaterial(gTrophys[b], kind, gTrophyCoinMaterials[b][kind] + 1, slot,
			gCoinTextures[type]);
	}
}

// the islands of the selected cup and the next one, with the trophy and the coins
void cGrandPrixSelect::Setup3dScene()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayFrontEndShotCamera();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ResetAssets();
	SetupTrophyMaterials(m_uiSelectedGP);
	SetupTrophyCoins(0, 1);
	const unsigned int next = m_uiSelectedGP + 1 <= kCups - 1 ? gTrophys[m_uiSelectedGP + 1] : ::c3dManager::kNoAsset;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->AttachAssetsForNavigation(m_uiSelectedGP <= kCups - 1 ? gTrophys[m_uiSelectedGP] : ::c3dManager::kNoAsset, next);
}

// the camera moves to the next (forward) or previous cup's island
void cGrandPrixSelect::MoveCamera(unsigned int cup, bool forward)
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ResetAssets();
	SetupTrophyMaterials(cup);
	unsigned int from;
	unsigned int to;
	if (!forward)
	{
		SetupTrophyCoins(-1, 0);
		to = m_uiSelectedGP <= kCups - 1 ? gTrophys[m_uiSelectedGP] : ::c3dManager::kNoAsset;
		from = m_uiSelectedGP - 1 <= kCups - 1 ? gTrophys[m_uiSelectedGP - 1] : ::c3dManager::kNoAsset;
	}
	else
	{
		SetupTrophyCoins(0, 1);
		to = m_uiSelectedGP + 1 <= kCups - 1 ? gTrophys[m_uiSelectedGP + 1] : ::c3dManager::kNoAsset;
		from = m_uiSelectedGP <= kCups - 1 ? gTrophys[m_uiSelectedGP] : ::c3dManager::kNoAsset;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->AttachAssetsForNavigation(from, to);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayNavigationAnimation(forward);
}
bool cGrandPrixSelect::IsGPSelectable()
{
	const ::std::vector<GPInfo* > gps = FeGameDatabaseHelpers::GetAllGPs();
	if (gps[m_uiSelectedGP]->m_unlocked != 0)
	{
		return true;
	}
	return false;
}

// the selected cup's name (or "locked"), its tracks' names and pictures, the best time and the
// page number
void cGrandPrixSelect::OverrideInfo()
{
	const ::std::vector<GPInfo* > gps = FeGameDatabaseHelpers::GetAllGPs();
	const GPInfo* const info = gps[m_uiSelectedGP];
	const ::std::vector<GPEventInfo* > events = FeGameDatabaseHelpers::GetAllGPEvents(info->m_nameHash);
	if (IsGPSelectable())
	{
		ToolSceneManager()->ChangeTextObjectString(Hash("GRAND_PRIX_SELECT_NEW\\GP_TITLE"), info->m_nameHash);
	}
	else
	{
		ToolSceneManager()->ChangeTextObjectString(Hash("GRAND_PRIX_SELECT_NEW\\GP_TITLE"), Hash("LOCKED"));
	}
	char object[50];
	for (unsigned int i = 0; i < events.size(); ++i)
	{
		const GPEventInfo* const event = events[i];
		sprintf_s(object, 0x32, "GRAND_PRIX_SELECT_NEW\\TRACK_TITLE_%d", i + 1);
		ToolSceneManager()->ChangeTextObjectString(Hash(object), event->m_trackNameHash, Hash("BUTTON_BAR"));
		sprintf_s(object, 0x32, "GRAND_PRIX_SELECT_NEW\\PIC_%d", i + 1);
		unsigned int hash = event->m_track;
		if (hash == Hash("seasidehill"))
		{
			hash = Hash("seasidehill2");
		}
		const TrackInfo* const data = GameDatabase::GetTrack(hash);
		if (data != 0)
		{
			ToolSceneManager()->SetNewTexture(Hash(object), data->m_trackLobbyImageHash);
		}
	}
	const float best = FeGameDatabaseHelpers::GetGpBestTimeByIndex(m_uiSelectedGP);
	CSizedStringGen* const bestText = m_pBestTimeText;
	if (best < kNoTime)
	{
		char time[20];
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTimeStringFromFloat(best, time, 0);
		const char* const label = ToolSceneManager()->GetTextString(Hash("MENUSCENE"), Hash("BEST_TIME"));
		sprintf_s(bestText->m_pBuffer, kBestTimeTextSize, "%s: %s", label, time);
	}
	else
	{
		const char* const label = ToolSceneManager()->GetTextString(Hash("MENUSCENE"), Hash("BEST_TIME"));
		sprintf_s(bestText->m_pBuffer, kBestTimeTextSize, "%s: --:--:--", label);
	}
	ToolSceneManager()->ChangeTextObjectString(Hash("GRAND_PRIX_SELECT_NEW\\BEST_TIME_TEXT"), bestText);
	unsigned int count = 5;
	if (FeGameDatabaseHelpers::IsGPUnlockedByIndex(5))
	{
		count = 10;
	}
	CSizedStringGen* const pageText = m_pPageText;
	sprintf_s(pageText->m_pBuffer, kPageTextSize, "%d/%d", m_uiSelectedGP + 1, count);
	ToolSceneManager()->ChangeTextObjectString(Hash("GRAND_PRIX_SELECT_NEW\\PAG_IND_TEXT"), pageText);
}

// every cup's node (highlighted when unlocked), state (locked, unlocked or the medal won) and link
// to the next cup, the highlighter's loop and the arrows
void cGrandPrixSelect::SortOutNavPanel()
{
	const ::std::vector<GPInfo* > gps = FeGameDatabaseHelpers::GetAllGPs();
	char object[50];
	for (unsigned int cup = 0; cup < kCups; ++cup)
	{
		sprintf_s(object, 0x32, "GRAND_PRIX_SELECT_NEW\\NODE_%d", cup + 1);
		const GPInfo* const info = gps[cup];
		if (info->m_unlocked == 0)
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("HILITE_ON_START"), Hash("HILITE_ON_START"), PLAYBACK_LINEAR, true);
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("HILITE_ON_END"), Hash("HILITE_ON_END"), PLAYBACK_LINEAR, true);
		}
		sprintf_s(object, 0x32, "GRAND_PRIX_SELECT_NEW\\NODE_STATE_%d", cup + 1);
		const char* state = 0;
		if (info->m_unlocked == 0 || ::cProgressUnlockHelpers::IsEventInUnlockList(info->m_nameHash))
		{
			state = "LOCKED";
		}
		else
		{
			switch (::cProgressUnlockHelpers::GetGPTrophyCoinType(cup))
			{
			case 0:
				state = "UNLOCKED";
				break;
			case 1:
			case 2:
			case 3:
				state = "BRONZE";
				break;
			case 4:
			case 5:
			case 6:
				state = "SILVER";
				break;
			case 7:
			case 8:
			case 9:
				state = "GOLD";
				break;
			case 10:
			case 11:
			case 12:
				state = "ALLSTAR";
				break;
			}
		}
		if (state != 0)
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash(state), Hash(state), PLAYBACK_LINEAR, true);
		}
		if (cup != kCups - 1 && gps[cup + 1] != 0)
		{
			sprintf_s(object, 0x32, "GRAND_PRIX_SELECT_NEW\\LINK_STATE_%d", cup + 1);
			const char* const link = gps[cup + 1]->m_unlocked == 0 ? "LOCKED" : "UNLOCKED";
			ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash(link), Hash(link), PLAYBACK_LINEAR, true);
		}
	}
	SceneManager* const playScenes = ToolSceneManager();
	playScenes->PlayObjectAnimByHash(Hash("GRAND_PRIX_SELECT_NEW\\HIGHLIGHTER_ANIMS"), Hash("ARROW_LOOP_START"), Hash("ARROW_LOOP_START"), Hash("ARROW_LOOP_END"), PLAYBACK_LINEAR, -1, true);
	SortOutArrows();
}

// 0 redraws the details; 0x10 / 8 move to the next / previous cup (not while the camera moves)
// and show the mini leaderboard for an unlocked cup
void cGrandPrixSelect::Navigate(unsigned int move)
{
	if (move == 0)
	{
		OverrideInfo();
		return;
	}
	if (move == ::cFrontEndManager::Button_Right)
	{
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->IsCameraAnimating() != 0)
		{
			return;
		}
		const unsigned int lastCup = FeGameDatabaseHelpers::IsGPUnlockedByIndex(5) ? 9 : 4;
		if (m_uiSelectedGP >= lastCup)
		{
			return;
		}
		MoveCamera(m_uiSelectedGP + 1, true);
		MoveNavPanel(true, false);
		m_uiSelectedGP += 1;
	}
	else
	{
		if (move != ::cFrontEndManager::Button_Left || cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->IsCameraAnimating() != 0 || m_uiSelectedGP == 0)
		{
			return;
		}
		MoveCamera(m_uiSelectedGP - 1, false);
		MoveNavPanel(false, false);
		m_uiSelectedGP -= 1;
	}
	::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
	OverrideInfo();
	SortOutArrows();
	SortOutHighlighter();
	if (!FeGameDatabaseHelpers::IsGPUnlockedByIndex(m_uiSelectedGP))
	{
		MiniLeaderboard_Hide();
		return;
	}
	MiniLeaderboard_Show();
}

// refreshes the friends, then the scene comes on (without the mirrored cups until they are
// unlocked) with the touch areas and the button bar; once on: the announcer, the mini leaderboard
// and any unlock popups
void cGrandPrixSelect::PreUpdate()
{
	const int step = m_preUpdateStep;
	if (step == kPreStep_Begin)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->DisableIslandCamera(true);
		SumoPlatform* const platform = SumoPlatform::GetInstance();
		platform->m_userManager.GetMasterUser()->m_friendList.Repopulate();
		m_preUpdateStep = kPreStep_Open;
	}
	else if (step == kPreStep_Open)
	{
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_LargePaneOn, OutputRouting_Main);
		if (static_cast<char>(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_inTransition) != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}
		Setup3dScene();
		ToolSceneManager()->CreateScene(Hash("GRAND_PRIX_SELECT_NEW"), true, 0);
		ToolSceneManager()->CreateScene(Hash("POINTER_AREA"), true, 0);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("GRAND_PRIX_SELECT_NEW\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, false);
		if (!FeGameDatabaseHelpers::IsGPUnlockedByIndex(5))
		{
			char object[50];
			for (int cup = 5; cup < 10; ++cup)
			{
				sprintf_s(object, 0x32, "GRAND_PRIX_SELECT_NEW\\NODE_%d", cup + 1);
				ToolSceneManager()->HideObject(Hash(object), true);
				sprintf_s(object, 0x32, "GRAND_PRIX_SELECT_NEW\\LINK_GROUP_%d", cup);
				ToolSceneManager()->HideObject(Hash(object), true);
			}
		}
		OverrideInfo();
		SortOutNavPanel();
		MoveNavPanel(true, true);
		SortOutHighlighter();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("MENUSCENE"), Hash("GRAND_PRIX"), Hash("SUBHEADER_GRANDPRIX"), 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("GRAND_PRIX_SELECT_NEW\\GLASS_CYAN_%d"), 0, 1,
			::cTouchMenuArea::AreaType_Touch, kCups, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("POINTER_AREA\\RIGHT_POINTER"), ::cFrontEndManager::Button_Accept, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Start();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("MENUSCENE"), 0, true, 3, false, "{A}", Hash("SELECT"), "{B}", Hash("BACK"), "{Y}", Hash("LICENCE"), 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		m_preUpdateStep = kPreStep_Opening;
	}
	else if (step == kPreStep_Opening)
	{
		if (!cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() || !cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished())
		{
			return;
		}
		const unsigned int group = Hash("GRAND_PRIX_SELECT_NEW\\MAINGROUP");
		if (::GetSceneManager()->IsObjectAnimFinished(group) == 0 || !cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
		{
			return;
		}
		Announcer::PlayAnnouncerShout(HASH_Cup_Select, 0, 0, 2000);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
		::cMiniLeaderboard* const leaderboard = new (kMemAlloc) ::cMiniLeaderboard();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cMiniLeaderboard", leaderboard, 0x4B);
		::cMiniLeaderboard::SetCallingScreen("cGrandPrixSelect");
		if (!FeGameDatabaseHelpers::IsGPUnlockedByIndex(m_uiSelectedGP))
		{
			MiniLeaderboard_Hide();
		}
		else
		{
			::cMiniLeaderboard::SetLeaderboard(LeaderboardMode_GrandPrix, m_uiSelectedGP, true);
			MiniLeaderboard_Show();
		}
		cUnlockPopupHelper::m_FromScreenHash = Hash("cGrandPrixSelect");
		if (::cProgressUnlockHelpers::GetNumberOfFrontendUnlocks() != 0)
		{
			::cUnlockPopupHelper* const popup = new (kMemAlloc) ::cUnlockPopupHelper();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cUnlockPopupHelper", popup, 0x37);
		}
		cUnlockPopupHelper::m_bJustTriggeredUnlockPopup = false;
		NextState();
	}
}

// confirm (an unlocked cup: the announcer says its name), back, left / right between the cups,
// the licence; the announcer prompts after 30 idle seconds
void cGrandPrixSelect::Update()
{
	if (cLicence::m_bTriggeredLicence || cUnlockPopupHelper::m_bTriggeredUnlockPopup)
	{
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
	if (m_state != kSceneState_Update)
	{
		return;
	}
	OverrideInfo();
	const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
	if ((buttons & ::cFrontEndManager::Button_Accept) != 0)
	{
		if (!IsGPSelectable())
		{
			::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Error, OutputRouting_Main);
		}
		else
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_introSound = Announcer::PlayAnnouncerShout(
				GameDatabase::m_pGPInfo[m_uiSelectedGP]->m_audio, 0, 0, 2000);
			::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
			m_idleTime = 0.0f;
			NextState();
		}
	}
	else if ((buttons & ::cFrontEndManager::Button_Cancel) != 0)
	{
		m_idleTime = 0.0f;
		m_back = 1;
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Back, OutputRouting_Main);
		NextState();
	}
	else if ((buttons & ::cFrontEndManager::Button_Right) != 0)
	{
		m_idleTime = 0.0f;
		Navigate(::cFrontEndManager::Button_Right);
	}
	else if ((buttons & ::cFrontEndManager::Button_Left) != 0)
	{
		m_idleTime = 0.0f;
		Navigate(::cFrontEndManager::Button_Left);
	}
	else if ((buttons & ::cFrontEndManager::Button_Y) != 0)
	{
		m_idleTime = 0.0f;
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
		::cLicence::SetLicenceType(false, 0);
		::cLicence* const licence = new (kMemAlloc) ::cLicence();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", licence, 0x37);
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
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->UpdateNavigationAnimation();
	::cMiniLeaderboard::SetLeaderboard(LeaderboardMode_GrandPrix, m_uiSelectedGP, true);
}

// leaving: the bar, header and scene go off ("back" animations when going back), the touch
// helpers stop, the mini leaderboard goes and the transition starts
void cGrandPrixSelect::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_LargePaneOff, OutputRouting_Main);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(m_back);
		if (m_back == 0)
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash("GRAND_PRIX_SELECT_NEW\\MAINGROUP"), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, false);
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash("GRAND_PRIX_SELECT_NEW\\MAINGROUP"), Hash("BACK_START"), Hash("BACK_END"), PLAYBACK_LINEAR, false);
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
		::cMiniLeaderboard::TriggerOff();
		OverrideInfo();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->StartTransition();
		m_postUpdateStep = kPostStep_Closing;
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished())
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("GRAND_PRIX_SELECT_NEW\\MAINGROUP")) != 0 && cMiniLeaderboard::m_bHasTriggeredOff &&
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
		{
			NextState();
		}
	}
}

unsigned int cGrandPrixSelect::m_uiSelectedGP;                              // 0x00C51D44
