// The options at the end of a race: a vertical menu of two or three items depending on the mode (world tour:
// retry / quit, plus skip after three failures, or continue / play again once passed; single race: replay /
// quit; grand prix: next race / restart / quit with the next rounds' tracks shown in "GP_NEXT_RACE", or
// continue / restart after the final round). Restarting or quitting a grand prix asks for confirmation first.
// The state's members are read raw (three bases): the ITouchMenu base, the IMouseMenu base, the step, the
// number of items, the selected item, a flag cleared on confirm, the saved input focus, four texts, and the
// list of the grand prix next race resources. The k* names are descriptive guesses.
#include "CSizedStringGen.inl"
#include "AnimSequenceManager.h"

#include "CSizedStringGen.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/StateMachine.h"
#include "GrandPrixTournament.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "ResourceList.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "User.h"
#include "Libraries/Race/Source/Frontend/cASNProfile.h"
#include "Libraries/Race/Source/Frontend/cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/Frontend/cFrontEndScene.h"
#include "Libraries/Race/Source/Frontend/cHeaderHelper.h"
#include "Libraries/Race/Source/Frontend/cTouchMenuHelper.h"
#include "Libraries/Race/Source/Frontend/cProgressUnlockHelpers.h"
#include "Libraries/Race/Source/Frontend/cVerticalMenuHelper.h"
#include "Libraries/Race/Source/Frontend/cWorldTourChapterSelect.h"
#include "Libraries/Race/Source/Frontend/cWorldTourSelectEvent.h"
#include <stdio.h>
#include <string.h>
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/RacingGame/UIDataFunctions.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

CSceneHelper g_FinalOptions_stringsScene;                      // 0x00C50110  "POST_RACE_STRINGS"
CSceneHelper g_NextRaceGP;                                     // 0x00C50170  "GP_NEXT_RACE"
// the menus' items, each list ended by 0
const char* g_FinalOptions_worldTourPassed[3] = { "CONTINUE", "PLAY_AGAIN", 0 };              // 0x00B9C250  CONTINUE, PLAY_AGAIN
extern const char* g_FinalOptions_worldTour[3] = { "RETRY", "QUIT", 0 };                    // 0x00B9C25C  RETRY, QUIT
extern const char* g_FinalOptions_worldTourSkip[4] = { "RETRY", "QUIT", "SKIP", 0 };                // 0x00B9C268  RETRY, QUIT, SKIP
const char* g_FinalOptions_singleRace[3] = { "REPLAY_RACE", "QUIT", 0 };                   // 0x00B9C278  REPLAY_RACE, QUIT
const char* g_FinalOptions_grandPrix[4] = { "NEXT_RACE", "RESTART_GP", "QUIT", 0 };                    // 0x00B9C284  NEXT_RACE, RESTART_GP, QUIT
const char* g_FinalOptions_grandPrixOver[3] = { "CONTINUE", "RESTART_GP", 0 };                // 0x00B9C294  CONTINUE, RESTART_GP

namespace
{
	// m_selected in each menu: the index of the item picked. Known: the items (the tables above);
	// Guessed: the type names and the enumerator spelling.
	enum eWorldTourOption  // g_FinalOptions_worldTour / worldTourSkip
	{
		WorldTourOption_Retry = 0,
		WorldTourOption_Quit = 1,
		WorldTourOption_Skip = 2
	};
	enum eWorldTourPassedOption  // g_FinalOptions_worldTourPassed
	{
		WorldTourPassedOption_Continue = 0,
		WorldTourPassedOption_PlayAgain = 1
	};
	enum eSingleRaceOption  // g_FinalOptions_singleRace
	{
		SingleRaceOption_ReplayRace = 0,
		SingleRaceOption_Quit = 1
	};
	enum eGrandPrixOption  // g_FinalOptions_grandPrix
	{
		GrandPrixOption_NextRace = 0,
		GrandPrixOption_RestartGP = 1,
		GrandPrixOption_Quit = 2
	};
	enum eGrandPrixOverOption  // g_FinalOptions_grandPrixOver
	{
		GrandPrixOverOption_Continue = 0,
		GrandPrixOverOption_RestartGP = 1
	};

	const unsigned int kNumTexts = 4;
	const unsigned int kTextSize = 0x40;
	const int kNumGrandPrixRounds = 4;

