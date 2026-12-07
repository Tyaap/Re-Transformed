#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/Frontend/cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cHeaderHelper.h"
#include "cLicence.h"
#include "cMouseMenuHelper.h"
#include "cNetwork.h"
#include "cPartyPlayChooseNetType.h"
#include "cPartyPlayGameModeSelect.h"
#include "cPartyPlayNoneGPTrackSelect.h"
#include "cPartyPlayTrackSelect.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "AnnouncerShoutHashes.h"

#include <stdio.h>
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/eFrontEndMode.h"
#include "Libraries/Race/Source/Frontend/cPartyPlayDiffSelect.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

bool cPartyPlayGameModeSelect::m_bModeIsMinigame;                           // 0x00BE0190
unsigned int cPartyPlayGameModeSelect::m_uiModeSelectedHash;                // 0x00BE018C

unsigned int cPartyPlayGameModeSelect::m_uiSelectedPos;                     // 0x00BE0188
unsigned int g_PartyPlayModeHelpTexts[5] =
{
	Hash("HIGHLIGHT_PARTY_RACE"),
	Hash("HIGHLIGHT_PARTY_BATTLEARENA"),
	Hash("HIGHLIGHT_PARTY_BATTLERACE"),
	Hash("HIGHLIGHT_PARTY_CAPTURE"),
	Hash("HIGHLIGHT_PARTY_BOOST")
};      // 0x00BE01D4
extern const char* g_PartyPlayModeNames[5] = {
	"SingleRace", "BattleArena", "BattleRace", "CaptureTheChao",
	"BoostRace"
};                           // 0x00B7C6C8  "SingleRace", "BattleArena", ...
extern const unsigned int g_PartyPlayModeShouts[5] = { HASH_Mode_Race, HASH_Announcer_BattleArena, HASH_Announcer_BattleRace, HASH_Mode_Chao, HASH_Announcer_BoostRace }; // 0x00A17768  announcer shout per cell
int g_PartyPlayGameModeSelect_customEventCounter;                                       // 0x00C51A08  cleared by the constructor  Guessed: the name.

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

cPartyPlayGameModeSelect::cPartyPlayGameModeSelect()
{
	g_PartyPlayGameModeSelect_customEventCounter = 0;
	m_goBack = 0;
	for (unsigned int i = 0; i < 8; ++i)
	{
		m_unlocked[i] = 1;
	}
}

