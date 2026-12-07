#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/EmSumoToolNode.h"

#include "Libraries/Race/Source/Frontend/cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"

#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "cASNProfile.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cLoadingScreen.h"
#include "cMainMenuScene.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "GPEventInfo.h"

#include "cPartyPlayChooseNetType.h"
#include "cTimeAttackSelect.h"
#include <stdio.h>
#include <string.h>
#include <vector>
#include "Libraries/Race/Source/ResourceManager.h"
#include "Libraries/Race/Source/SoftResetManager.h"
#include "SeCore/Common/SeApp.h"
#include "Libraries/Race/Source/RacingGame/c3dManager.h"
#include "Libraries/Race/Source/AudioGameSyncs.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "cFrontEndScene.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "cProgressUnlockHelpers.h"
#include "Libraries/Race/Source/CSizedStringGen.inl"

#include "WTBaseNodeInfo.h"
#include "Libraries/Race/Source/WTEventInfo.h"

#include "Libraries/Race/Source/ResourceList.h"
#include "cWorldTourChapterSelect.h"
#include "cWorldTourSelectEvent.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/RacingGame/eFrontEndMode.h"
#include "Libraries/Race/Source/eDifficultyClass.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// ---- loading and unloading the screens' resources ------------------------------------------------------
// ---- the world tour / time attack card ----------------------------------------------------------------

namespace
{
	// Guessed: the names. The scene's steps in m_updateStep: the loading music and mix state, waiting for the transition, the card's resources loading started, waiting for them (then the card on), waiting for the card, waiting for the limbo to empty (then the fade and the race).
	enum
	{
		kStep_Begin = 0,
		kStep_Transition = 1,
		kStep_Load = 2,
		kStep_Loading = 3,
		kStep_Showing = 4,
		kStep_WaitLimbo = 5
	};
}

ResourceList g_LoadingScreen_Resources;               // 0x00C576F0  only constructed and destroyed

// ---- the time attack card online ------------------------------------------------------------------------

cLoadingScreen::cLoadingScreen()
{
	m_frontEndKilled = 0;
}

// blanks the five rows of the loading card
void cLoadingScreen::ClearSlots()
{
	char gamertag[64];
	char time[64];
	char split[64];
	char rank[64];
	char picture[64];
	char arrow[64];
	for (unsigned int row = 1; row <= 5; ++row)
	{
		const unsigned int first = (row - 1) * 4;     // the row's four texts
		sprintf_s(gamertag, 0x40, "WORLD_TOUR_LOADING\\GAMERTAG_ON_%d", row);
		sprintf_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[first]->m_pBuffer, 0x32, "");
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ChangeTextObjectString(Hash(gamertag), cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[first]);
		sprintf_s(time, 0x40, "WORLD_TOUR_LOADING\\TIME_ON_%d", row);
		sprintf_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[(first + 1)]->m_pBuffer, 0x32, "--:--:--");
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ChangeTextObjectString(Hash(time), cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[(first + 1)]);
		sprintf_s(split, 0x40, "WORLD_TOUR_LOADING\\SPLIT_TIME_ON_%d", row);
		sprintf_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[(first + 2)]->m_pBuffer, 0x32, "--:--");
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ChangeTextObjectString(Hash(split), cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[(first + 2)]);
		sprintf_s(rank, 0x40, "WORLD_TOUR_LOADING\\RANK_ON_%d", row);
		sprintf_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[(first + 3)]->m_pBuffer, 0x32, "-----");
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ChangeTextObjectString(Hash(rank), cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[(first + 3)]);
		sprintf_s(picture, 0x40, "WORLD_TOUR_LOADING\\CHAR_PIC_ON_%d", row);
		ToolSceneManager()->SetNewTexture(Hash(picture), Hash("HalfUnlocked_Normal.tga"));
		sprintf_s(arrow, 0x32, "WORLD_TOUR_LOADING\\ARROW_ON_%d_STATE", row);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(arrow), Hash("ERMOTE"), Hash("ERMOTE"), PLAYBACK_LINEAR, true);
	}
}

// the race starts (or, when the online party was left meanwhile, back to the main menu)
void cLoadingScreen::Finish()
{
	const int mode = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode;
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_networkErrorShown &&
		(mode == eFrontEndMode_Online || (mode == eFrontEndMode_PartyPlay && !cPartyPlayChooseNetType::m_bIsLocal)) &&
		!m_frontEndKilled)
	{
		EmSumoToolNode::ResetFade();
		Network_Reset(true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cMainMenuScene", new ::cMainMenuScene(), 3);
		return;
	}
	PopUpManager::ms_pSE_RTTI_SINGLETON->m_openCounter = 1;
	GameManager::ms_pSE_RTTI_SINGLETON->OnTrigger();
	RaceNetworkManager::ms_pSE_RTTI_SINGLETON->OnTrigger();
	::cFrontEndManager* const frontEnd = cFrontEndManager::ms_pSE_RTTI_SINGLETON;
	frontEnd->SetInFrontEnd(false);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pendingTrigger = 0;
	frontEnd->OnStopTrigger();
}