	const unsigned int kSkipOnRetry = 3; // guessed name: the retry that skips the user

	enum
	{
		kStep_LoadNextRace,
		kStep_Show,
		kStep_WaitShown,
		kStep_Select,
		kStep_Popup,
		kStep_PopupOpen = 6,
		kStep_WaitHidden = 9,
		kStep_NextRound = 10,
		kStep_Confirmed = 0xB,
		kStep_Failed = 0xC
	};
}

void GameState_ShowFinalOptionsMenu_PopupCallBack(void* data, int button)
{
	if (data == 0)
	{
		return;
	}
	if (button == 1)
	{
		if (!IsFinalRoundComplete())
		{
			g_NextRaceGP.PlayObjectAnim("GP_NEXT_RACE", "ANIM_ON_END", "ANIM_ON_START", PLAYBACK_LINEAR, true);
		}
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_SmallPaneOff, OutputRouting_Main);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->TriggerOff(true, true, true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(true);
		static_cast<GameState_ShowFinalOptionsMenu*>(data)->m_step = kStep_WaitHidden;
		return;
	}
	static_cast<GameState_ShowFinalOptionsMenu*>(data)->m_step = kStep_WaitShown;
}

void GameState_ShowFinalOptionsMenu::OnUpdate()
{
	if (GetSceneManager() == 0 && m_step != kStep_Failed)
	{
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->UpdateControllers(1, true);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->UpdateTouchpad();
	g_AnimSequence.OnUpdate();
	switch (m_step)
	{
	case kStep_LoadNextRace:
		if (!m_resources.IsLoaded())
		{
			return;
		}
		m_step = kStep_Failed;
		if (!IsFinalRoundComplete())
		{
			if (!g_NextRaceGP.CreateScene("GP_NEXT_RACE", true, 0))
			{
				return;
			}
			g_NextRaceGP.PlayObjectAnim("GP_NEXT_RACE_MOVE", "ANIM_ON_START", "ANIM_ON_END", PLAYBACK_LINEAR, true);
			g_NextRaceGP.WaitObjectAnim("ANIM_ON_START");
			const char* const roundKeyframes[3] = { "1_SELECTED", "2_TO_3_START", "3_TO_4_START" };
			if (GrandPrixTournament::m_CurrentRound >= 1 && GrandPrixTournament::m_CurrentRound <= 3)
			{
				g_NextRaceGP.SetObjectKeyframe("GP_NEXT_RACE", "KEYFRAME_0",
					roundKeyframes[GrandPrixTournament::m_CurrentRound - 1], 1.0f, true);
			}
			// the four rounds' track names and pictures
			int round = kNumGrandPrixRounds;
			while (round--)
			{
				char object[64];
				char trackName[64];
				sprintf(object, "TRACK_INFO_LINE_2_%d", round + 1);
				g_NextRaceGP.ChangeObjectString(object, GetNextRaceGPTrackInfoLine2(round), Hash("BUTTON_BAR"));
				strcpy_s(trackName, sizeof(trackName),
					GrandPrixTournament::GetRoundTrackShortName(round));
				for (unsigned int i = 0; i < strlen(trackName); ++i)
				{
					if (trackName[i] >= 'a' && trackName[i] <= 'z')
					{
						trackName[i] -= 0x20;
					}
				}
				sprintf(object, "TRACK_IMAGE_%d", round + 1);
				const unsigned int scene = Hash(trackName);
				g_NextRaceGP.SetNewTexture(object, GetNextRaceGPTrackImageHash(round), scene);
			}
		}
		m_step = kStep_Show;
		return;
	case kStep_Show:
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_SmallPaneOn, OutputRouting_Main);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->TriggerOn(true, true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->m_shown = 0;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->m_pTouchListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->m_pMouseListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		m_step = kStep_WaitShown;
		return;
	case kStep_WaitShown:
		if (!cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->HasVerticalMenuHelperAnimFinished() || !cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() ||
			!g_NextRaceGP.ObjectAnimFinished())
		{
			return;
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->m_shown = 1;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->SetHighlighter(m_selected, true, true, true, false, false);
		if (GetGameMode() == eGameMode_GrandPrix && !IsFinalRoundComplete())
		{
			switch (GrandPrixTournament::m_CurrentRound)
			{
			case 0:
				break;
			case 1:
				g_NextRaceGP.PlayObjectAnim("GP_NEXT_RACE", "1_SELECTED", "1_TO_2_ANIM_END", PLAYBACK_LINEAR, true);
				break;
			case 2:
				g_NextRaceGP.PlayObjectAnim("GP_NEXT_RACE", "2_TO_3_ANIM_START", "2_TO_3_ANIM_END",
					PLAYBACK_LINEAR, true);
				break;
			case 3:
				g_NextRaceGP.PlayObjectAnim("GP_NEXT_RACE", "3_TO_4_ANIM_START", "3_TO_4_ANIM_END",
					PLAYBACK_LINEAR, true);
				break;
			default:
				g_NextRaceGP.HideObject("HI_LIGHT", true);
				break;
			}
		}
		m_step = kStep_Select;
		return;
	case kStep_Select:
	{
		const unsigned int pad = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
		if ((pad & ::cFrontEndManager::Button_Accept) == 0)
		{
			if ((pad & ::cFrontEndManager::Button_Down) != 0)
			{
				if (m_selected < m_numItems - 1)
				{
					::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
					m_selected = (m_selected + 1) % m_numItems;
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->SetHighlighter(m_selected, false, true, false, false, false);
				}
			}
			else if ((pad & ::cFrontEndManager::Button_Up) != 0 && m_selected > 0)
			{
				::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
				m_selected = (m_numItems - 1 + m_selected) % m_numItems;
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->SetHighlighter(m_selected, false, false, false, false, false);
			}
			return;
		}
		m_flag = 0;
		switch (GetGameMode())
		{
		case eGameMode_WorldTour:
			m_step = kStep_Popup;
			if (IsWorldTourPassed())
			{
				switch (m_selected)
				{
				case WorldTourPassedOption_Continue:
					m_step = kStep_Confirmed;
					break;
				case WorldTourPassedOption_PlayAgain:
					m_step = kStep_Confirmed;
					break;
				}
				return;
			}
			m_step = kStep_Confirmed;
			return;
		case eGameMode_SingleRace:
			m_step = kStep_Confirmed;
			return;
		case eGameMode_GrandPrix:
			m_step = kStep_Popup;
			break;
		default:
			m_step = kStep_Popup;
			return;
		}
		if (IsFinalRoundComplete())
		{
			switch (m_selected)
			{
			case GrandPrixOverOption_Continue:
				m_step = kStep_Confirmed;
				break;
			case GrandPrixOverOption_RestartGP:
				m_step = kStep_Confirmed;
				break;
			}
			return;
		}
		const char* question;
		switch (m_selected)
		{
		case GrandPrixOption_NextRace:
			GameManager::ms_pSE_RTTI_SINGLETON->TournamentProgressRound();
			m_step = kStep_NextRound;
			return;
		case GrandPrixOption_RestartGP:
			question = "kRESTART_GP";
			break;
		case GrandPrixOption_Quit:
			question = "kQUIT";
			break;
		default:
			return;
		}
		PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash(question), GameState_ShowFinalOptionsMenu_PopupCallBack, this,
			0xFFFFFFFF, 0, 0, 0, 0);
		m_step = kStep_PopupOpen;
		return;
	}
	case kStep_Popup:
		m_step = kStep_PopupOpen;
		return;
	case kStep_WaitHidden:
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->HasVerticalMenuHelperAnimFinished())
		{
			m_step = kStep_Confirmed;
		}
		return;
	case kStep_Confirmed:
	case kStep_Failed:
	{
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
		const int mode = GetGameMode();
		if (mode == eGameMode_WorldTour)
		{
			if (!IsWorldTourPassed())
			{
				switch (m_selected)
				{
				case WorldTourOption_Retry:
					if (RaceHandler::m_pTrack->m_pInfo->m_arena != 0)
					{
						Goto(StateID_RestartRace);
					}
					else
					{
						Goto(StateID_ShowSelectDifficulty);
					}
					return;
				case WorldTourOption_Quit:
					// one fewer retry left on the profile and every racer's user back to the quit state
					if (g_ASNProfile != 0)
					{
						const int retries = g_ASNProfile->m_retries;
						g_ASNProfile->m_retries = retries == 0 ? 0 : retries - 1;
					}
					for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
					{
						Racer* const racer = RaceHandler::GetCar(i);
						if (racer != 0 && racer->m_pUser != 0)
						{
							::User* const user = racer->m_pUser;
							user->m_fruitMachineItem = 0;
							user->m_fruitMachineChallenge = 0;
							user->m_fruitMachineMode = ::User::kFruitMachineMode_None;
						}
					}
					GameManager::ms_pSE_RTTI_SINGLETON->QuitGame();
					return;
				case WorldTourOption_Skip:
					::cProgressUnlockHelpers::SetCurrentWorldTourEventDifficultyAchieved(true);
					::cProgressUnlockHelpers::UnlockNextWorldTourItems(true, false, false);
					GameManager::ms_pSE_RTTI_SINGLETON->QuitGame();
					return;
				}
				return;
			}
			switch (m_selected)
			{
			case WorldTourPassedOption_Continue:
				// one fewer retry left on the profile and every racer's user back to the quit state
				if (g_ASNProfile != 0)
				{
					const int retries = g_ASNProfile->m_retries;
					g_ASNProfile->m_retries = retries == 0 ? 0 : retries - 1;
				}
				for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
				{
					Racer* const racer = RaceHandler::GetCar(i);
					if (racer != 0 && racer->m_pUser != 0)
					{
						::User* const user = racer->m_pUser;
						user->m_fruitMachineItem = 0;
						user->m_fruitMachineChallenge = 0;
						user->m_fruitMachineMode = ::User::kFruitMachineMode_None;
					}
				}
				GameManager::ms_pSE_RTTI_SINGLETON->QuitGame();
				return;
			case WorldTourPassedOption_PlayAgain:
				if (RaceHandler::m_pTrack->m_pInfo->m_arena != 0)
				{
					Goto(StateID_RestartRace);
				}
				else
				{
					Goto(StateID_ShowSelectDifficulty);
				}
				return;
			}
			return;
		}
		if (mode == eGameMode_SingleRace)
		{
			if (m_selected == SingleRaceOption_ReplayRace)
			{
				if (RaceHandler::m_pTrack->m_pInfo->m_arena != 0)
				{
					Goto(StateID_RestartRace);
				}
				else
				{
					Goto(StateID_ShowSelectDifficulty);
				}
			}
			else if (m_selected == SingleRaceOption_Quit)
			{
				GameManager::ms_pSE_RTTI_SINGLETON->QuitGame();
			}
			return;
		}
		if (mode != eGameMode_GrandPrix)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->QuitGame();
			return;
		}
		if (!IsFinalRoundComplete())
		{
			switch (m_selected)
			{
			case GrandPrixOption_NextRace:
				GameManager::ms_pSE_RTTI_SINGLETON->TournamentProgressRound();
				return;
			case GrandPrixOption_RestartGP:
				Goto(StateID_ShowSelectDifficulty);
				return;
			case GrandPrixOption_Quit:
				GameManager::ms_pSE_RTTI_SINGLETON->QuitGame();
				return;
			}
			return;
		}
		if (m_selected == GrandPrixOverOption_Continue)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->QuitGame();
		}
		else if (m_selected == GrandPrixOverOption_RestartGP)
		{
			Goto(StateID_ShowSelectDifficulty);
		}
		return;
	}
	default:
		return;
	}
}

