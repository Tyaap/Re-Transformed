// The party mini game selection (it reuses the PARTYPLAY_MODE_SELECT scene): two rows of three cells
// (positions 0..2 and 4..6) filled from a table of eight mini game records (ninja tag, Billy Hatcher,
// ...). The selected cell is the static m_uiSelectedPos; the members hold one "unlocked" byte per cell,
// one "present" byte per cell (the game database lists the mini game) and the go-back flag. A value is
// 10 while a pop-up is up. Update, PreUpdate and PostUpdate inline Navigate; they are written with the
// call here.
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/Frontend/cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cHeaderHelper.h"
#include "cLicence.h"
#include "cMainMenuScene.h"
#include "cMouseMenuHelper.h"
#include "cPartyPlayGameModeSelect.h"
#include "cPartyPlayMiniGameModeSelect.h"
#include "cPartyPlayNoneGPTrackSelect.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "AnnouncerShoutHashes.h"

#include "Libraries/Race/Source/GameInfo.h"
#include "cPartyMenu.h"
#include <stdio.h>
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

unsigned int cPartyPlayMiniGameModeSelect::m_uiSelectedPos;                 // 0x00C52BE8
// eight records of five strings: the game mode name ("Shinobi"), the icon texture
// ("GameMode_Shinobi.tga"), the title text ("PLAYLIST_14"), the picture ("Mode_Ninjatag.tga")
// and the help text ("HIGHLIGHT_PARTY_NINJATAG")
extern const char* g_PartyPlayMiniGames[8][5] = { { "Shinobi", "GameMode_Shinobi.tga", "PLAYLIST_14", "Mode_Ninjatag.tga", "HIGHLIGHT_PARTY_NINJATAG" },{ "BillyHatcher", "GameMode_MonkeyBall.tga", "PLAYLIST_15", "Mode_Monkeyball.tga", "HIGHLIGHT_PARTY_MONKEYBALL" },{ 0, 0, 0, 0, 0 },{ 0, 0, 0, 0, 0 },{ 0, 0, 0, 0, 0 },{ 0, 0, 0, 0, 0 },{ 0, 0, 0, 0, 0 },{ 0, 0, 0, 0, 0 } }; // 0x00BA5368

namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: its parts triggered on, waiting for them.
	enum
	{
		kPreStep_Open = 0,
		kPreStep_Opening = 1
	};

	// Guessed: the names. The scene's steps in m_updateStep: taking input.
	enum
	{
		kStep_Input = 0
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: its parts triggered off, waiting for them.
	enum
	{
		kPostStep_Close = 0,
		kPostStep_Closing = 1
	};

	const unsigned int kNumGames = 8;

	enum
	{
		kGame_Name,
		kGame_Icon,
		kGame_Title,
		kGame_Picture,
		kGame_Help
	};
}

cPartyPlayMiniGameModeSelect::cPartyPlayMiniGameModeSelect()
{
	m_goBack = 0;
	for (unsigned int i = 0; i < kNumGames; ++i)
	{
		m_unlocked[i] = 1;
	}
}

// the answer to "quit the party?": yes leaves the screen, no closes the pop-up
void cPartyPlayMiniGameModeSelect::QuitPopupCallback(void* data, int answer)
{
	::cPartyPlayMiniGameModeSelect* const scene = static_cast<::cPartyPlayMiniGameModeSelect*>(data);
	if (scene != 0 && scene->m_updateStep == ::cFrontEndScene::kStep_PopUp)
	{
		if (answer == 0)
		{
			scene->m_updateStep = kStep_Input;
			return;
		}
		scene->NextState();
		scene->m_goBack = 1;
	}
}

// on to the track selection, or back to the main menu when the party is left
void cPartyPlayMiniGameModeSelect::Finish()
{
	if (m_goBack != 0)
	{
		cPartyMenu::m_bQuitPartyMenu = false;
		cPartyMenu::m_bCheckPartyMinigamePlayers = false;
		::cMainMenuScene* const scene = new ::cMainMenuScene();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cMainMenuScene", scene, 3);
	}
	else if (cPartyMenu::m_bQuitPartyMenu)
	{
		cPartyMenu::m_bQuitPartyMenu = false;
		cPartyMenu::m_bCheckPartyMinigamePlayers = false;
		::cMainMenuScene* const scene = new ::cMainMenuScene();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cMainMenuScene", scene, 3);
	}
	else if (m_uiSelectedPos == 2 || m_uiSelectedPos == 4)
	{
		::cPartyPlayNoneGPTrackSelect* const scene = new ::cPartyPlayNoneGPTrackSelect();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cPartyPlayNoneGPTrackSelect", scene, 3);
	}
	else
	{
		::cPartyPlayNoneGPTrackSelect* const scene = new ::cPartyPlayNoneGPTrackSelect();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cPartyPlayNoneGPTrackSelect", scene, 3);
	}
}