// the front end goes before the race: its camera, transition and pause scenes, sound bank,
// resources, the islands' depth of field and resources, the listener and soft reset polling
void cLoadingScreen::KillAllFrontend()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->RestoreCamera();
	ToolSceneManager()->KillScene(Hash("TRANSITION"));
	ToolSceneManager()->KillScene(Hash("GRADS"));
	::cFrontEndManager::UnloadFESoundBank();
	g_pResourceManager->UnloadResource(SlStringT<char>("ui\\frontend\\NewFE\\MainFE"));
	g_pResourceManager->UnloadResource(SlStringT<char>("ui\\frontend\\Stickers\\Stickers"));
	g_pResourceManager->UnloadResource(SlStringT<char>("ui\\frontend\\Licence\\Licence"));
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->DisableDOF();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->UnloadAllResources();
	m_frontEndKilled = 1;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->RemoveListener();
	SoftResetManager::ms_pSE_RTTI_SINGLETON->DisablePolling();
}

// on a soft reset before the front end was killed: the loading scenes and resources go
void cLoadingScreen::ClearData()
{
	if (m_frontEndKilled != 0 || SoftResetManager::ms_pSE_RTTI_SINGLETON->IsResetInProgress() == 0)
	{
		return;
	}
	ToolSceneManager()->KillScene(Hash("FRUIT_MACHINE"));
	ToolSceneManager()->KillScene(Hash("FRUIT_MACHINE_LOADING_ICON"));
	ToolSceneManager()->KillScene(Hash("WORLD_TOUR_LOADING"));
	ToolSceneManager()->HideScene(Hash("LOADING_ANIM_SCENE"));
	g_pResourceManager->UnloadResource(SlStringT<char>("ui\\frontend\\fruitmachine\\fruitmachine"));
	if (g_GameConfig.m_pTrack != 0)
	{
		char path[100];
		const char* card = g_GameConfig.m_pTrack->m_pLoadingScreen;
		if (strcmp(card, "(unknown)") == 0)
		{
			card = "Loading_Afterburner";
		}
		sprintf_s(path, 100, "ui\\frontend\\Loading_WorldTour\\%s", card);
		g_pResourceManager->UnloadResource(SlStringT<char>(path));
	}
	g_pResourceManager->UnloadResource(SlStringT<char>("ui\\frontend\\Loading_WorldTour\\Loading_WorldTour"));
	EmSumoToolNode::ResetFade();
}

// the small loading animation (no card)
void cLoadingScreen::DefaultLoadingScreen()
{
	KillAllFrontend();
	ToolSceneManager()->ShowScene(Hash("SMALLLOADING"));
	ToolSceneManager()->ShowScene(Hash("LOADING_ANIM_SCENE"));
	ToolSceneManager()->PlayObjectAnimByHash(Hash("SMALLLOADING\\LOADING"), Hash("START"), Hash("END"), PLAYBACK_LINEAR, true);
	SceneManager* const playScenes = ToolSceneManager();
	const unsigned int end = Hash("LOOP_END");
	const unsigned int start = Hash("LOOP_START");
	const unsigned int from = Hash("LOOP_START");
	playScenes->PlayObjectAnimByHash(Hash("LOADING_ANIM_SCENE\\LOADING_GROUP"), from, start, end, PLAYBACK_LINEAR, -1, true);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_Loading, OutputRouting_Main);
	NextState();
}

// steps 2..5 of the fruit machine loading screen: load the track's loading card, then the fruit
// machine scenes with the track's background, then (once the card's animation has played) kill the
// front end and, when the application is idle, fade and move on
void cLoadingScreen::FruitMachineLoadingScreen()
{
	char path[100];
	const TrackInfo* const track = g_GameConfig.m_pTrack;
	const char* const card = g_GameConfig.m_pTrack->m_pLoadingScreen;
	if (strcmp(card, "(unknown)") != 0)
	{
		sprintf_s(path, 100, "ui\\frontend\\Loading_WorldTour\\%s", card);
	}
	else
	{
		sprintf_s(path, 100, "ui\\frontend\\Loading_WorldTour\\%s", "Loading_Afterburner");
	}
	if (m_updateStep == kStep_Load)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_FruitMachine, OutputRouting_Main);
		g_pResourceManager->LoadResource(SlStringT<char>(path), ::eResourceType_SumoTool, true);
		m_updateStep = kStep_Loading;
	}
	if (m_updateStep == kStep_Loading)
	{
		if (g_pResourceManager->IsLoading(SlStringT<char>(path)) == 0)
		{
			ToolSceneManager()->CreateScene(Hash("FRUIT_MACHINE"), true, 0);
			ToolSceneManager()->CreateScene(Hash("FRUIT_MACHINE_LOADING_ICON"), true, 0);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->SetupFruitMachineBackground(track->m_fruitBackground,
				track->m_loadingScreenScene, 0);
			m_updateStep = kStep_Showing;
		}
		return;
	}
	if (m_updateStep == kStep_Showing)
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("WORLD_TOUR_LOADING\\MAINGROUP")) == 0)
		{
			return;
		}
		KillAllFrontend();
		m_updateStep = kStep_WaitLimbo;
	}
	if (m_updateStep == kStep_WaitLimbo && (SeApp::ms_pSingleton->m_limbo.m_waiting[0].GetSize() == 0 && SeApp::ms_pSingleton->m_limbo.m_waiting[1].GetSize() == 0 &&
		SeApp::ms_pSingleton->m_limbo.m_waiting[2].GetSize() == 0 && SeApp::ms_pSingleton->m_limbo.m_busy.GetSize() == 0))
	{
		EmSumoToolNode::FadeScreen(0, 0, 0, 0, 1.0f, ::eFaderOptions_OverEverything);
		NextState();
	}
}

