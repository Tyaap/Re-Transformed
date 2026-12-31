// The party play track selection for the modes without a grand prix (it reuses the PARTYPLAY_MODE_SELECT
// scene): one cell per party play event of the selected game mode, kept in the static m_AvailTracks; the
// highlighted one is the static m_uiSelectedTrack. A flag is set to go back to the network type choice
// (by the lost connection pop-up), another unlocks every track (a mini game with a single track), another
// is set when the screen is left backwards, and the idle time (the announcer repeats the prompt after 30
// seconds).
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "cButtonBar.h"
#include "cCharacterSelectMulti.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cHeaderHelper.h"
#include "cLicence.h"
#include "cLobby.h"
#include "cMainMenuScene.h"
#include "cMouseMenuHelper.h"
#include "cPartyPlayChooseNetType.h"
#include "cPartyPlayGameModeSelect.h"
#include "cPartyPlayMiniGameModeSelect.h"
#include "cPartyPlayNoneGPTrackSelect.h"
#include "cStartGame.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "Libraries/Race/Source/GenHashTable_AnnouncerHashes.h"
#include "SeCore/Common/SeClockManager.h"
#include "cPartyMenu.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "cPartyPlayDiffSelect.h"
#include "cFrontEndScene.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <vector>
#include <stdio.h>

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
}

unsigned int cPartyPlayNoneGPTrackSelect::m_uiSelectedTrack;  // 0x00C52A78
std::vector<PPEventInfo*> cPartyPlayNoneGPTrackSelect::m_AvailTracks;  // 0x00C52ABC

// the highlighted track is no longer new
void cPartyPlayNoneGPTrackSelect::MarkAsOld()
{
	PPEventInfo* const event = m_AvailTracks[m_uiSelectedTrack];
	if (event == 0)
	{
		return;
	}
	TrackInfo* const track = GameDatabase::GetTrack(event->m_track);
	if (track != 0 && track->m_new != 0)
	{
		track->m_new = 0;
	}
}

// on to the lobby (races), the character selection (mini games) or straight into Golden Axe;
// backwards to the game mode selection, or to the main menu when the party is left
void cPartyPlayNoneGPTrackSelect::Finish()
{
	if (m_backToNetType != 0)
	{
		cPartyPlayChooseNetType* const scene = new cPartyPlayChooseNetType();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cPartyPlayChooseNetType", scene, 3);
	}
	else if (m_goBack != 0)
	{
		if (cPartyPlayGameModeSelect::m_bModeIsMinigame)
		{
			cPartyPlayMiniGameModeSelect* const scene = new cPartyPlayMiniGameModeSelect();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cPartyPlayMiniGameModeSelect", scene, 3);
		}
		else
		{
			cPartyPlayGameModeSelect* const scene = new cPartyPlayGameModeSelect();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cPartyPlayGameModeSelect", scene, 3);
		}
	}
	else if (cPartyMenu::m_bQuitPartyMenu)
	{
		cPartyMenu::m_bQuitPartyMenu = false;
		cPartyMenu::m_bCheckPartyMinigamePlayers = false;
		cMainMenuScene* const scene = new cMainMenuScene();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cMainMenuScene", scene, 3);
	}
	else if (!cPartyPlayGameModeSelect::m_bModeIsMinigame)
	{
		cLobby* const scene = new cLobby();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLobby", scene, 3);
	}
	else if (cPartyPlayGameModeSelect::m_uiModeSelectedHash == Hash("GoldenAxe"))
	{
		cStartGame* const scene = new cStartGame();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cStartGame", scene, 3);
	}
	else
	{
		cCharacterSelectMulti* const scene = new cCharacterSelectMulti();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cCharacterSelectMulti", scene, 3);
	}
}