// the highlighted mini game is no longer new (only the first two cells carry a notification)
void cPartyPlayMiniGameModeSelect::MarkAsOld()
{
	const ::std::vector<EventInfo* > modes = FeGameDatabaseHelpers::GetAllAvailableGameModes();
	for (unsigned int i = 0; i < modes.size(); ++i)
	{
		EventInfo* const mode = modes[i];
		if (mode->m_nameHash == Hash("Shinobi") && m_uiSelectedPos == 0 && mode->m_unlocked != 0 &&
			mode->m_new != 0)
		{
			mode->m_new = 0;
			ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON1"), true);
		}
		if (mode->m_nameHash == Hash("BillyHatcher") && m_uiSelectedPos == 1 && mode->m_unlocked != 0 &&
			mode->m_new != 0)
		{
			mode->m_new = 0;
			ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON2"), true);
		}
	}
}

// moves the highlighter (2 / 4 the other row, 8 left, 0x10 right, wrapping inside the row of
// three; 0 just redraws it) when the target cell is present
void cPartyPlayMiniGameModeSelect::Navigate(unsigned int direction)
{
	unsigned int pos = m_uiSelectedPos;
	switch (direction)
	{
	case ::cFrontEndManager::Button_Up:
	case ::cFrontEndManager::Button_Down:
		pos = pos < 4 ? pos + 4 : pos - 4;
		break;
	case ::cFrontEndManager::Button_Left:
		pos = pos == 0 ? 2 : (pos == 4 ? 6 : pos - 1);
		break;
	case ::cFrontEndManager::Button_Right:
		pos = pos == 2 ? 0 : (pos == 6 ? 4 : pos + 1);
		break;
	}
	if (m_present[pos] == 0)
	{
		return;
	}
	if (direction != 0)
	{
		MarkAsOld();
	}
	m_uiSelectedPos = pos;
	char name[50];
	sprintf_s(name, 0x32, "POS_%d", pos + 1);
	ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\HILITE_POS"), Hash(name), Hash(name), PLAYBACK_LINEAR, true);
	// the highlight animation of a direction, played on an object
	if (direction == 0)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\HILITE_GROUP"), Hash("SELECT_UP_END"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
	}
	else
	{
		switch (direction)
		{
		case ::cFrontEndManager::Button_Left:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\HILITE_GROUP"), Hash("SELECT_RIGHT_START"), Hash("SLECT_RIGHT_END"), PLAYBACK_LINEAR, true);
			break;
		case ::cFrontEndManager::Button_Right:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\HILITE_GROUP"), Hash("SELECT_LEFT_START"), Hash("SELECT_LEFT_END"), PLAYBACK_LINEAR, true);
			break;
		case ::cFrontEndManager::Button_Down:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\HILITE_GROUP"), Hash("SELECT_UP_START"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
			break;
		case ::cFrontEndManager::Button_Up:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\HILITE_GROUP"), Hash("SELECT_DOWN_START"), Hash("SELECT_DOWN_END"), PLAYBACK_LINEAR, true);
			break;
		}
	}
	for (unsigned int option = 0; option < 8; ++option)
	{
		sprintf_s(name, 0x32, "PARTYPLAY_MODE_SELECT\\OPTION_%d", option + 1);
		if (direction == 0)
		{
			if (option == m_uiSelectedPos)
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_UP_END"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
			}
			else
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_0"), Hash("KEYFRAME_0"), PLAYBACK_LINEAR, true);
			}
		}
		else if (option == m_uiSelectedPos)
		{
			switch (direction)
			{
			case ::cFrontEndManager::Button_Left:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_RIGHT_START"), Hash("SLECT_RIGHT_END"), PLAYBACK_LINEAR, true);
				break;
			case ::cFrontEndManager::Button_Right:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_LEFT_START"), Hash("SELECT_LEFT_END"), PLAYBACK_LINEAR, true);
				break;
			case ::cFrontEndManager::Button_Down:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_UP_START"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
				break;
			case ::cFrontEndManager::Button_Up:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_DOWN_START"), Hash("SELECT_DOWN_END"), PLAYBACK_LINEAR, true);
				break;
			}
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_0"), Hash("KEYFRAME_0"), PLAYBACK_LINEAR, true);
		}
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetHelpText(Hash(g_PartyPlayMiniGames[m_uiSelectedPos][kGame_Help]), Hash("MENUSCENE"));
	if (direction != 0)
	{
		PlaySound(kSound_Navigate, OutputRouting_Main);
	}
}