// the time attack card offline: the four staff ghosts with the player's best among them (above
// the first ghost not beaten; at the top once the expert ghost is beaten)
void cLoadingScreen::OverrideTAInfoOffline()
{
	char object[50];
	char bestTime[20];
	char staffTime[20];
	const TrackInfo* track;
	bool mirrored;
	if (cTimeAttackSelect::m_uiSelectedTA == kDlcGP)
	{
		const ::std::vector<TrackInfo* > tracks = FeGameDatabaseHelpers::GetAllUnlockedDLCTracks();
		track = tracks[cTimeAttackSelect::m_uiSelectedTATrack >> 1];
		mirrored = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_dlcTrackMirrored;
	}
	else
	{
		const ::std::vector<GPInfo* > gps = FeGameDatabaseHelpers::GetAllGPs();
		const GPEventInfo& slot = gps[cTimeAttackSelect::m_uiSelectedTA]->m_events[cTimeAttackSelect::m_uiSelectedTATrack];
		track = GameDatabase::GetTrack(static_cast<unsigned int>(slot.m_track));
		mirrored = slot.m_mirrored;
	}
	unsigned int staffLevel = 0;
	g_ASNProfile->ReadGhostStaffLevel(track->m_nameHash, &staffLevel, mirrored);
	float best = kNoBestTime;
	g_ASNProfile->GetGhostTime(track->m_nameHash, best, mirrored);
	unsigned int character = 0;
	g_ASNProfile->GetGhostCharacter(track->m_nameHash, character, mirrored);
	unsigned int picture = 0;
	if (character != 0)
	{
		picture = GameDatabase::GetRacer(character)->m_charSelectIconHash;
	}
	int playerRow = 4 - static_cast<int>(staffLevel);
	const bool expertBeaten = mirrored ? track->m_staffGhostsBeatenMirrored : track->m_staffGhostsBeaten;
	if (expertBeaten)
	{
		playerRow = 0;
	}
	int ghost = 0;
	unsigned int offset = 1;
	for (unsigned int row = 0; row < 5; ++row)
	{
		// (the front end's texts are walked with a stride of 0xC or 8, not one row's)
		sprintf_s(object, 0x32, "%sRANK_ON_%d", "WORLD_TOUR_LOADING\\", row + 1);
		sprintf_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[offset]->m_pBuffer, 0x32, "%d", row + 1);
		ToolSceneManager()->ChangeTextObjectString(Hash(object), cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[offset]);
		sprintf_s(object, 0x32, "%sSPLIT_TIME_ON_%d", "WORLD_TOUR_LOADING\\", row + 1);
		ToolSceneManager()->HideObject(Hash(object), true);
		if (static_cast<int>(row) == playerRow)
		{
			sprintf_s(object, 0x32, "%sCHAR_PIC_ON_%d", "WORLD_TOUR_LOADING\\", row + 1);
			if (character == 0)
			{
				ToolSceneManager()->SetNewTexture(Hash(object), Hash("HalfUnlocked_Normal.tga"));
			}
			else
			{
				ToolSceneManager()->SetNewTexture(Hash(object), picture);
			}
			sprintf_s(object, 0x32, "%sTIME_ON_%d", "WORLD_TOUR_LOADING\\", row + 1);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTimeStringFromFloat(best, bestTime, 1);
			sprintf_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[(offset + 1)]->m_pBuffer, 0x32, "%s", bestTime);
			if (best == kNoBestTime)
			{
				sprintf_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[(offset + 1)]->m_pBuffer, 0x32, "--:--:--");
			}
			ToolSceneManager()->ChangeTextObjectString(Hash(object), cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[(offset + 1)]);
			sprintf_s(object, 0x32, "%sGAMERTAG_ON_%d", "WORLD_TOUR_LOADING\\", row + 1);
			strcpy_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[(offset + 2)]->m_pBuffer, 0x32, PartyManager::GetMemberName(PartyManager::GetMasterMember()));
			ToolSceneManager()->ChangeTextObjectString(Hash(object), cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[(offset + 2)]);
			offset += 3;
			sprintf_s(object, 0x32, "%sARROW_ON_%d_STATE", "WORLD_TOUR_LOADING\\", row + 1);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("USER"), Hash("USER"), PLAYBACK_LINEAR, true);
		}
		else
		{
			sprintf_s(object, 0x32, "%sCHAR_PIC_ON_%d", "WORLD_TOUR_LOADING\\", row + 1);
			// the staff ghosts from the expert one down
			const RacerInfo* racer = GameDatabase::GetRacer(static_cast<unsigned int>(track->m_staffChars[3 - ghost]));
			if (mirrored)
			{
				GameDatabase::GetRacer(static_cast<unsigned int>(track->m_staffCharsMirrored[3 - ghost]));
			}
			if (racer == 0)
			{
				ToolSceneManager()->SetNewTexture(Hash(object), Hash("HalfUnlocked_Normal.tga"));
			}
			else
			{
				ToolSceneManager()->SetNewTexture(Hash(object), racer->m_charSelectIconHash);
			}
			sprintf_s(object, 0x32, "%sTIME_ON_%d", "WORLD_TOUR_LOADING\\", row + 1);
			const float time = mirrored ? track->m_staffGhostTimesMirrored[3 - ghost] : track->m_staffGhostTimes[3 - ghost];
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTimeStringFromFloat(time, staffTime, 1);
			sprintf_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[(offset + 1)]->m_pBuffer, 0x32, "%s", staffTime);
			ToolSceneManager()->ChangeTextObjectString(Hash(object), cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[(offset + 1)]);
			offset += 2;
			sprintf_s(object, 0x32, "%sGAMERTAG_ON_%d", "WORLD_TOUR_LOADING\\", row + 1);
			const char* level;
			switch (ghost)
			{
			case 1:
				level = "STAFF_GHOST_HARD";
				break;
			case 2:
				level = "STAFF_GHOST_MEDIUM";
				break;
			case 3:
				level = "STAFF_GHOST_EASY";
				break;
			default:
				level = "STAFF_GHOST_EXPERT";
				break;
			}
			const unsigned int name = Hash(level);
			SceneManager* const scenes = ToolSceneManager();
			scenes->ChangeTextObjectString(Hash(object), name, Hash("BUTTON_BAR"));
			sprintf_s(object, 0x32, "%sARROW_ON_%d_STATE", "WORLD_TOUR_LOADING\\", row + 1);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("ERMOTE"), Hash("ERMOTE"), PLAYBACK_LINEAR, true);
			++ghost;
		}
	}
}