void GameState_ShowFinalOptionsMenu::OnExit()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	g_FinalOptions_stringsScene.Release();
	g_NextRaceGP.Release();
	m_resources.UnloadResources();
	for (unsigned int i = 0; i < kNumTexts; ++i)
	{
		delete m_pTexts[i];
	}
	ReleaseFocus(m_focus);
}

void GameState_ShowFinalOptionsMenu::TouchMenu_Progress()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, ::cFrontEndManager::Button_Accept);
}

void GameState_ShowFinalOptionsMenu::TouchMenu_SelectionChanged(unsigned int item)
{
	if (static_cast<int>(item) != m_selected)
	{
		m_selected = item;
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
	}
}

void GameState_ShowFinalOptionsMenu::TouchMenu_ValueChanged(unsigned int, unsigned int)
{
	::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
}

void GameState_ShowFinalOptionsMenu::OnEnter()
{
	for (unsigned int i = 0; i < kNumTexts; ++i)
	{
		m_pTexts[i] = new CSizedStringGen(kTextSize);
	}
	CaptureFocus(m_focus);
	if (Network_IsNetworkGame() && Network_AmIHost())
	{
		Network_EndGame();
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseCursor->Show();
	m_step = kStep_Failed;
	if (!g_FinalOptions_stringsScene.CreateScene("POST_RACE_STRINGS", true, 0))
	{
		return;
	}
	m_step = kStep_Show;
	const char* const* items;
	switch (GetGameMode())
	{
	case eGameMode_WorldTour:
	{
		items = g_FinalOptions_worldTour;
		const Racer* const racer =
			RaceHandler::GetRacerOfControlType(static_cast<EControlTypes>(cFrontEndManager::m_MasterPlayerDevice));
		if (racer != 0 && racer->m_pUser != 0)
		{
			::User* const user = racer->m_pUser;
			if (!IsWorldTourPassed())
			{
				const unsigned int event = cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter];
				if (user->m_retryEvent == -1)
				{
					user->m_retryEvent = event;
					user->m_retryCount = 0;
				}
				// after three failures of the same event it may be skipped
				if (static_cast<unsigned int>(user->m_retryEvent) == event && ++user->m_retryCount >= kSkipOnRetry)
				{
					items = g_FinalOptions_worldTourSkip;
				}
			}
			else
			{
				items = g_FinalOptions_worldTourPassed;
				user->m_retryCount = 0;
				user->m_retryEvent = -1;
			}
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("POST_RACE_STRINGS"), Hash("WT_OPTIONS"), 0, 1, 0);
		if (items == 0)
		{
			m_step = kStep_Failed;
			return;
		}
		break;
	}
	case eGameMode_SingleRace:
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("POST_RACE_STRINGS"), Hash("SR_OPTIONS"), 0, 1, 0);
		items = g_FinalOptions_singleRace;
		break;
	case eGameMode_GrandPrix:
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("POST_RACE_STRINGS"), Hash("GP_OPTIONS"), 0, 1, 0);
		m_step = kStep_LoadNextRace;
		if (!IsFinalRoundComplete())
		{
			items = g_FinalOptions_grandPrix;
			ResourceList& resources = m_resources;
			int round = kNumGrandPrixRounds;
			while (round != 0)
			{
				--round;
				char resource[128];
				sprintf_s(resource, sizeof(resource), "ui\\frontend\\GP_Next_Race\\GP_Next_Race_%s",
					GrandPrixTournament::GetRoundTrackShortName(round));
				resources.AddResource(SlStringT<char>(resource), ::eResourceType_SumoTool, false);
			}
			resources.AddResource(SlStringT<char>("ui\\frontend\\GP_Next_Race\\GP_Next_Race"), ::eResourceType_SumoTool, false);
			resources.StartLoadResources();
		}
		else
		{
			items = g_FinalOptions_grandPrixOver;
		}
		break;
	default:
		m_step = kStep_Failed;
		return;
	}
	m_selected = 0;
	m_numItems = 0;
	while (items[m_numItems] != 0)
	{
		++m_numItems;
	}
	::cVerticalMenuHelper* const menu = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu;
	switch (m_numItems)
	{
	case 1:
		::cVerticalMenuHelper::SetDetails(menu, false, true, 0, 0x14, static_cast<int>(Hash("POST_RACE_STRINGS")), 1, 0, 0,
			Hash(items[0]), 0, 0);
		break;
	case 2:
		::cVerticalMenuHelper::SetDetails(menu, false, true, 0, 0x12, static_cast<int>(Hash("POST_RACE_STRINGS")), 2, 0, 0,
			Hash(items[0]), 0, 0, 0, Hash(items[1]), 0, 0);
		break;
	case 3:
		::cVerticalMenuHelper::SetDetails(menu, false, true, 0, 0x10, static_cast<int>(Hash("POST_RACE_STRINGS")), 3, 0, 0,
			Hash(items[0]), 0, 0, 0, Hash(items[1]), 0, 0, 0, Hash(items[2]), 0, 0);
		break;
	default:
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("POST_RACE_STRINGS"), 0, false, 1, false, "{A}", Hash("SELECT"), 0);
}