// fills a cell per mini game the database lists (locked ones get the locked glass icon, new ones
// the exclamation mark) and hides the rest
void cPartyPlayMiniGameModeSelect::OverrideInfo()
{
	const ::std::vector<EventInfo* > modes = FeGameDatabaseHelpers::GetAllAvailableGameModes();
	for (unsigned int i = 0; i < 8; ++i)
	{
		m_present[i] = 0;
	}
	char name[100];
	for (unsigned int i = 0; i < modes.size(); ++i)
	{
		for (unsigned int game = 0; game < kNumGames; ++game)
		{
			const char* const* const record = g_PartyPlayMiniGames[game];
			if (record[kGame_Name] == 0 || modes[i]->m_nameHash != Hash(record[kGame_Name]))
			{
				continue;
			}
			const bool unlocked = modes[i]->m_unlocked;
			const unsigned int cell = game + 1;
			sprintf_s(name, 100, "PARTYPLAY_MODE_SELECT\\OPTION_%d", cell);
			ToolSceneManager()->ShowObject(Hash(name), true);
			sprintf_s(name, 100, "PARTYPLAY_MODE_SELECT\\TITLE_%d", cell);
			{
				SceneManager* const scenes = ToolSceneManager();
				const unsigned int sceneHash = Hash("PARTYPLAY_MODE_SELECT");
				const unsigned int title = Hash(record[kGame_Title]);
				scenes->ChangeTextObjectString(Hash(name), title, sceneHash);
			}
			sprintf_s(name, 100, "PARTYPLAY_MODE_SELECT\\PIC_%d", cell);
			ToolSceneManager()->SetNewTexture(Hash(name), Hash(record[kGame_Picture]));
			if (!unlocked)
			{
				sprintf_s(name, 100, "PARTYPLAY_MODE_SELECT\\ICON_%d", cell);
				ToolSceneManager()->SetNewTexture(Hash(name), Hash("Track_LockedGlass.tga"));
				m_unlocked[game] = 0;
				sprintf_s(name, 100, "PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON%d", cell);
				ToolSceneManager()->HideObject(Hash(name), true);
			}
			else
			{
				m_unlocked[game] = 1;
				sprintf_s(name, 100, "PARTYPLAY_MODE_SELECT\\ICON_%d", cell);
				ToolSceneManager()->SetNewTexture(Hash(name), Hash(record[kGame_Icon]));
				sprintf_s(name, 100, "PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON%d", cell);
				if (!modes[i]->m_new)
				{
					ToolSceneManager()->HideObject(Hash(name), true);
				}
				else
				{
					ToolSceneManager()->SetNewTexture(Hash(name), Hash("Notification_ExclamationMark.tga"));
					ToolSceneManager()->ShowObject(Hash(name), true);
				}
			}
			m_present[game] = 1;
			break;
		}
	}
	for (unsigned int game = 0; game < 8; ++game)
	{
		if (m_present[game] == 0)
		{
			sprintf_s(name, 100, "PARTYPLAY_MODE_SELECT\\OPTION_%d", game + 1);
			ToolSceneManager()->HideObject(Hash(name), true);
			m_unlocked[game] = 0;
		}
	}
}

void cPartyPlayMiniGameModeSelect::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(m_goBack);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
		if (m_goBack == 0)
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\MAINGROUP"), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, true);
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\MAINGROUP"), Hash("BACK_START"), Hash("BACK_END"), PLAYBACK_LINEAR, true);
		}
		Navigate(0);
		PlaySound(kSound_LargePaneOff, OutputRouting_Main);
		m_postUpdateStep = kPostStep_Closing;
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished())
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("PARTYPLAY_MODE_SELECT\\MAINGROUP")))
		{
			NextState();
		}
	}
}

void cPartyPlayMiniGameModeSelect::ClearData()
{
	MarkAsOld();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	ToolSceneManager()->KillScene(Hash("PARTYPLAY_MODE_SELECT"));
}

void cPartyPlayMiniGameModeSelect::PreUpdate()
{
	if (m_preUpdateStep == kPreStep_Open)
	{
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_inTransition != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}
		const unsigned int subHeader = Hash("SUBHEADER_PARTYPLAYGAMEMODESELECT");
		const unsigned int title = Hash("GAMEMODE");
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("MENUSCENE"), title, subHeader, 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		ToolSceneManager()->CreateScene(Hash("PARTYPLAY_MODE_SELECT"), true, 0);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
		OverrideInfo();
		Navigate(0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("PARTYPLAY_MODE_SELECT\\SELECT_%d"), 0, 1,
			::cTouchMenuArea::AreaType_Touch, 5, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Start();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
		const unsigned int licence = Hash("LICENCE");
		const unsigned int back = Hash("BACK");
		const unsigned int select = Hash("SELECT");
		const unsigned int help = Hash(g_PartyPlayMiniGames[m_uiSelectedPos][kGame_Help]);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("MENUSCENE"), help, true, 3, false, "{A}", select, "{B}", back, "{Y}", licence, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		PlaySound(kSound_LargePaneOn, OutputRouting_Main);
		m_preUpdateStep = kPreStep_Opening;
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("PARTYPLAY_MODE_SELECT\\MAINGROUP")))
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
			NextState();
		}
	}
}

