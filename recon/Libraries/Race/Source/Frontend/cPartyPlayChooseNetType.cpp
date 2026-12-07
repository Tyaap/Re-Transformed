#include "Libraries/Race/Source/Frontend/cPartyPlayChooseNetType.h"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/Race/Source/Frontend/cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/Race/Source/RacingGame/c3dManager.h"
#include "cButtonBar.h"
#include "cCareerMenu.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cGrandPrixSelect.h"
#include "cHeaderHelper.h"
#include "cLicence.h"
#include "cLobby.h"
#include "cMainMenuScene.h"
#include "cMenuHelper.h"
#include "cPartyPlayGameModeSelect.h"
#include "cSingleRaceTrackSelect.h"
#include "cTimeAttackSelect.h"
#include "cVerticalMenuHelper.h"
#include "cWorldTourChapterSelect.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "AnnouncerShoutHashes.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/eFrontEndMode.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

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

bool cPartyPlayChooseNetType::m_bIsLAN;                                     // 0x00BD143C

unsigned int cPartyPlayChooseNetType::m_uiSelectedPos;                      // 0x00BD1438
unsigned int g_cPartyPlayChooseNetType_helpText[2] =
{
	Hash("HIGHLIGHT_PARTYLOCAL"),
	Hash("HIGHLIGHT_PARTYPRIVATE")
};      // 0x00BD14E4
bool cPartyPlayChooseNetType::m_bIsLocal;                                   // 0x00BD143D

cPartyPlayChooseNetType::cPartyPlayChooseNetType()
{
	m_leavingBackwards = false;
}

void cPartyPlayChooseNetType::PreUpdate()
{
	if (m_preUpdateStep == kPreStep_Open)
	{
		cLobby::m_bBeenToCharSelect = false;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = eFrontEndMode_None;

		::cHeaderHelper* const header = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader;
		const unsigned int subHeader = Hash("SUBHEADER_PARTYPLAYTYPE");
		const unsigned int title = Hash("PARTYPLAY");
		header->SetDetails(Hash("MENUSCENE"), title, subHeader, 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		if (static_cast<char>(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_inTransition) != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ShowTitleScreenIslands(false);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}

		::cMenuHelper* const menu = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu;
		const unsigned int online = Hash("ONLINE");
		const unsigned int onlineIcon = Hash("Main_Online.tga");
		const unsigned int local = Hash("LOCAL");
		const unsigned int localIcon = Hash("Main_Local.tga");
		::cMenuHelper::SetDetails(menu, 2, m_uiSelectedPos, 0, 0, 1, localIcon,
			local, 0, 0, 1, onlineIcon, online);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->HideExtraButtonText();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->m_pMouseListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->m_pTouchListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->TriggerOn();

		::cButtonBar* const bar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
		const unsigned int licence = Hash("LICENCE");
		const unsigned int back = Hash("BACK");
		const unsigned int select = Hash("SELECT");
		const unsigned int help = g_cPartyPlayChooseNetType_helpText[m_uiSelectedPos];
		bar->SetText(Hash("MENUSCENE"), help, true, 3, false, "{A}", select, "{B}", back, "{Y}", licence, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_SmallPaneOn, OutputRouting_Main);
		m_preUpdateStep = kPreStep_Opening;
	}

	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->HasMenuHelperAnimFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
		NextState();
	}
}

// a pop-up's close: the scene's update step goes back to 0
void FrontEnd_ClosePopupCallback(void* data, int)
{
	::cFrontEndScene* const scene = static_cast<::cFrontEndScene*>(data);
	if (scene != 0)
	{
		scene->m_updateStep = kStep_Input;
	}
}

