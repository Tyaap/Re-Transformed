#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/MemoryCard/Common/SeMemoryCardManager.h"
#include "cASNProfile.h"
#include "cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cHeaderHelper.h"
#include "cLicence.h"
#include "cMainMenuScene.h"
#include "cOptions.h"
#include "cOptionsAudio.h"
#include "cOptionsController.h"
#include "cOptionsCredits.h"
#include "cVerticalMenuHelper.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

unsigned int cOptions::m_uiSelectedPos;                                     // 0x00C567E0

namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: its parts triggered on, waiting for them.
	enum
	{
		kPreStep_Open = 0,
		kPreStep_Opening = 1
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: its parts triggered off, waiting for them.
	enum
	{
		kPostStep_Close = 0,
		kPostStep_Closing = 1
	};

	// Guessed: the names. cOptions' steps, in m_updateStep.
	enum
	{
		kStep_Input = 0,
		kStep_ResetDefaults = 0xB,
		kStep_Saving = 0xC
	};

	const unsigned int kRow_ResetDefaults = 3;
}

cOptions::cOptions()
{
	m_leavingBackwards = 0;
}

void cOptions::PreUpdate()
{
	if (m_preUpdateStep == kPreStep_Open)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_Options, OutputRouting_Main);
		if (static_cast<char>(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_inTransition) != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}

		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("MENUSCENE"), Hash("OPTIONS"), Hash("SUBHEADER_OPTIONS"), 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();

		::cVerticalMenuHelper::SetDetails(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu, false, false, 0, 0, static_cast<int>(Hash("MENUSCENE")), 4, m_uiSelectedPos, 0,
			Hash("OPTIONS_CONTROLLER_SELECT_VITA"), 0, 0, 0, Hash("OPTIONS_AUDIO_SELECT"), 0, 0, 0,
			Hash("CREDITSFE"), 0, 0, 0, Hash("SETDEFAULTOPTIONS_SELECT"), 0, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->m_pTouchListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->m_pMouseListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->TriggerOn(true, true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->m_shown = 0;

		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("MENUSCENE"), 0, true, 3, false, "{A}", Hash("SELECT"), "{B}", Hash("BACK"), "{Y}", Hash("LICENCE"), 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_SmallPaneOn, OutputRouting_Main);
		m_preUpdateStep = kPreStep_Opening;
	}

	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->HasVerticalMenuHelperAnimFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->m_shown = 1;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->SetHighlighter(m_uiSelectedPos, true, true, true, false, false);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
		NextState();
	}
}

// the "restore the defaults?" pop-up's close
void Options_ResetDefaultsCallback(void* data, int answer)
{
	::cOptions* const options = static_cast<::cOptions*>(data);
	if (options != 0 && options->m_updateStep == ::cFrontEndScene::kStep_PopUp)
	{
		options->m_updateStep = answer != 0 ? kStep_ResetDefaults : kStep_Input;
	}
}

void cOptions::Update()
{
	if (cLicence::m_bTriggeredLicence)
	{
		return;
	}
	if (m_updateStep == kStep_Input)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->UpdateTouchpad();
		if (m_state != kSceneState_Update)
		{
			return;
		}
		const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
		if ((buttons & ::cFrontEndManager::Button_Accept) != 0)
		{
			PlaySound(kSound_Select, OutputRouting_Main);
			if (m_uiSelectedPos == kRow_ResetDefaults)
			{
				PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kRESETDEFAULTS"), Options_ResetDefaultsCallback, this, -1, 0, 0, -1, 0);
				m_updateStep = ::cFrontEndScene::kStep_PopUp;
			}
			else
			{
				NextState();
			}
		}
		else if ((buttons & ::cFrontEndManager::Button_Down) != 0)
		{
			if (m_uiSelectedPos < 3)
			{
				++m_uiSelectedPos;
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->SetHighlighter(m_uiSelectedPos, false, true, false, false, false);
				PlaySound(kSound_Navigate, OutputRouting_Main);
			}
		}
		else if ((buttons & ::cFrontEndManager::Button_Up) != 0)
		{
			if (m_uiSelectedPos != 0)
			{
				--m_uiSelectedPos;
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->SetHighlighter(m_uiSelectedPos, false, false, false, false, false);
				PlaySound(kSound_Navigate, OutputRouting_Main);
			}
		}
		else if ((buttons & ::cFrontEndManager::Button_Cancel) != 0)
		{
			m_leavingBackwards = 1;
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
	// restoring the defaults: reset the options, save, then leave
	if (m_updateStep == kStep_ResetDefaults)
	{
		g_ASNProfile->InitialiseOptions();
		SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->StartAutoSave();
		m_updateStep = kStep_Saving;
	}
	if (m_updateStep == kStep_Saving && SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->m_state == SeMemoryCardManager::kState_Idle)
	{
		m_leavingBackwards = 1;
		NextState();
	}
}

void cOptions::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->TriggerOff(true, true, true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(m_leavingBackwards);
		m_postUpdateStep = kPostStep_Closing;
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_SmallPaneOff, OutputRouting_Main);
	}

	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->HasVerticalMenuHelperAnimFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
	{
		NextState();
	}
}

void cOptions::ClearData()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
}

// the chosen options page, or back to the main menu
void cOptions::Finish()
{
	if (m_leavingBackwards != 0)
	{
		::cMainMenuScene* const scene = new ::cMainMenuScene();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cMainMenuScene", scene, 3);
		return;
	}
	switch (m_uiSelectedPos)
	{
	case 0:
	{
		::cOptionsController* const scene = new ::cOptionsController();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cOptionsController", scene, 3);
		break;
	}
	case 1:
	{
		::cOptionsAudio* const scene = new ::cOptionsAudio();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cOptionsAudio", scene, 3);
		break;
	}
	case 2:
	{
		::cOptionsCredits* const scene = new ::cOptionsCredits();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cOptionsCredits", scene, 3);
		break;
	}
	}
}

cOptions::~cOptions()
{
}

void cOptions::TouchMenu_Progress()
{
	if (m_state == kSceneState_Update && m_updateStep == kStep_Input)
	{
		// same as pressing "select"
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, ::cFrontEndManager::Button_Accept);
	}
}

void cOptions::TouchMenu_SelectionChanged(unsigned int position)
{
	if (m_state == kSceneState_Update && m_updateStep == kStep_Input && position != m_uiSelectedPos)
	{
		m_uiSelectedPos = position;
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
	}
}

void cOptions::TouchMenu_ValueChanged(unsigned int, unsigned int)
{
	if (m_state == kSceneState_Update && m_updateStep == kStep_Input)
	{
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
	}
}