void cPartyPlayMiniGameModeSelect::Update()
{
	if (cLicence::m_bTriggeredLicence || cPartyMenu::m_bDoingPartyMinigamePopup)
	{
		return;
	}
	if (cPartyMenu::m_bQuitPartyMenu)
	{
		NextState();
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
	if (m_state != kSceneState_Update)
	{
		return;
	}
	const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
	if (m_updateStep != kStep_Input)
	{
		return;
	}
	if ((buttons & ::cFrontEndManager::Button_Accept) != 0)
	{
		if (m_unlocked[m_uiSelectedPos] != 0)
		{
			cPartyPlayGameModeSelect::m_uiModeSelectedHash = Hash(g_PartyPlayMiniGames[m_uiSelectedPos][kGame_Name]);
			if (m_uiSelectedPos == 0)
			{
				Announcer::PlayAnnouncerShout(HASH_NinjaKnockout, 0, 0, 2000);
			}
			else if (m_uiSelectedPos == 1)
			{
				Announcer::PlayAnnouncerShout(HASH_BananaHeist, 0, 0, 2000);
			}
			PlaySound(kSound_Select, OutputRouting_Main);
			NextState();
		}
		return;
	}
	if ((buttons & ::cFrontEndManager::Button_Cancel) != 0)
	{
		// back: leave the party (the host is asked first)
		if (!Network_IsJoinedGame())
		{
			m_goBack = 1;
			PlaySound(kSound_Back, OutputRouting_Main);
			NextState();
			return;
		}
		if (!Network_AmIHost())
		{
			m_goBack = 1;
			NextState();
			return;
		}
		PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kPARTYPOPUPQUIT"), QuitPopupCallback, this, -1, 0, 0, -1, 0);
		m_updateStep = ::cFrontEndScene::kStep_PopUp;
		return;
	}
	if ((buttons & ::cFrontEndManager::Button_Right) != 0)
	{
		Navigate(::cFrontEndManager::Button_Right);
	}
	else if ((buttons & ::cFrontEndManager::Button_Left) != 0)
	{
		Navigate(::cFrontEndManager::Button_Left);
	}
	else if ((buttons & ::cFrontEndManager::Button_Up) != 0)
	{
		Navigate(::cFrontEndManager::Button_Up);
	}
	else if ((buttons & ::cFrontEndManager::Button_Down) != 0)
	{
		Navigate(::cFrontEndManager::Button_Down);
	}
	else if ((buttons & ::cFrontEndManager::Button_Y) != 0)
	{
		PlaySound(kSound_Select, OutputRouting_Main);
		::cLicence::SetLicenceType(false, 0);
		::cLicence* const licence = new ::cLicence();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", licence, 0x37);
	}
}

// a touch on a cell highlights it (one step from the current cell); a touch on the highlighted
// cell selects it
void cPartyPlayMiniGameModeSelect::TouchMenu_AreaPressed(unsigned int cell)
{
	if (m_updateStep != kStep_Input || cell >= 6)
	{
		return;
	}
	if (cell == m_uiSelectedPos)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, ::cFrontEndManager::Button_Accept);
		return;
	}
	if (cell / 5 == m_uiSelectedPos / 5)
	{
		if (m_uiSelectedPos < cell)
		{
			m_uiSelectedPos = cell - 1;
			Navigate(::cFrontEndManager::Button_Right);
			return;
		}
	}
	else
	{
		if (m_uiSelectedPos % 5 == cell % 5)
		{
			if (m_uiSelectedPos < cell)
			{
				m_uiSelectedPos = cell - 5;
				Navigate(::cFrontEndManager::Button_Down);
			}
			else
			{
				m_uiSelectedPos = cell + 5;
				Navigate(::cFrontEndManager::Button_Up);
			}
			return;
		}
		if (m_uiSelectedPos % 5 < cell % 5)
		{
			m_uiSelectedPos = cell - 1;
			Navigate(::cFrontEndManager::Button_Right);
			return;
		}
	}
	m_uiSelectedPos = cell + 1;
	Navigate(::cFrontEndManager::Button_Left);
}

cPartyPlayMiniGameModeSelect::~cPartyPlayMiniGameModeSelect()
{
}