// one cell per available track (its picture and name; locked ones get the lock picture, new ones
// the notification); the unused cells are hidden
void cPartyPlayNoneGPTrackSelect::OverrideInfo()
{
	char name[50];
	for (unsigned int i = 0; i < m_AvailTracks.size(); ++i)
	{
		const unsigned int cell = i + 1;
		sprintf_s(name, sizeof(name), "PARTYPLAY_MODE_SELECT\\ICON_%d", cell);
		ToolSceneManager()->HideObject(Hash(name), true);
		sprintf_s(name, sizeof(name), "PARTYPLAY_MODE_SELECT\\ICON_SHADOW_%d", cell);
		ToolSceneManager()->HideObject(Hash(name), true);
		TrackInfo* const track = GameDatabase::GetTrack(m_AvailTracks[i]->m_track);
		bool notify = false;
		sprintf_s(name, sizeof(name), "PARTYPLAY_MODE_SELECT\\PIC_%d", cell);
		if (track->m_unlocked == 0 && m_allUnlocked == 0)
		{
			SceneManager* const sceneManager = ToolSceneManager();
			sceneManager->SetNewTexture(Hash(name), Hash("Mode_Locked.tga"));
		}
		else
		{
			ToolSceneManager()->SetNewTexture(Hash(name), track->m_partyPlayModeImageHash);
			notify = track->m_new != 0;
		}
		sprintf_s(name, sizeof(name), "PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON%d", cell);
		if (notify)
		{
			ToolSceneManager()->ShowObject(Hash(name), true);
		}
		else
		{
			ToolSceneManager()->HideObject(Hash(name), true);
		}
		sprintf_s(name, sizeof(name), "PARTYPLAY_MODE_SELECT\\TITLE_%d", cell);
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int bar = Hash("BUTTON_BAR");
		const unsigned int title = Hash(track->m_pSumoToolRefString);
		scenes->ChangeTextObjectString(Hash(name), title, bar);
	}
	for (unsigned int cell = m_AvailTracks.size() + 1; cell < 9; ++cell)
	{
		sprintf_s(name, sizeof(name), "PARTYPLAY_MODE_SELECT\\OPTION_%d", cell);
		ToolSceneManager()->HideObject(Hash(name), true);
	}
}

void cPartyPlayNoneGPTrackSelect::ClearData()
{
	MarkAsOld();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	ToolSceneManager()->KillScene(Hash("PARTYPLAY_MODE_SELECT"));
}

// moves the highlighter (8 left, 0x10 right, wrapping inside the row of five; 0 just redraws it)
// when the target cell holds a track
void cPartyPlayNoneGPTrackSelect::Navigate(unsigned int direction)
{
	unsigned int pos = m_uiSelectedTrack;
	switch (direction)
	{
	case cFrontEndManager::Button_Left:
		pos = pos == 0 ? 4 : (pos == 5 ? 9 : pos - 1);
		break;
	case cFrontEndManager::Button_Right:
		pos = pos == 4 ? 0 : (pos == 9 ? 5 : pos + 1);
		break;
	}
	if (m_AvailTracks.size() < pos + 1)
	{
		return;
	}
	if (direction != 0)
	{
		MarkAsOld();
	}
	m_uiSelectedTrack = pos;
	char name[50];
	sprintf_s(name, sizeof(name), "POS_%d", pos + 1);
	ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\HILITE_POS"), Hash(name), Hash(name), PLAYBACK_LINEAR, true);
	if (direction == 0)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\HILITE_GROUP"), Hash("START_UP_END"), Hash("START_UP_END"), PLAYBACK_LINEAR, true);
	}
	else
	{
		switch (direction)
		{
		case cFrontEndManager::Button_Left:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\HILITE_GROUP"), Hash("SELECT_RIGHT_START"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
			break;
		case cFrontEndManager::Button_Right:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\HILITE_GROUP"), Hash("SELECT_LEFT_START"), Hash("SELECT_LEFT_END"), PLAYBACK_LINEAR, true);
			break;
		case cFrontEndManager::Button_Down:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\HILITE_GROUP"), Hash("START_UP_START"), Hash("START_UP_END"), PLAYBACK_LINEAR, true);
			break;
		case cFrontEndManager::Button_Up:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\HILITE_GROUP"), Hash("SELECT_DOWN_START"), Hash("SELECT_DOWN_END"), PLAYBACK_LINEAR, true);
			break;
		}
	}
	for (unsigned int option = 0; option < 8; ++option)
	{
		sprintf_s(name, sizeof(name), "PARTYPLAY_MODE_SELECT\\OPTION_%d", option + 1);
		if (direction == 0)
		{
			if (option == pos)
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_UP_END"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
			}
			else
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_0"), Hash("KEYFRAME_0"), PLAYBACK_LINEAR, true);
			}
		}
		else if (option == pos)
		{
			switch (direction)
			{
			case cFrontEndManager::Button_Left:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_RIGHT_START"), Hash("SLECT_RIGHT_END"), PLAYBACK_LINEAR, true);
				break;
			case cFrontEndManager::Button_Right:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_LEFT_START"), Hash("SELECT_LEFT_END"), PLAYBACK_LINEAR, true);
				break;
			case cFrontEndManager::Button_Down:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_UP_START"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
				break;
			case cFrontEndManager::Button_Up:
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_DOWN_START"), Hash("SELECT_DOWN_END"), PLAYBACK_LINEAR, true);
				break;
			}
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_0"), Hash("KEYFRAME_0"), PLAYBACK_LINEAR, true);
		}
	}
	if (direction != 0)
	{
		PlaySound(kSound_Navigate, OutputRouting_Main);
	}
	OverrideInfo();
}