// the answer to "quit the party?": yes leaves the screen, no closes the pop-up
void cPartyPlayGameModeSelect::QuitPopupCallback(void* data, int answer)
{
	::cPartyPlayGameModeSelect* const scene = static_cast<::cPartyPlayGameModeSelect*>(data);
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

void cPartyPlayGameModeSelect::PlayGameModeSelectAudio()
{
	Announcer::PlayAnnouncerShout(g_PartyPlayModeShouts[cPartyPlayGameModeSelect::m_uiSelectedPos], 0, 0, 2000);
}

// on to the track selection (the GP style one for single race, battle race and capture the
// chao), or back to the network type choice
void cPartyPlayGameModeSelect::Finish()
{
	if (m_goBack == 0)
	{
		const unsigned int pos = cPartyPlayGameModeSelect::m_uiSelectedPos;
		if (pos == 0 || pos == 2 || pos == 4)
		{
			::cPartyPlayTrackSelect* const scene = new ::cPartyPlayTrackSelect();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cPartyPlayTrackSelect", scene, 3);
		}
		else
		{
			::cPartyPlayNoneGPTrackSelect* const scene = new ::cPartyPlayNoneGPTrackSelect();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cPartyPlayNoneGPTrackSelect", scene, 3);
		}
	}
	else
	{
		::cPartyPlayChooseNetType* const scene = new ::cPartyPlayChooseNetType();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cPartyPlayChooseNetType", scene, 3);
	}
}

// locked modes get the lock picture, new ones the exclamation mark
void cPartyPlayGameModeSelect::OverrideInfo()
{
	const ::std::vector<EventInfo* > modes = FeGameDatabaseHelpers::GetAllAvailableGameModes();
	for (unsigned int i = 0; i < modes.size(); ++i)
	{
		if (modes[i]->m_nameHash == Hash("SingleRace"))
		{
			if (!modes[i]->m_unlocked)
			{
				ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\ICON_1"), true);
				ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\ICON_SHADOW_1"), true);
				SceneManager* const sceneManager = ToolSceneManager();
				const unsigned int textureHash = Hash("Mode_Locked.tga");
				sceneManager->SetNewTexture(Hash("PARTYPLAY_MODE_SELECT\\PIC_1"), textureHash);
				m_unlocked[0] = 0;
				ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON1"), true);
			}
			else if (modes[i]->m_new)
			{
				SceneManager* const sceneManager2 = ToolSceneManager();
				const unsigned int textureHash2 = Hash("Notification_ExclamationMark.tga");
				sceneManager2->SetNewTexture(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON1"), textureHash2);
				ToolSceneManager()->ShowObject(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON1"), true);
			}
			else
			{
				ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON1"), true);
			}
		}
		if (modes[i]->m_nameHash == Hash("BattleArena"))
		{
			if (!modes[i]->m_unlocked)
			{
				ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\ICON_2"), true);
				ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\ICON_SHADOW_2"), true);
				SceneManager* const sceneManager3 = ToolSceneManager();
				const unsigned int textureHash3 = Hash("Mode_Locked.tga");
				sceneManager3->SetNewTexture(Hash("PARTYPLAY_MODE_SELECT\\PIC_2"), textureHash3);
				ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON2"), true);
				m_unlocked[1] = 0;
			}
			else if (modes[i]->m_new)
			{
				SceneManager* const sceneManager4 = ToolSceneManager();
				const unsigned int textureHash4 = Hash("Notification_ExclamationMark.tga");
				sceneManager4->SetNewTexture(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON2"), textureHash4);
				ToolSceneManager()->ShowObject(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON2"), true);
			}
			else
			{
				ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON2"), true);
			}
		}
		if (modes[i]->m_nameHash == Hash("BattleRace"))
		{
			if (!modes[i]->m_unlocked)
			{
				ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\ICON_3"), true);
				ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\ICON_SHADOW_3"), true);
				SceneManager* const sceneManager5 = ToolSceneManager();
				const unsigned int textureHash5 = Hash("Mode_Locked.tga");
				sceneManager5->SetNewTexture(Hash("PARTYPLAY_MODE_SELECT\\PIC_3"), textureHash5);
				ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON3"), true);
				m_unlocked[2] = 0;
			}
			else if (modes[i]->m_new)
			{
				SceneManager* const sceneManager6 = ToolSceneManager();
				const unsigned int textureHash6 = Hash("Notification_ExclamationMark.tga");
				sceneManager6->SetNewTexture(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON3"), textureHash6);
				ToolSceneManager()->ShowObject(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON3"), true);
			}
			else
			{
				ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON3"), true);
			}
		}
		if (modes[i]->m_nameHash == Hash("CaptureTheChao"))
		{
			if (!modes[i]->m_unlocked)
			{
				ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\ICON_4"), true);
				ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\ICON_SHADOW_4"), true);
				SceneManager* const sceneManager7 = ToolSceneManager();
				const unsigned int textureHash7 = Hash("Mode_Locked.tga");
				sceneManager7->SetNewTexture(Hash("PARTYPLAY_MODE_SELECT\\PIC_4"), textureHash7);
				ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON4"), true);
				m_unlocked[3] = 0;
			}
			else if (modes[i]->m_new)
			{
				SceneManager* const sceneManager8 = ToolSceneManager();
				const unsigned int textureHash8 = Hash("Notification_ExclamationMark.tga");
				sceneManager8->SetNewTexture(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON4"), textureHash8);
				ToolSceneManager()->ShowObject(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON4"), true);
			}
			else
			{
				ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON4"), true);
			}
		}
		if (modes[i]->m_nameHash == Hash("BoostRace"))
		{
			if (!modes[i]->m_unlocked)
			{
				ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\ICON_5"), true);
				ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\ICON_SHADOW_5"), true);
				SceneManager* const sceneManager9 = ToolSceneManager();
				const unsigned int textureHash9 = Hash("Mode_Locked.tga");
				sceneManager9->SetNewTexture(Hash("PARTYPLAY_MODE_SELECT\\PIC_5"), textureHash9);
				ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON5"), true);
				m_unlocked[4] = 0;
			}
			else if (modes[i]->m_new)
			{
				SceneManager* const sceneManager10 = ToolSceneManager();
				const unsigned int textureHash10 = Hash("Notification_ExclamationMark.tga");
				sceneManager10->SetNewTexture(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON5"), textureHash10);
				ToolSceneManager()->ShowObject(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON5"), true);
			}
			else
			{
				ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON5"), true);
			}
		}
	}
}

// the highlighted mode is no longer new
void cPartyPlayGameModeSelect::MarkAsOld()
{
	const ::std::vector<EventInfo* > modes = FeGameDatabaseHelpers::GetAllAvailableGameModes();
	for (unsigned int i = 0; i < modes.size(); ++i)
	{
		if (modes[i]->m_nameHash == Hash("SingleRace") && cPartyPlayGameModeSelect::m_uiSelectedPos == 0 && modes[i]->m_unlocked && modes[i]->m_new)
		{
			modes[i]->m_new = false;
			ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON1"), true);
		}

		if (modes[i]->m_nameHash == Hash("BattleArena") && cPartyPlayGameModeSelect::m_uiSelectedPos == 1 && modes[i]->m_unlocked && modes[i]->m_new)
		{
			modes[i]->m_new = false;
			ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON2"), true);
		}

		if (modes[i]->m_nameHash == Hash("BattleRace") && cPartyPlayGameModeSelect::m_uiSelectedPos == 2 && modes[i]->m_unlocked && modes[i]->m_new)
		{
			modes[i]->m_new = false;
			ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON3"), true);
		}

		if (modes[i]->m_nameHash == Hash("CaptureTheChao") && cPartyPlayGameModeSelect::m_uiSelectedPos == 4 && modes[i]->m_unlocked && modes[i]->m_new)
		{
			modes[i]->m_new = false;
			ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON4"), true);
		}

		if (modes[i]->m_nameHash == Hash("BoostRace") && cPartyPlayGameModeSelect::m_uiSelectedPos == 5 && modes[i]->m_unlocked && modes[i]->m_new)
		{
			modes[i]->m_new = false;
			ToolSceneManager()->HideObject(Hash("PARTYPLAY_MODE_SELECT\\NOTIFICATION_ICON5"), true);
		}
	}
}

void cPartyPlayGameModeSelect::ClearData()
{
	MarkAsOld();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	ToolSceneManager()->KillScene(Hash("PARTYPLAY_MODE_SELECT"));
}

// moves the highlighter (direction 8 left, 0x10 right; 0 just redraws it)
void cPartyPlayGameModeSelect::Navigate(unsigned int direction)
{
	unsigned int pos = cPartyPlayGameModeSelect::m_uiSelectedPos;
	if (direction != 0)
	{
		switch (direction)
		{
		case ::cFrontEndManager::Button_Left:
			pos = pos == 0 ? 4 : (pos == 5 ? 9 : pos - 1);
			break;
		case ::cFrontEndManager::Button_Right:
			pos = pos == 4 ? 0 : (pos == 9 ? 5 : pos + 1);
			break;
		}
		MarkAsOld();
	}
	cPartyPlayGameModeSelect::m_uiSelectedPos = pos;
	char name[50];
	sprintf_s(name, 0x32, "POS_%d", pos + 1);
	ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\HILITE_POS"), Hash(name), Hash(name), PLAYBACK_LINEAR, true);
	if (direction == 0)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\HILITE_GROUP"), Hash("SELECT_UP_END"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
	}
	else
	{
		switch (direction)
		{
		case ::cFrontEndManager::Button_Up:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\HILITE_GROUP"), Hash("SELECT_DOWN_START"), Hash("SELECT_DOWN_END"), PLAYBACK_LINEAR, true);
			break;
		case ::cFrontEndManager::Button_Down:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\HILITE_GROUP"), Hash("SELECT_UP_START"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
			break;
		case ::cFrontEndManager::Button_Left:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\HILITE_GROUP"), Hash("SELECT_RIGHT_START"), Hash("SLECT_RIGHT_END"), PLAYBACK_LINEAR, true);
			break;
		case ::cFrontEndManager::Button_Right:
			ToolSceneManager()->PlayObjectAnimByHash(Hash("PARTYPLAY_MODE_SELECT\\HILITE_GROUP"), Hash("SELECT_LEFT_START"), Hash("SELECT_LEFT_END"), PLAYBACK_LINEAR, true);
			break;
		}
	}
	for (unsigned int option = 0; option < 8; ++option)
	{
		sprintf_s(name, 0x32, "PARTYPLAY_MODE_SELECT\\OPTION_%d", option + 1);
		if (option == cPartyPlayGameModeSelect::m_uiSelectedPos)
		{
			if (direction == 0)
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_UP_END"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
			}
			else
			{
				switch (direction)
				{
				case ::cFrontEndManager::Button_Up:
					ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_DOWN_START"), Hash("SELECT_DOWN_END"), PLAYBACK_LINEAR, true);
					break;
				case ::cFrontEndManager::Button_Down:
					ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_UP_START"), Hash("SELECT_UP_END"), PLAYBACK_LINEAR, true);
					break;
				case ::cFrontEndManager::Button_Left:
					ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_RIGHT_START"), Hash("SLECT_RIGHT_END"), PLAYBACK_LINEAR, true);
					break;
				case ::cFrontEndManager::Button_Right:
					ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("SELECT_LEFT_START"), Hash("SELECT_LEFT_END"), PLAYBACK_LINEAR, true);
					break;
				}
			}
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(name), Hash("KEYFRAME_0"), Hash("KEYFRAME_0"), PLAYBACK_LINEAR, true);
		}
	}
	if (direction != 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetHelpText(g_PartyPlayModeHelpTexts[cPartyPlayGameModeSelect::m_uiSelectedPos], Hash("MENUSCENE"));
		PlaySound(kSound_Navigate, OutputRouting_Main);
	}
}

void cPartyPlayGameModeSelect::PostUpdate()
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
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pNetwork->Reset(true);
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

void cPartyPlayGameModeSelect::PreUpdate()
{
	if (m_preUpdateStep == kPreStep_Open)
	{
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_inTransition != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("MENUSCENE"), Hash("GAMEMODE"), Hash("SUBHEADER_PARTYPLAYGAMEMODESELECT"), 1, 0);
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
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("MENUSCENE"), g_PartyPlayModeHelpTexts[cPartyPlayGameModeSelect::m_uiSelectedPos], true, 3, false, "{A}", Hash("SELECT"), "{B}", Hash("BACK"), "{Y}",
			Hash("LICENCE"), 0);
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

void cPartyPlayGameModeSelect::Update()
{
	if (m_updateStep != kStep_Input || cLicence::m_bTriggeredLicence)
	{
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
		PopUpManager* const popups = PopUpManager::ms_pSE_RTTI_SINGLETON;
		if (popups->PostOpenRequest(Hash("kDIALOG_NETWORK_LOST_CONNECTION"), PartyPlay_LostConnectionPopupCallback, this, -1, 0, 0, -1, 0) != 0)
		{
			m_updateStep = ::cFrontEndScene::kStep_PopUp;
			return;
		}
	}
	if ((buttons & ::cFrontEndManager::Button_Accept) != 0)
	{
		if (m_unlocked[cPartyPlayGameModeSelect::m_uiSelectedPos] != 0)
		{
			m_uiModeSelectedHash = Hash(g_PartyPlayModeNames[cPartyPlayGameModeSelect::m_uiSelectedPos]);
			PlayGameModeSelectAudio();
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
		const unsigned int text = Hash(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_Online ? "kMATCHMAKINGPOPUPQUIT" : "kPARTYPOPUPQUIT");
		PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(text, QuitPopupCallback, this, -1, 0, 0, -1, 0);
		m_updateStep = ::cFrontEndScene::kStep_PopUp;
		return;
	}
	if ((buttons & ::cFrontEndManager::Button_Right) != 0)
	{
		Navigate(::cFrontEndManager::Button_Right);
		return;
	}
	if ((buttons & ::cFrontEndManager::Button_Left) != 0)
	{
		Navigate(::cFrontEndManager::Button_Left);
		return;
	}
	if ((buttons & ::cFrontEndManager::Button_Y) != 0)
	{
		PlaySound(kSound_Select, OutputRouting_Main);
		::cLicence::SetLicenceType(false, 0);
		::cLicence* const licence = new (kMemAlloc) ::cLicence();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", licence, 0x37);
	}
}

// a touch on a cell highlights it (one step from the current cell); a touch on the highlighted
// cell selects it
void cPartyPlayGameModeSelect::TouchMenu_AreaPressed(unsigned int cell)
{
	if (cell >= 6)
	{
		return;
	}
	unsigned int& pos = cPartyPlayGameModeSelect::m_uiSelectedPos;
	if (cell != pos)
	{
		if (cell / 5 == pos / 5)
		{
			const unsigned int direction = pos < cell ? ::cFrontEndManager::Button_Right : ::cFrontEndManager::Button_Left;
			if (cell > pos)
			{
				pos = cell - 1;
			}
			else
			{
				pos = cell + 1;
			}
			Navigate(direction);
			return;
		}
		if (pos % 5 == cell % 5)
		{
			// the other row: highlight down (4) or up (2)
			const unsigned int direction = pos < cell ? ::cFrontEndManager::Button_Down : ::cFrontEndManager::Button_Up;
			if (cell > pos)
			{
				pos = cell - 5;
			}
			else
			{
				pos = cell + 5;
			}
			Navigate(direction);
			return;
		}
		const unsigned int direction = pos % 5 < cell % 5 ? ::cFrontEndManager::Button_Right : ::cFrontEndManager::Button_Left;
		if (cell % 5 > pos % 5)
		{
			pos = cell - 1;
		}
		else
		{
			pos = cell + 1;
		}
		Navigate(direction);
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, ::cFrontEndManager::Button_Accept);
}