// local play needs nothing; online play needs every member signed in (else the sign in flow
// starts); local play with a single member asks first
void cPartyPlayChooseNetType::Update()
{
	if (m_updateStep != kStep_Input || cLicence::m_bTriggeredLicence)
	{
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->UpdateTouchpad();
	if (m_state != kSceneState_Update)
	{
		return;
	}
	// (nothing while the platform's system interface is up)
	if (SumoPlatform::GetInstance()->m_pPlatform->m_signingIn != 0)
	{
		return;
	}
	const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
	if ((buttons & ::cFrontEndManager::Button_Accept) != 0)
	{
		const bool local = m_uiSelectedPos == kNetType_Local;
		if (m_uiSelectedPos != kNetType_Local)
		{
			if (!PartyManager::IsNetworkAvailableForAll(local))
			{
				PartyManager::SignInFlow(PartyManager::kFlow_Party, local, 0);
				return;
			}
		}
		if (m_uiSelectedPos == kNetType_Local)
		{
			if (PartyManager::CountMemberNum() > 1)
			{
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = eFrontEndMode_PartyPlay;
				PlaySound(kSound_Select, OutputRouting_Main);
				Announcer::PlayAnnouncerShout(HASH_Local_Game, 0, 0, 2000);
				NextState();
				return;
			}
			PlaySound(kSound_Error, OutputRouting_Main);
			m_updateStep = ::cFrontEndScene::kStep_PopUp;
			PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kPARTYPLAYWARNING"), FrontEnd_ClosePopupCallback, this, -1, 0, 0, -1, 0);
			return;
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode = eFrontEndMode_PartyPlay;
		PlaySound(kSound_Select, OutputRouting_Main);
		Announcer::PlayAnnouncerShout(HASH_Online, 0, 0, 2000);
		NextState();
		return;
	}
	if ((buttons & ::cFrontEndManager::Button_Right) != 0)
	{
		if (m_uiSelectedPos == kNetType_Local)
		{
			m_uiSelectedPos = kNetType_Online;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetHelpText(g_cPartyPlayChooseNetType_helpText[m_uiSelectedPos], Hash("MENUSCENE"));
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->SetHighlighter(m_uiSelectedPos, false, true, false);
			PlaySound(kSound_Navigate, OutputRouting_Main);
		}
	}
	else if ((buttons & ::cFrontEndManager::Button_Left) != 0)
	{
		if (m_uiSelectedPos != kNetType_Local)
		{
			--m_uiSelectedPos;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetHelpText(g_cPartyPlayChooseNetType_helpText[m_uiSelectedPos], Hash("MENUSCENE"));
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->SetHighlighter(m_uiSelectedPos, false, false, false);
			PlaySound(kSound_Navigate, OutputRouting_Main);
		}
	}
	else if ((buttons & ::cFrontEndManager::Button_Cancel) != 0)
	{
		m_leavingBackwards = true;
		PlaySound(kSound_Back, OutputRouting_Main);
		NextState();
	}
	else if ((buttons & ::cFrontEndManager::Button_Y) != 0)
	{
		PlaySound(kSound_Select, OutputRouting_Main);
		::cLicence::SetLicenceType(false, 0);
		::cLicence* const licence = new (kMemAlloc) ::cLicence();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", licence, 0x37);
	}
}

void cPartyPlayChooseNetType::TouchMenu_Progress()
{
	if (m_updateStep == kStep_Input)
	{
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, ::cFrontEndManager::Button_Accept);
	}
}

void cPartyPlayChooseNetType::TouchMenu_SelectionChanged(unsigned int position)
{
	if (position != m_uiSelectedPos)
	{
		m_uiSelectedPos = position;
		::cButtonBar* const bar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
		const unsigned int scene = Hash("MENUSCENE");
		bar->SetHelpText(g_cPartyPlayChooseNetType_helpText[m_uiSelectedPos], scene);
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
	}
}

void cPartyPlayChooseNetType::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->TriggerOff(m_leavingBackwards);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(m_leavingBackwards);
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_SmallPaneOff, OutputRouting_Main);
		m_postUpdateStep = kPostStep_Closing;
	}

	if (m_postUpdateStep == kPostStep_Closing && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->HasMenuHelperAnimFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished())
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->Kill();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
		NextState();
	}
}

// on to the game mode selection (the members' characters and scores start over), or back to the
// main menu
void cPartyPlayChooseNetType::Finish()
{
	if (m_leavingBackwards != 0)
	{
		::cMainMenuScene* const scene = new ::cMainMenuScene();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cMainMenuScene", scene, 3);
		return;
	}
	::cPartyPlayGameModeSelect* scene;
	switch (m_uiSelectedPos)
	{
	case kNetType_Local:
		m_bIsLAN = true;
		m_bIsLocal = true;
		for (unsigned int i = 0; i <PartyManager::CountMemberNum(); ++i)
		{
			PartyManager::SetMemberCharacter(PartyManager::GetPadIndexByCount(i), -1);
		}
		for (unsigned int i = 0; i <PartyManager::CountMemberNum(); ++i)
		{
			PartyManager::SetMemberPartyPlayOfflineScore(PartyManager::GetPadIndexByCount(i), 0);
		}
		scene = new ::cPartyPlayGameModeSelect();
		break;
	case kNetType_Online:
		m_bIsLAN = false;
		m_bIsLocal = false;
		for (unsigned int i = 0; i <PartyManager::CountMemberNum(); ++i)
		{
			PartyManager::SetMemberCharacter(PartyManager::GetPadIndexByCount(i), -1);
		}
		for (unsigned int i = 0; i <PartyManager::CountMemberNum(); ++i)
		{
			PartyManager::SetMemberPartyPlayOfflineScore(PartyManager::GetPadIndexByCount(i), 0);
		}
		scene = new ::cPartyPlayGameModeSelect();
		break;
	default:
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cPartyPlayGameModeSelect", scene, 3);
}

// 0x008C6AA0 folded into cCareerMenu::ClearData on PC (identical code)
void cPartyPlayChooseNetType::ClearData()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMenu->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
}

cPartyPlayChooseNetType::~cPartyPlayChooseNetType()
{
}