// the time attack card with an online board: the rows of the board around the player (up to three,
// four once every staff ghost is beaten), the next staff ghost to beat in row 4 and the player's own
// best in row 5 (when the player is not on the board's page)
void cLoadingScreen::OverrideTAInfoMixed()
{
	static const char* staffLevelHash[4] = { "STAFF_GHOST_EASY", "STAFF_GHOST_MEDIUM", "STAFF_GHOST_HARD", "STAFF_GHOST_EXPERT" };  // 0x00BB577C
	const unsigned int entries = static_cast<unsigned int>(cTimeAttackSelect::m_SelectedLeaderboardCache.m_count);
	const int playerRow = cTimeAttackSelect::m_SelectedLeaderboardCache.m_playerRow;
	const TrackInfo* track;
	bool mirrored = false;
	if (cTimeAttackSelect::m_uiSelectedTA == kDlcGP)
	{
		const ::std::vector<TrackInfo* > tracks = FeGameDatabaseHelpers::GetAllUnlockedDLCTracks();
		unsigned int index = static_cast<unsigned int>(tracks.size()) - 1;
		if (cTimeAttackSelect::m_uiSelectedTATrack < index)
		{
			index = cTimeAttackSelect::m_uiSelectedTATrack;
		}
		track = tracks[index >> 1];
		if ((cTimeAttackSelect::m_uiSelectedTATrack & 1) != 0)
		{
			mirrored = true;
		}
	}
	else
	{
		const ::std::vector<GPInfo* > gps = FeGameDatabaseHelpers::GetAllGPs();
		const GPInfo* const gp = gps[cTimeAttackSelect::m_uiSelectedTA];
		track = GameDatabase::GetTrack(static_cast<unsigned int>(gp->m_events[cTimeAttackSelect::m_uiSelectedTATrack].m_track));
		mirrored = gp->m_events[cTimeAttackSelect::m_uiSelectedTATrack].m_mirrored;
	}
	unsigned int staffLevel = 0;
	g_ASNProfile->ReadGhostStaffLevel(track->m_nameHash, &staffLevel, mirrored);
	float best = kNoBestTime;
	g_ASNProfile->GetGhostTime(track->m_nameHash, best, mirrored);
	unsigned int character = 0;
	g_ASNProfile->GetGhostCharacter(track->m_nameHash, character, mirrored);
	unsigned int picture = 0;
	if (character != 0)
	{
		picture = GameDatabase::GetRacer(character)->m_charSelectIconHash;
	}
	unsigned int rank = 0xFFFFFFFF;
	g_ASNProfile->ReadGhostLeaderboardRank(track->m_nameHash, rank, mirrored);
	unsigned int rows = 3;
	const char allBeaten = static_cast<char>(mirrored ? track->m_staffGhostsBeatenMirrored : track->m_staffGhostsBeaten);
	if (allBeaten != 0)
	{
		rows = 4;
	}
	float bestShown = kNoBestTime;
	if (best < kNoBestTime)
	{
		bestShown = best;
	}
	ClearSlots();
	if (static_cast<int>(entries) <= static_cast<int>(rows))
	{
		rows = entries;
	}
	int first;
	if (playerRow < 0)
	{
		first = static_cast<int>(entries - rows);
	}
	else
	{
		first = playerRow - static_cast<int>(rows);
		if (first < 0)
		{
			++rows;
			first = 0;
		}
	}
	unsigned int text = 0;
	for (int row = 1; row <= static_cast<int>(rows); ++row)
	{
		const unsigned int entry = static_cast<unsigned int>(first + row - 1);
		char object[64];
		sprintf_s(object, 0x40, "WORLD_TOUR_LOADING\\GAMERTAG_ON_%d", row);
		sprintf_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[text]->m_pBuffer, 0x32, "%s", cTimeAttackSelect::m_SelectedLeaderboardCache.m_names[entry]);
		ToolSceneManager()->ChangeTextObjectString(Hash(object), cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[text]);
		sprintf_s(object, 0x40, "WORLD_TOUR_LOADING\\TIME_ON_%d", row);
		const float time = static_cast<float>(cTimeAttackSelect::m_SelectedLeaderboardCache.m_scores[entry]) / 1000.0f;
		sprintf_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[(text + 1)]->m_pBuffer, 0x32, "%s", CreateStringFromTimeMS(time, false, true));
		ToolSceneManager()->ChangeTextObjectString(Hash(object), cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[(text + 1)]);
		sprintf_s(object, 0x40, "WORLD_TOUR_LOADING\\SPLIT_TIME_ON_%d", row);
		sprintf_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[(text + 2)]->m_pBuffer, 0x32, "%s", CreateStringFromTimeOffsetMS(time - bestShown));
		if (best == kNoBestTime)
		{
			sprintf_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[(text + 2)]->m_pBuffer, 0x32, "");
		}
		ToolSceneManager()->ChangeTextObjectString(Hash(object), cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[(text + 2)]);
		sprintf_s(object, 0x40, "WORLD_TOUR_LOADING\\RANK_ON_%d", row);
		sprintf_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[(text + 3)]->m_pBuffer, 0x32, "%d", cTimeAttackSelect::m_SelectedLeaderboardCache.m_ranks[entry]);
		ToolSceneManager()->ChangeTextObjectString(Hash(object), cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[(text + 3)]);
		const unsigned int racer = cTimeAttackSelect::m_SelectedLeaderboardCache.m_characters[entry];
		text += 4;
		sprintf_s(object, 0x40, "WORLD_TOUR_LOADING\\CHAR_PIC_ON_%d", row);
		SceneManager* const scenes = ToolSceneManager();
		unsigned int texture;
		if (racer == 0)
		{
			texture = Hash("HalfUnlocked_Normal.tga");
		}
		else
		{
			texture = GameDatabase::GetRacerFromNetworkID(static_cast<int>(racer) - 1)->m_charSelectIconHash;
		}
		scenes->SetNewTexture(Hash(object), texture);
		sprintf_s(object, 0x32, "WORLD_TOUR_LOADING\\ARROW_ON_%d_STATE", row);
		const unsigned int arrow = Hash(static_cast<int>(entry) == playerRow ? "USER" : "ERMOTE");
		ToolSceneManager()->PlayObjectAnimByHash(Hash(object), arrow, arrow, PLAYBACK_LINEAR, true);
	}
	if (allBeaten == 0)
	{
		// row 4: the next staff ghost
		char object[50];
		sprintf_s(object, 0x32, "%sCHAR_PIC_ON_%d", "WORLD_TOUR_LOADING\\", 4);
		const RacerInfo* ghost = GameDatabase::GetRacer(static_cast<unsigned int>(track->m_staffChars[staffLevel]));
		if (mirrored)
		{
			ghost = GameDatabase::GetRacer(static_cast<unsigned int>(track->m_staffCharsMirrored[staffLevel]));
		}
		if (ghost == 0)
		{
			ToolSceneManager()->SetNewTexture(Hash(object), Hash("HalfUnlocked_Normal.tga"));
		}
		else
		{
			ToolSceneManager()->SetNewTexture(Hash(object), ghost->m_charSelectIconHash);
		}
		sprintf_s(object, 0x32, "%sTIME_ON_%d", "WORLD_TOUR_LOADING\\", 4);
		const float ghostTime = mirrored ? track->m_staffGhostTimesMirrored[staffLevel] : track->m_staffGhostTimes[staffLevel];
		sprintf_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[12]->m_pBuffer, 0x32, "%s", CreateStringFromTimeMS(ghostTime, false, true));
		ToolSceneManager()->ChangeTextObjectString(Hash(object), cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[12]);
		sprintf_s(object, 0x32, "%sGAMERTAG_ON_%d", "WORLD_TOUR_LOADING\\", 4);
		char split[64];
		sprintf_s(split, 0x40, "WORLD_TOUR_LOADING\\SPLIT_TIME_ON_%d", 4);
		sprintf_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[13]->m_pBuffer, 0x32, "%s", CreateStringFromTimeOffsetMS(track->m_staffGhostTimes[staffLevel] - bestShown));
		if (best == kNoBestTime)
		{
			sprintf_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[13]->m_pBuffer, 0x32, "");
		}
		ToolSceneManager()->ChangeTextObjectString(Hash(split), cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[13]);
		char rankObject[64];
		sprintf_s(rankObject, 0x40, "WORLD_TOUR_LOADING\\RANK_ON_%d", 4);
		sprintf_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[14]->m_pBuffer, 0x32, "-----");
		ToolSceneManager()->ChangeTextObjectString(Hash(rankObject), cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[14]);
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int table = Hash("BUTTON_BAR");
		const unsigned int name = Hash(staffLevelHash[staffLevel]);
		scenes->ChangeTextObjectString(Hash(object), name, table);
		sprintf_s(object, 0x32, "%sARROW_ON_%d_STATE", "WORLD_TOUR_LOADING\\", 4);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("ERMOTE"), Hash("ERMOTE"), PLAYBACK_LINEAR, true);
	}
	if (static_cast<unsigned int>(playerRow) > 3 || static_cast<unsigned int>(playerRow) == rows)
	{
		// row 5: the player's own best
		char object[50];
		sprintf_s(object, 0x32, "%sCHAR_PIC_ON_%d", "WORLD_TOUR_LOADING\\", 5);
		SceneManager* const sceneManager = ToolSceneManager();
		const unsigned int texture = character == 0 ? Hash("HalfUnlocked_Normal.tga") : picture;
		sceneManager->SetNewTexture(Hash(object), texture);
		sprintf_s(object, 0x32, "%sTIME_ON_%d", "WORLD_TOUR_LOADING\\", 5);
		sprintf_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[16]->m_pBuffer, 0x32, "%s", CreateStringFromTimeMS(best, false, true));
		if (best == kNoBestTime)
		{
			sprintf_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[16]->m_pBuffer, 0x32, "--:--:--");
		}
		ToolSceneManager()->ChangeTextObjectString(Hash(object), cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[16]);
		sprintf_s(object, 0x32, "%sGAMERTAG_ON_%d", "WORLD_TOUR_LOADING\\", 5);
		strcpy_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[17]->m_pBuffer, 0x32, PartyManager::GetMemberName(PartyManager::GetMasterMember()));
		ToolSceneManager()->ChangeTextObjectString(Hash(object), cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[17]);
		char split[64];
		sprintf_s(split, 0x40, "WORLD_TOUR_LOADING\\SPLIT_TIME_ON_%d", 5);
		sprintf_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[18]->m_pBuffer, 0x32, "%s", CreateStringFromTimeOffsetMS(best - bestShown));
		if (best == kNoBestTime)
		{
			sprintf_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[18]->m_pBuffer, 0x32, "");
		}
		ToolSceneManager()->ChangeTextObjectString(Hash(split), cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[18]);
		if (rank != 0xFFFFFFFF && rank != 0)
		{
			char rankObject[64];
			sprintf_s(rankObject, 0x40, "WORLD_TOUR_LOADING\\RANK_ON_%d", 5);
			sprintf_s(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[19]->m_pBuffer, 0x32, "%d", rank);
			ToolSceneManager()->ChangeTextObjectString(Hash(rankObject), cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[19]);
		}
		sprintf_s(object, 0x32, "%sARROW_ON_%d_STATE", "WORLD_TOUR_LOADING\\", 5);
		ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("USER"), Hash("USER"), PLAYBACK_LINEAR, true);
	}
}