void cPartyPlayNoneGPTrackSelect::PreUpdate()
{
	if (m_preUpdateStep == kPreStep_Open)
	{
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_inTransition != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}
		ToolSceneManager()->CreateScene(Hash("PARTYPLAY_MODE_SELECT"), true, 0);
		OverrideInfo();
		ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
		Navigate(0);
		cHeaderHelper* const header = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader;
		const unsigned int subHeader = Hash("SUBHEADER_PARTYPLAYNONEGPTRACKSELECT");
		const unsigned int title = Hash("PARTYPLAY");
		header->SetDetails(Hash("MENUSCENE"), title, subHeader, 1, 0);
		header->TriggerOn();
		cTouchAreaList* const areas = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList;
		areas->Clear();
		areas->AddAreas(const_cast<char*>("PARTYPLAY_MODE_SELECT\\SELECT_%d"), 0, 1,
			::cTouchMenuArea::AreaType_Touch, 5, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cMouseMenuHelper* const mouse = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper;
		mouse->m_pListener = this;
		mouse->Start();
		cTouchMenuHelper* const touch = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr;
		touch->m_pListener = this;
		touch->SetDefaultPadAndTracker();
		touch->Start();
		cButtonBar* const bar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
		const unsigned int licence = Hash("LICENCE");
		const unsigned int back = Hash("BACK");
		const unsigned int select = Hash("SELECT");
		bar->SetText(Hash("MENUSCENE"), 0, true, 3, false, "{A}", select, "{B}", back, "{Y}", licence, 0);
		bar->TriggerOn(false, true, true, true, 0, 0);
		PlaySound(kSound_LargePaneOn, OutputRouting_Main);
		m_preUpdateStep = kPreStep_Opening;
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished())
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("PARTYPLAY_MODE_SELECT\\MAINGROUP")) && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
		{
			Announcer::PlayAnnouncerShout(HASH_Arena_Select, 0, 0, 2000);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
			NextState();
		}
	}
}

// the lost connection pop-up's callback: leave to the net type selection
void cPartyPlayNoneGPTrackSelect_NotOnlineCallback(void* data, int)  // 0x0086ABD0 folded with cPartyPlayDiffSelect_NotOnlineCallback on PC
{
	if (data != 0)
	{
		cPartyPlayNoneGPTrackSelect* const scene = static_cast<cPartyPlayNoneGPTrackSelect*>(data);
		scene->m_backToNetType = true;
		scene->NextState();
	}
}

void cPartyPlayNoneGPTrackSelect::Update()
{
	if (m_updateStep != kStep_Input || cLicence::m_bTriggeredLicence || cPartyMenu::m_bDoingPartyMinigamePopup)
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
	if (!cPartyPlayChooseNetType::m_bIsLocal && !PartyManager::IsNetworkAvailableForAll(false))
	{
		if (PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kDIALOG_NETWORK_LOST_CONNECTION"), cPartyPlayNoneGPTrackSelect_NotOnlineCallback, this, -1, 0, 0,
			-1, 0) != 0)
		{
			m_updateStep = cFrontEndScene::kStep_PopUp;
			return;
		}
	}
	if ((buttons & cFrontEndManager::Button_Accept) != 0)
	{
		// a locked track (or its locked mirror) can only be picked when everything is unlocked
		PPEventInfo* const event = cPartyPlayNoneGPTrackSelect::m_AvailTracks[cPartyPlayNoneGPTrackSelect::m_uiSelectedTrack];
		TrackInfo* const track = GameDatabase::GetTrack(event->m_track);
		const bool mirrored = event->m_mirrored;
		const bool unlocked = mirrored ? track->m_mirrorUnlocked : track->m_unlocked;
		if (!unlocked && m_allUnlocked == 0)
		{
			return;
		}
		PlaySound(kSound_Select, OutputRouting_Main);
		cLobby::m_PartyTrack = track;
		Announcer::PlayAnnouncerShout(track->m_announcerNameHash, 0, 0, 2000);
		cLobby::m_PartyPlayEvent = FeGameDatabaseHelpers::GetPartyPlayEventForGameModeAndTrack(cPartyPlayGameModeSelect::m_uiModeSelectedHash, track->m_nameHash,
			m_AvailTracks[m_uiSelectedTrack]->m_mirrored);
		if (cPartyPlayGameModeSelect::m_bModeIsMinigame && cPartyPlayGameModeSelect::m_uiModeSelectedHash == Hash("GoldenAxe"))
		{
			cPartyMenu::m_Disabled = true;
		}
		NextState();
	}
	else if ((buttons & cFrontEndManager::Button_Cancel) != 0)
	{
		m_goBack = 1;
		PlaySound(kSound_Back, OutputRouting_Main);
		NextState();
	}
	else if ((buttons & cFrontEndManager::Button_Right) != 0)
	{
		Navigate(cFrontEndManager::Button_Right);
	}
	else if ((buttons & cFrontEndManager::Button_Left) != 0)
	{
		Navigate(cFrontEndManager::Button_Left);
	}
	else if ((buttons & cFrontEndManager::Button_Y) != 0)
	{
		PlaySound(kSound_Select, OutputRouting_Main);
		cLicence::SetLicenceType(false, 0);
		cLicence* const licence = new cLicence();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", licence, 55);
	}
	else
	{
		// idle: the announcer repeats the prompt every 30 seconds
		m_idleTime += SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime;
		if (!(m_idleTime > kIdlePromptTime))
		{
			return;
		}
		Announcer::PlayAnnouncerShout(HASH_Arena_Select, 0, 0, 2000);
	}
	m_idleTime = 0.0f;
}

