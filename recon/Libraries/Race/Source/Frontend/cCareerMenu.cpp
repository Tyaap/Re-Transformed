// The career menu: world tour, grand prix, time attack and single race, shown with the four-icon menu
// helper (front end manager, each entry shows how many new things it has: new world tour events, new
// grand prix, new tracks). m_uiSelectedPos is the highlighted entry, with a help text hash per entry.
// A flag says the scene is left backwards (to the main menu), a value times the idle announcer line,
// and a touch "progress" request is kept.
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "cButtonBar.h"
#include "cCareerMenu.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cGrandPrixSelect.h"
#include "cHeaderHelper.h"
#include "cLicence.h"
#include "cMainMenuScene.h"
#include "cMenuHelper.h"
#include "cSingleRaceTrackSelect.h"
#include "cTimeAttackSelect.h"
#include "cWorldTourChapterSelect.h"
#include "SlCore/Common/MemAllocNew.h"
#include "Libraries/Race/Source/GenHashTable_AnnouncerHashes.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/eFrontEndMode.h"
#include "cPartyPlayChooseNetType.h"
#include "cFrontEndScene.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <new>

namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: the first frame (the island camera off), its parts triggered
	// on, waiting for them.
	enum
	{
		kPreStep_Begin = 0,
		kPreStep_Open = 1,
		kPreStep_Opening = 2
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

	enum
	{
		kEntry_WorldTour,
		kEntry_GrandPrix,
		kEntry_TimeAttack,
		kEntry_SingleRace
	};
}

unsigned int cCareerMenu::m_uiSelectedPos;  // 0x00C56890
unsigned int CareerMenuHelpHashes[4] =
{
	Hash("HIGHLIGHT_CAREER_WT"),
	Hash("HIGHLIGHT_CAREER_GP"),
	Hash("HIGHLIGHT_CAREER_TA"),
	Hash("HIGHLIGHT_CAREER_SR")
};  // 0x00C5693C

// the time attack warning's close: the scene's update step goes back to 0
void CareerMenuTimeAttack_PopupCallBack(void* data, int)  // 0x00706980 folded with PartyPlayMenuNetWarning_PopupCallBack on PC
{
	cFrontEndScene* const scene = static_cast<cFrontEndScene*>(data);
	if (scene != 0)
	{
		scene->m_updateStep = kStep_Input;
	}
}

cCareerMenu::cCareerMenu()
{
	m_idleTime = 0.0f;
	m_leavingBackwards = false;
	m_progressRequested = 0;
}

void cCareerMenu::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_SmallPaneOff, OutputRouting_Main);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->TriggerOff(m_leavingBackwards);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(m_leavingBackwards);
		if (m_uiSelectedPos != kEntry_TimeAttack && m_uiSelectedPos != kEntry_SingleRace &&
			m_leavingBackwards == 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->StartTransition();
		}
		m_postUpdateStep = kPostStep_Closing;
	}
	if (m_postUpdateStep == kPostStep_Closing && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->HasMenuHelperAnimFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
	{
		NextState();
	}
}

void cCareerMenu::ClearData()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
}

// opens the scene of the chosen entry (or the main menu when going back)
void cCareerMenu::Finish()
{
	const char* name;
	cFrontEndScene* scene = 0;
	if (m_leavingBackwards == 0)
	{
		switch (m_uiSelectedPos)
		{
		case kEntry_WorldTour:
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = eFrontEndMode_WorldTour;
			scene = new (kMemAlloc) cWorldTourChapterSelect();
			name = "cWorldTourChapterSelect";
			break;
		case kEntry_GrandPrix:
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = eFrontEndMode_GrandPrix;
			scene = new (kMemAlloc) cGrandPrixSelect();
			name = "cGrandPrixSelect";
			break;
		case kEntry_TimeAttack:
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = eFrontEndMode_TimeAttack;
			scene = new (kMemAlloc) cTimeAttackSelect();
			name = "cTimeAttackSelect";
			break;
		case kEntry_SingleRace:
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = eFrontEndMode_SingleRace;
			scene = new (kMemAlloc) cSingleRaceTrackSelect();
			name = "cSingleRaceTrackSelect";
			break;
		default:
			return;
		}
	}
	else
	{
		scene = new cMainMenuScene();
		name = "cMainMenuScene";
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene(name, scene, 3);
}

void cCareerMenu::TouchMenu_Progress()
{
	m_progressRequested = 1;
}

void cCareerMenu::TouchMenu_SelectionChanged(unsigned int position)
{
	if (position != m_uiSelectedPos)
	{
		m_uiSelectedPos = position;
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_Navigate, OutputRouting_Main);
		cButtonBar* const bar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
		bar->SetHelpText(CareerMenuHelpHashes[m_uiSelectedPos], Hash("MENUSCENE"));
		m_idleTime = 0.0f;
	}
}

// the announcer names the highlighted entry; time attack with more than one party member warns
// first (it is a single player mode)
void cCareerMenu::AnnounceSelection()
{
	switch (m_uiSelectedPos)
	{
	case kEntry_WorldTour:
		Announcer::PlayAnnouncerShout(HASH_WorldTour_Select, 0, 0, 2000);
		return;
	case kEntry_GrandPrix:
		Announcer::PlayAnnouncerShout(HASH_GP_Select, 0, 0, 2000);
		return;
	case kEntry_TimeAttack:
		break;
	case kEntry_SingleRace:
		Announcer::PlayAnnouncerShout(HASH_Mode_SingleRace, 0, 0, 2000);
		return;
	default:
		return;
	}
	if (PartyManager::CountMemberNum() == 1)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = eFrontEndMode_TimeAttack;
		Announcer::PlayAnnouncerShout(HASH_Mode_TimeAttack, 0, 0, 2000);
		return;
	}
	m_updateStep = cFrontEndScene::kStep_PopUp;
	PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kTIMEATTACKWARNING"), CareerMenuTimeAttack_PopupCallBack, this, -1, 0, 0, -1, 0);
}