cLoadingScreen::~cLoadingScreen()
{
}

// the loading card: the world tour event's details (mode, goal, target with its fields, medal) or
// the time attack ghosts, the background, the animations and five help tips (cycling 10..0x2D)
void cLoadingScreen::FillOutWorldTourTimeAttackLoadingScreen()
{
	static const char* positions[10] = {
		"FINISH_1ST", "FINISH_2ND", "FINISH_3RD", "FINISH_4TH", "FINISH_5TH",
		"FINISH_6TH", "FINISH_7TH", "FINISH_8TH", "FINISH_9TH", "FINISH_10TH"
	};  // 0x00BB578C
	ToolSceneManager()->CreateScene(Hash("WORLD_TOUR_LOADING"), true, 0);
	ToolSceneManager()->ShowScene(Hash("LOADING_ANIM_SCENE"));
	const bool worldTour = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_WorldTour;
	if (worldTour)
	{
		ToolSceneManager()->HideObject(Hash("WORLD_TOUR_LOADING\\TIME_ATTACK_STATS"), true);
	}
	else
	{
		ToolSceneManager()->HideObject(Hash("WORLD_TOUR_LOADING\\INFO_GROUP"), true);
		ToolSceneManager()->HideObject(Hash("WORLD_TOUR_LOADING\\TIME_ATTACK_OFFLINE"), true);
	}
	ToolSceneManager()->PlayObjectAnimByHash(Hash("WORLD_TOUR_LOADING\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
	SceneManager* const playScenes = ToolSceneManager();
	{
		const unsigned int end = Hash("TIP_SWITCH_END");
		const unsigned int loopStart = Hash("TIP_SWITCH_START");
		const unsigned int start = Hash("TIP_SWITCH_START");
		playScenes->PlayObjectAnimByHash(Hash("WORLD_TOUR_LOADING\\HELP_TIPS_GROUP"), start, loopStart, end, PLAYBACK_LINEAR, -1, true);
	}
	SceneManager* const playScenes2 = ToolSceneManager();
	{
		const unsigned int end = Hash("LOOP_END");
		const unsigned int loopStart = Hash("LOOP_START");
		const unsigned int start = Hash("LOOP_START");
		playScenes2->PlayObjectAnimByHash(Hash("LOADING_ANIM_SCENE\\LOADING_GROUP"), start, loopStart, end, PLAYBACK_LINEAR, -1, true);
	}
	const TrackInfo* const track = g_GameConfig.m_pTrack;
	ToolSceneManager()->SetNewTexture(Hash("WORLD_TOUR_LOADING\\BACKGROUND"), track->m_fruitBackground, track->m_loadingScreenScene);
	if (worldTour)
	{
		const WTBaseNodeInfo node = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]
			->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]];
		const WTEventInfo* const info = node.m_pEvent;
		const EventInfo* const event = GameDatabase::GetEvent(static_cast<unsigned int>(info->m_eventType));
		ToolSceneManager()->ChangeTextObjectString(Hash("WORLD_TOUR_LOADING\\GAME_MODE_TITLE"), event->m_sumoToolRefHash, Hash("GOAL_TEXT"));
		ToolSceneManager()->SetNewTexture(Hash("WORLD_TOUR_LOADING\\GAME_MODE_ICON"), event->m_sumoToolImageHash);
		const unsigned int difficulty = g_ASNProfile->m_difficulty;
		char* const target = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[0]->m_pBuffer;
		if (!info->m_timeBased)
		{
			const int value = ::cProgressUnlockHelpers::GetWorldTourPrimaryGoalValue(difficulty);
			char number[64];
			sprintf_s(number, 0x40, "%d", value);
			SlStringT<char> text(ToolSceneManager()->GetTextString(Hash("GOAL_TEXT"), event->m_targetHash));
			if (!(text == 0))
			{
				const unsigned int versusNames[4] = { Hash("VERSUS_EASY"), Hash("VERSUS_MEDIUM"), Hash("VERSUS_HARD"), Hash("VERSUS_EXPERT") };
				const unsigned int tankNames[4] = { Hash("PURSUIT_TANK_EASY"), Hash("PURSUIT_TANK_MEDIUM"), Hash("PURSUIT_TANK_HARD"),
												   Hash("PURSUIT_TANK_EXPERT") };
				text.Replace("{d}", GetSceneManager()->GetTextString(Hash("GOAL_TEXT"), versusNames[difficulty]));
				text.Replace("{t}", GetSceneManager()->GetTextString(Hash("GOAL_TEXT"), tankNames[difficulty]));
				text.Replace("{n}", number);
				if (value > 0 && value < 11)
				{
					sprintf_s(number, 0x40, "%s", GetSceneManager()->GetTextString(Hash("GOAL_TEXT"), Hash(positions[value - 1])));
					text.Replace("{p}", number);
					text.SetToUpper();
				}
				sprintf_s(target, 0x32, "%s", text.AsChar());
			}
			else
			{
				sprintf_s(target, 0x32, "%d", value);
			}
		}
		else
		{
			sprintf_s(target, 0x32, "%s", ::cProgressUnlockHelpers::GetWorldTourPrimaryGoalString(difficulty));
		}
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ChangeTextObjectString(Hash("WORLD_TOUR_LOADING\\EVENT_TARGET"), cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTargetTexts[0]);
		ToolSceneManager()->ChangeTextObjectString(Hash("WORLD_TOUR_LOADING\\EVENT_GOAL"), event->m_objectiveHash, Hash("GOAL_TEXT"));
		CSizedStringGen* const goal = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pGoalText;
		sprintf_s(goal->m_pBuffer, 0xC0, "%s", ::cProgressUnlockHelpers::GetWorldTourPrimaryGoalText(difficulty));
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ChangeTextObjectString(Hash("WORLD_TOUR_LOADING\\GOAL_TEXT"), goal);
		switch (difficulty)
		{
		case ::kClass_C:
		{
			SceneManager* const sceneManager = ToolSceneManager();
			const unsigned int texture = Hash("Medal_WorldTour_Bronze.tga");
			sceneManager->SetNewTexture(Hash("WORLD_TOUR_LOADING\\MEDAL_ICON"), texture);
			break;
		}
		case ::kClass_B:
		{
			SceneManager* const sceneManager = ToolSceneManager();
			const unsigned int texture = Hash("Medal_WorldTour_Silver.tga");
			sceneManager->SetNewTexture(Hash("WORLD_TOUR_LOADING\\MEDAL_ICON"), texture);
			break;
		}
		case ::kClass_A:
		{
			SceneManager* const sceneManager = ToolSceneManager();
			const unsigned int texture = Hash("Medal_WorldTour_Gold.tga");
			sceneManager->SetNewTexture(Hash("WORLD_TOUR_LOADING\\MEDAL_ICON"), texture);
			break;
		}
		case ::kClass_AllStar:
		{
			SceneManager* const sceneManager = ToolSceneManager();
			const unsigned int texture = Hash("Medal_WorldTour_AllStar.tga");
			sceneManager->SetNewTexture(Hash("WORLD_TOUR_LOADING\\MEDAL_ICON"), texture);
			break;
		}
		}
	}
	else if (!PartyManager::IsNetworkAvailableForMaster(false))
	{
		OverrideTAInfoOffline();
	}
	else
	{
		OverrideTAInfoMixed();
	}
	// five help tips from the profile's next tip on
	for (unsigned int tip = 0; tip < 5; ++tip)
	{
		char object[50];
		char name[10];
		sprintf_s(object, 0x32, "WORLD_TOUR_LOADING\\HELP_TIP_TEXT_%d", tip + 1);
		sprintf_s(name, 10, "TIP_%d", static_cast<int>(g_ASNProfile->m_nextTip) + 1);
		unsigned char* const text = reinterpret_cast<unsigned char*>(ToolSceneManager()->GetTextString(Hash("BUTTON_BAR"), Hash(name)));
		if (text != 0)
		{
			CSizedStringGen* const generator = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTexts1FC0[tip];
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->ReplaceTipText(reinterpret_cast<unsigned char*>(generator->m_pBuffer), text);
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ChangeTextObjectString(Hash(object), cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTexts1FC0[tip]);
		}
		g_ASNProfile->m_nextTip += 1;
		if (g_ASNProfile->m_nextTip > ::cASNProfile::kLastTip)
		{
			g_ASNProfile->m_nextTip = ::cASNProfile::kFirstTip;
		}
	}
}