// a touch on a cell highlights it (one step from the current cell); a touch on the highlighted
// cell selects it
void cPartyPlayNoneGPTrackSelect::TouchMenu_AreaPressed(unsigned int cell)
{
	if (cell >= m_AvailTracks.size() || cell >= 6)
	{
		return;
	}
	if (cell == m_uiSelectedTrack)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, cFrontEndManager::Button_Accept);
		return;
	}
	if (cell / 5 == m_uiSelectedTrack / 5)
	{
		if (m_uiSelectedTrack < cell)
		{
			m_uiSelectedTrack = cell - 1;
			Navigate(cFrontEndManager::Button_Right);
			return;
		}
	}
	else
	{
		if (m_uiSelectedTrack % 5 == cell % 5)
		{
			if (m_uiSelectedTrack < cell)
			{
				m_uiSelectedTrack = cell - 5;
				Navigate(cFrontEndManager::Button_Down);
			}
			else
			{
				m_uiSelectedTrack = cell + 5;
				Navigate(cFrontEndManager::Button_Up);
			}
			return;
		}
		if (m_uiSelectedTrack % 5 < cell % 5)
		{
			m_uiSelectedTrack = cell - 1;
			Navigate(cFrontEndManager::Button_Right);
			return;
		}
	}
	m_uiSelectedTrack = cell + 1;
	Navigate(cFrontEndManager::Button_Left);
}

void cPartyPlayNoneGPTrackSelect::PostUpdate()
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
			ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\MAINGROUP"), Hash("BACK_START"), Hash("BACK_END"), PLAYBACK_LINEAR, false);
		}
		Navigate(0);
		PlaySound(kSound_LargePaneOff, OutputRouting_Main);
		m_postUpdateStep = kPostStep_Closing;
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished())
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("PARTYPLAY_MODE_SELECT\\MAINGROUP")) && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
		{
			NextState();
		}
	}
}

// collects the selected game mode's party play events; a mini game with a single track has it
// unlocked
cPartyPlayNoneGPTrackSelect::cPartyPlayNoneGPTrackSelect()
{
	m_goBack = 0;
	m_backToNetType = 0;
	m_allUnlocked = 0;
	m_AvailTracks.clear();
	m_idleTime = 0.0f;
	const std::vector<PPEventInfo*> events = FeGameDatabaseHelpers::GetAllPartyPlayEventsForGameMode(cPartyPlayGameModeSelect::m_uiModeSelectedHash);
	for (unsigned int i = 0; i < events.size(); ++i)
	{
		m_AvailTracks.push_back(events[i]);
	}
	if (cPartyPlayGameModeSelect::m_bModeIsMinigame && m_AvailTracks.size() == 1)
	{
		m_allUnlocked = 1;
	}
	if (m_AvailTracks.size() <= m_uiSelectedTrack)  // (size() - 1 < in the original)
	{
		m_uiSelectedTrack = 0;
	}
}

cPartyPlayNoneGPTrackSelect::~cPartyPlayNoneGPTrackSelect()
{
}