cCareerMenu::~cCareerMenu()
{
}

void cCareerMenu::Update()
{
	if (cLicence::m_bTriggeredLicence)
	{
		return;
	}
	if (m_updateStep == kStep_Input)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->UpdateTouchpad();
		if (m_state != kSceneState_Update)
		{
			return;
		}
		const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
		if ((buttons & cFrontEndManager::Button_Accept) != 0 || m_progressRequested != 0)
		{
			m_progressRequested = 0;
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
			AnnounceSelection();
			if (m_updateStep != cFrontEndScene::kStep_PopUp)
			{
				m_idleTime = 0.0f;
				NextState();
			}
		}
		else if ((buttons & cFrontEndManager::Button_Right) != 0)
		{
			if (m_uiSelectedPos < kEntry_SingleRace)
			{
				++m_uiSelectedPos;
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetHelpText(CareerMenuHelpHashes[m_uiSelectedPos], Hash("MENUSCENE"));
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->SetHighlighter(m_uiSelectedPos, false, true, false);
				cFrontEndScene::PlaySound(cFrontEndScene::kSound_Navigate, OutputRouting_Main);
				m_idleTime = 0.0f;
			}
		}
		else if ((buttons & cFrontEndManager::Button_Left) != 0)
		{
			if (m_uiSelectedPos != 0)
			{
				--m_uiSelectedPos;
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetHelpText(CareerMenuHelpHashes[m_uiSelectedPos], Hash("MENUSCENE"));
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->SetHighlighter(m_uiSelectedPos, false, false, false);
				cFrontEndScene::PlaySound(cFrontEndScene::kSound_Navigate, OutputRouting_Main);
				m_idleTime = 0.0f;
			}
		}
		else if ((buttons & cFrontEndManager::Button_Cancel) != 0)
		{
			m_leavingBackwards = true;
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_Back, OutputRouting_Main);
			NextState();
			m_idleTime = 0.0f;
		}
		else if ((buttons & cFrontEndManager::Button_Y) != 0)
		{
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
			cLicence::SetLicenceType(false, 0);
			cLicence* const licence = new (kMemAlloc) cLicence();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", licence, 55);
			m_idleTime = 0.0f;
		}
		else
		{
			// nudge the player with the career line every 30 seconds
			const float idle = SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime + m_idleTime;
			m_idleTime = idle;
			if (kIdlePromptTime < idle)
			{
				Announcer::PlayAnnouncerShout(HASH_Career_Select, 0, 0, 2000);
				m_idleTime = 0.0f;
			}
		}
	}
	m_progressRequested = 0;
}

void cCareerMenu::PreUpdate()
{
	const int step = m_preUpdateStep;
	m_progressRequested = 0;
	if (step == kPreStep_Begin)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = eFrontEndMode_None;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(cFrontEndManager::FE_Music_MainMenu, OutputRouting_Main);
		m_preUpdateStep = kPreStep_Open;
		return;
	}
	if (step == kPreStep_Open)
	{
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_SmallPaneOn, OutputRouting_Main);
		if (static_cast<char>(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_inTransition) != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}
		cHeaderHelper* const header = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader;
		header->SetDetails(Hash("MENUSCENE"), Hash("CAREER"), Hash("SUBHEADER_CAREERMENU"), 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();

		// how many new things each entry leads to
		const int newTracks = static_cast<int>(FeGameDatabaseHelpers::GetNewNoneArenaTracks().size());
		const unsigned int tracksAreNew = newTracks != 0;
		const int newEvents = FeGameDatabaseHelpers::GetNumberofRealWTEventsNew();
		const unsigned int eventsAreNew = newEvents != 0;
		const int newGPs = static_cast<int>(FeGameDatabaseHelpers::GetNewGPs().size());
		const unsigned int gpsAreNew = newGPs != 0;
		cMenuHelper* const menu = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu;
		cMenuHelper::SetDetails(menu, 4, m_uiSelectedPos,
			eventsAreNew, newEvents, 1, Hash("Main_WorldTour.tga"), Hash("WORLD_TOUR"),
			gpsAreNew, newGPs, 1, Hash("Main_GrandPrix.tga"), Hash("GRAND_PRIX"),
			tracksAreNew, newTracks, 1, Hash("Main_TimeAttack.tga"), Hash("TIME_ATTACK"),
			tracksAreNew, newTracks, 1, Hash("Main_SingleRace.tga"), Hash("SINGLE_RACE"));
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->HideExtraButtonText();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->m_pTouchListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->m_pMouseListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->TriggerOn();

		cButtonBar* const bar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
		bar->SetText(Hash("MENUSCENE"), CareerMenuHelpHashes[m_uiSelectedPos], true, 3, false, "{A}", Hash("SELECT"), "{B}",
			Hash("BACK"), "{Y}", Hash("LICENCE"), 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		m_preUpdateStep = kPreStep_Opening;
		return;
	}
	if (step == kPreStep_Opening && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->HasMenuHelperAnimFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
	{
		Announcer::PlayAnnouncerShout(HASH_Career_Select, 0, 0, 2000);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
		NextState();
	}
}