// steps 2..5 of the world tour / time attack loading card: load the card and the track's picture,
// fill the card in, then as the fruit machine screen
void cLoadingScreen::WorldTourTimeAttackLoadingScreen()
{
	char path[100];
	const char* card = g_GameConfig.m_pTrack->m_pLoadingScreen;
	if (strcmp(card, "(unknown)") == 0)
	{
		card = "Loading_Afterburner";
	}
	sprintf_s(path, 100, "ui\\frontend\\Loading_WorldTour\\%s", card);
	if (m_updateStep == kStep_Load)
	{
		g_pResourceManager->LoadResource(SlStringT<char>("ui\\frontend\\Loading_WorldTour\\Loading_WorldTour"), ::eResourceType_SumoTool, true);
		g_pResourceManager->LoadResource(SlStringT<char>(path), ::eResourceType_SumoTool, true);
		m_updateStep = kStep_Loading;
	}
	if (m_updateStep == kStep_Loading)
	{
		if (g_pResourceManager->IsLoading(SlStringT<char>("ui\\frontend\\Loading_WorldTour\\Loading_WorldTour")) != 0)
		{
			return;
		}
		if (g_pResourceManager->IsLoading(SlStringT<char>(path)) != 0)
		{
			return;
		}
		FillOutWorldTourTimeAttackLoadingScreen();
		m_updateStep = kStep_Showing;
	}
	if (m_updateStep == kStep_Showing)
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("WORLD_TOUR_LOADING\\MAINGROUP")) != 0)
		{
			KillAllFrontend();
			m_updateStep = kStep_WaitLimbo;
		}
	}
	else if (m_updateStep == kStep_WaitLimbo && (SeApp::ms_pSingleton->m_limbo.m_waiting[0].GetSize() == 0 && SeApp::ms_pSingleton->m_limbo.m_waiting[1].GetSize() == 0 &&
		SeApp::ms_pSingleton->m_limbo.m_waiting[2].GetSize() == 0 && SeApp::ms_pSingleton->m_limbo.m_busy.GetSize() == 0))
	{
		EmSumoToolNode::FadeScreen(0, 0, 0, 0, 1.0f, ::eFaderOptions_OverEverything);
		NextState();
	}
}

// leaves at once when an online game fell apart; else fades in, waits for the transition, then runs
// the mode's loading screen (the fruit machine's resources go first where it is not shown)
void cLoadingScreen::Update()
{
	const int mode = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode;
	if (m_frontEndKilled == 0 && (mode == eFrontEndMode_Online || (mode == eFrontEndMode_PartyPlay && !cPartyPlayChooseNetType::m_bIsLocal)))
	{
		const int flow = cFrontEndManager::ms_pSE_RTTI_SINGLETON->HandleNetworkFlow(::cFrontEndManager::kNetMode_Lobby, true);
		if (flow != ::cFrontEndManager::kNetFlow_Continue && flow != ::cFrontEndManager::kNetFlow_InGame)
		{
			NextState();
			return;
		}
	}
	if (m_updateStep == kStep_Begin)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_Loading, OutputRouting_Main);
		if (static_cast<char>(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_inTransition) != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}
		EmSumoToolNode::FadeScreen(0, 0, 0, 0xFF, 1.0f, ::eFaderOptions_OverEverything);
		const unsigned int state = AudioGameSyncs::GetGameState(AudioState_LOADING);
		SlAudio_Wwise::SetState(AudioGameSyncs::GetGameState(AudioState_MixStates), state);
		m_updateStep = kStep_Transition;
		return;
	}
	if (m_updateStep == kStep_Transition)
	{
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished() && EmSumoToolNode::IsFadeActive() == 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
			m_updateStep = kStep_Load;
		}
		return;
	}
	switch (mode)
	{
	case eFrontEndMode_SingleRace:
	case eFrontEndMode_GrandPrix:
	case eFrontEndMode_Online:
	case eFrontEndMode_PartyPlay:
		FruitMachineLoadingScreen();
		break;
	case eFrontEndMode_WorldTour:
		g_pResourceManager->UnloadResource(SlStringT<char>("ui\\frontend\\fruitmachine\\fruitmachine"));
		WorldTourTimeAttackLoadingScreen();
		break;
	case eFrontEndMode_TimeAttack:
		g_pResourceManager->UnloadResource(SlStringT<char>("ui\\frontend\\fruitmachine\\fruitmachine"));
		WorldTourTimeAttackLoadingScreen();
		break;
	default:
		g_pResourceManager->UnloadResource(SlStringT<char>("ui\\frontend\\fruitmachine\\fruitmachine"));
		DefaultLoadingScreen();
		break;
	}
}
