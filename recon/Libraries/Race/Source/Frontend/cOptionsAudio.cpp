#include "Libraries/MemoryCard/Common/SeMemoryCardManager.h"
#include "cASNProfile.h"
#include "cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cHeaderHelper.h"
#include "cOptionsAudio.h"
#include "cVerticalMenuHelper.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "Libraries/SumoNet/SumoNet/SoundInputMgr.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "Libraries/SumoPlatform/Common/SumoUser.h"
#include "Libraries/SumoPlatform/Common/SumoUserManager.h"
#include "cLicence.h"
#include "cOptions.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The audio options of the front end. The scene edits copies of the profile's volumes (effects, music,
// voice, crowd, microphone volume, microphone enabled, push to talk) and writes them back on leaving
// unless cancelled.
// Members and the profile's fields are read raw.
// The menu of seven rows (effects, music, voice and crowd volumes, microphone on / off, microphone
// volume, push to talk), its values and the way out.

unsigned int cOptionsAudio::m_uiSelectedPos;                                // 0x00C57810

// the RTPC ids of the volume sliders: effects, announcer, audience, music (the name is a guess)
unsigned int g_RtpcSliders[4] =
{
	SlAudio_Wwise::GetIDFromString("Slider_SFX"),
	SlAudio_Wwise::GetIDFromString("Slider_Announcer"),
	SlAudio_Wwise::GetIDFromString("Slider_Audience"),
	SlAudio_Wwise::GetIDFromString("Slider_Music")
};    // 0x00C578BC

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

	// Guessed: the names. The scene's steps in m_postUpdateStep: its parts triggered off, waiting for them (and saving), waiting for the save.
	enum
	{
		kPostStep_Close = 0,
		kPostStep_Closing = 1,
		kPostStep_Saving = 2
	};

	// the volume behind each slider row (rows 4 and 6 are toggles)
	unsigned int cOptionsAudio::* const kRowValues[] = { &cOptionsAudio::m_effects, &cOptionsAudio::m_music, &cOptionsAudio::m_voice, &cOptionsAudio::m_crowd, 0,
													   &cOptionsAudio::m_microphoneVolume, 0 };
	const unsigned int kMaxVolume = 100;
	const unsigned int kRows = 7;
}

cOptionsAudio::cOptionsAudio()
{
	m_cancelled = 0;
	m_effects = g_ASNProfile->m_sFXVolume;
	m_music = g_ASNProfile->m_musicVolume;
	m_voice = g_ASNProfile->m_announcerVolume;
	m_crowd = g_ASNProfile->m_audienceVolume;
	if (m_effects > kMaxVolume)
	{
		m_effects = kMaxVolume;
	}
	if (m_music > kMaxVolume)
	{
		m_music = kMaxVolume;
	}
	if (m_voice > kMaxVolume)
	{
		m_voice = kMaxVolume;
	}
	if (m_crowd > kMaxVolume)
	{
		m_crowd = kMaxVolume;
	}
	const int microphone = g_ASNProfile->m_microphoneVolume;
	m_microphoneVolume = microphone < static_cast<int>(kMaxVolume) ? static_cast<unsigned int>(microphone) : kMaxVolume;
	m_microphoneOn = g_ASNProfile->m_communication != 0;
	m_pushToTalk = g_ASNProfile->m_pushToTalk != 0;
}

// the menu, header and button bar come on; then the highlight
void cOptionsAudio::PreUpdate()
{
	if (m_preUpdateStep == kPreStep_Open)
	{
		::cVerticalMenuHelper::SetDetails(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu, false, false, 0, 0, Hash("MENUSCENE"), kRows, m_uiSelectedPos,
			0, Hash("OPTIONS_FX_VOL"), 4, m_effects,
			0, Hash("OPTIONS_MUSIC_VOL"), 4, m_music,
			0, Hash("OPTIONS_VOICE_VOL"), 4, m_voice,
			0, Hash("CROWD_VOLUME"), 4, m_crowd,
			0, Hash("MICROPHONE_ENABLED"), 1, m_microphoneOn,
			0, Hash("MICROPHONE_VOLUME"), 4, m_microphoneVolume,
			0, Hash("PUSH_TO_TALK"), 1, m_pushToTalk);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->m_pTouchListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->m_pMouseListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->TriggerOn(true, true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->m_shown = 0;
		::cHeaderHelper* const header = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader;
		const unsigned int subHeader = Hash("SUBHEADER_OPTIONSAUDIO");
		const unsigned int title = Hash("OPTIONS_AUDIO_SELECT");
		header->SetDetails(Hash("MENUSCENE"), title, subHeader, 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		::cButtonBar* const bar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
		const unsigned int licence = Hash("LICENCE");
		const unsigned int cancel = Hash("CANCEL");
		const unsigned int confirm = Hash("CONFIRM");
		bar->SetText(Hash("MENUSCENE"), 0, true, 3, false, "{A}", confirm, "{B}", cancel, "{Y}", licence, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_SmallPaneOn, OutputRouting_Main);
		m_preUpdateStep = kPreStep_Opening;
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->HasVerticalMenuHelperAnimFinished())
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->m_shown = 1;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->SetHighlighter(m_uiSelectedPos, true, true, true, false, false);
		NextState();
	}
}

void cOptionsAudio::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(m_cancelled);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->TriggerOff(true, true, true);
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_SmallPaneOff, OutputRouting_Main);
		m_postUpdateStep = kPostStep_Closing;
	}

	if (m_postUpdateStep == kPostStep_Closing)
	{
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() &&
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->HasVerticalMenuHelperAnimFinished())
		{
			if (m_cancelled == 0)
			{
				g_ASNProfile->m_sFXVolume = m_effects;
				g_ASNProfile->m_musicVolume = m_music;
				g_ASNProfile->m_announcerVolume = m_voice;
				g_ASNProfile->m_audienceVolume = m_crowd;
				g_ASNProfile->m_microphoneVolume = m_microphoneVolume;
				g_ASNProfile->m_communication = m_microphoneOn;
				g_ASNProfile->m_pushToTalk = m_pushToTalk;
				g_ASNProfile->OnSave();
				if (m_cancelled == 0)
				{
					SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->StartAutoSave();
				}
			}
			m_postUpdateStep = kPostStep_Saving;
		}
	}

	// wait for the save
	if (m_postUpdateStep == kPostStep_Saving && SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->m_state == SeMemoryCardManager::kState_Idle)
	{
		NextState();
	}
}

void cOptionsAudio::ClearData()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->Kill();
}

// back to the options
void cOptionsAudio::Finish()
{
	// backed out or not, the options menu comes back
	if (m_cancelled != 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cOptions", new ::cOptions(), 3);
	}
	else
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cOptions", new ::cOptions(), 3);
	}
}

void cOptionsAudio::TouchMenu_Progress()
{
	if (m_state == kSceneState_Update && m_updateStep == kStep_Input)
	{
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
		NextState();
	}
}

void cOptionsAudio::TouchMenu_SelectionChanged(unsigned int position)
{
	if (m_state == kSceneState_Update && m_updateStep == kStep_Input && position != m_uiSelectedPos)
	{
		m_uiSelectedPos = position;
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
	}
}

// a row's new value: the volume's RTPC (and test sound, and the effects' own volume), the
// microphone's volume; the slider follows with a click
void cOptionsAudio::SetOptionValue(unsigned int row, unsigned int value)
{
	unsigned int shown;
	switch (row)
	{
	case 0:
		if (m_effects == value)
		{
			return;
		}
		GameAudioManager::PlayVolumeTestSound(GameAudioManager::kVolumeTest_Effects, m_effects < value);
		m_effects = value;
		SlAudio_Wwise::SetRTPCValue(g_RtpcSliders[0], static_cast<float>(value), 0xFFFFFFFF);
		SetSoundEffectsVolume(static_cast<float>(m_effects) / 100.0f);
		shown = m_effects;
		break;
	case 1:
		if (m_music == value)
		{
			return;
		}
		m_music = value;
		SlAudio_Wwise::SetRTPCValue(g_RtpcSliders[3], static_cast<float>(value), 0xFFFFFFFF);
		shown = m_music;
		break;
	case 2:
		if (m_voice == value)
		{
			return;
		}
		GameAudioManager::PlayVolumeTestSound(GameAudioManager::kVolumeTest_Voice, m_voice < value);
		m_voice = value;
		SlAudio_Wwise::SetRTPCValue(g_RtpcSliders[1], static_cast<float>(value), 0xFFFFFFFF);
		shown = m_voice;
		break;
	case 3:
		if (m_crowd == value)
		{
			return;
		}
		GameAudioManager::PlayVolumeTestSound(GameAudioManager::kVolumeTest_Crowd, m_crowd < value);
		m_crowd = value;
		SlAudio_Wwise::SetRTPCValue(g_RtpcSliders[2], static_cast<float>(value), 0xFFFFFFFF);
		shown = m_crowd;
		break;
	case 5:
		if (m_microphoneVolume == value)
		{
			return;
		}
		m_microphoneVolume = value;
		SoundInputMgr::Instance()->SetVolume(static_cast<float>(m_microphoneVolume));
		shown = m_microphoneVolume;
		break;
	default:
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->MoveSlider(m_uiSelectedPos, shown);
	::cFrontEndScene::StopSound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
	::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
}

// confirm; cancel (the profile's settings put back); up / down; the licence; left / right
// change the selected row (the two switches: left on, right off)
void cOptionsAudio::Update()
{
	if (cLicence::m_bTriggeredLicence)
	{
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->UpdateTouchpad();
	if (m_state != kSceneState_Update)
	{
		return;
	}
	const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
	if ((buttons & ::cFrontEndManager::Button_Accept) != 0)
	{
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
		NextState();
		return;
	}
	if ((buttons & ::cFrontEndManager::Button_Cancel) != 0)
	{
		m_cancelled = 1;
		SlAudio_Wwise::SetRTPCValue(g_RtpcSliders[0], static_cast<float>(g_ASNProfile->m_sFXVolume), 0xFFFFFFFF);
		SlAudio_Wwise::SetRTPCValue(g_RtpcSliders[3], static_cast<float>(g_ASNProfile->m_musicVolume), 0xFFFFFFFF);
		SlAudio_Wwise::SetRTPCValue(g_RtpcSliders[1], static_cast<float>(g_ASNProfile->m_announcerVolume), 0xFFFFFFFF);
		SlAudio_Wwise::SetRTPCValue(g_RtpcSliders[2], static_cast<float>(g_ASNProfile->m_audienceVolume), 0xFFFFFFFF);
		SoundInputMgr* const microphone = SoundInputMgr::Instance();
		microphone->SetVolume(static_cast<float>(static_cast<unsigned int>(g_ASNProfile->m_microphoneVolume)));
		// the profile is read before the platform fetch (0x008DF367)
		const ::cASNProfile* const profile = g_ASNProfile;
		SumoPlatform::GetInstance()->m_userManager.GetMasterUser()->SetAllowedCommunication(profile->m_communication);
		SetSoundEffectsVolume(static_cast<float>(g_ASNProfile->m_sFXVolume) / 100.0f);
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Back, OutputRouting_Main);
		NextState();
		return;
	}
	if ((buttons & ::cFrontEndManager::Button_Down) != 0)
	{
		if (m_uiSelectedPos < kRows - 1)
		{
			m_uiSelectedPos += 1;
			::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->SetHighlighter(m_uiSelectedPos, false, true, false, false, false);
		}
		return;
	}
	if ((buttons & ::cFrontEndManager::Button_Up) != 0)
	{
		if (m_uiSelectedPos != 0)
		{
			m_uiSelectedPos -= 1;
			::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->SetHighlighter(m_uiSelectedPos, false, false, false, false, false);
		}
		return;
	}
	if ((buttons & ::cFrontEndManager::Button_Y) != 0)
	{
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
		::cLicence::SetLicenceType(false, 0);
		::cLicence* const licence = new (kMemAlloc) ::cLicence();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", licence, 0x37);
		return;
	}
	if ((buttons & ::cFrontEndManager::Button_Left) != 0)
	{
		switch (m_uiSelectedPos)
		{
		case 0:
			if (m_effects != 0)
			{
				SetOptionValue(m_uiSelectedPos, m_effects - 1);
			}
			return;
		case 1:
			if (m_music != 0)
			{
				SetOptionValue(m_uiSelectedPos, m_music - 1);
			}
			return;
		case 2:
			if (m_voice != 0)
			{
				SetOptionValue(m_uiSelectedPos, m_voice - 1);
			}
			return;
		case 3:
			if (m_crowd != 0)
			{
				SetOptionValue(m_uiSelectedPos, m_crowd - 1);
			}
			return;
		case 5:
			if (m_microphoneVolume != 0)
			{
				SetOptionValue(m_uiSelectedPos, m_microphoneVolume - 1);
			}
			return;
		case 4:
			m_microphoneOn = 1;
			SumoPlatform::GetInstance()->m_userManager.GetMasterUser()->SetAllowedCommunication(1);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->MoveToggle(m_uiSelectedPos, 1);
			return;
		case 6:
			m_pushToTalk = 1;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->MoveToggle(m_uiSelectedPos, 1);
			return;
		}
		return;
	}
	if ((buttons & ::cFrontEndManager::Button_Right) != 0)
	{
		switch (m_uiSelectedPos)
		{
		case 0:
			if (m_effects < kMaxVolume)
			{
				SetOptionValue(m_uiSelectedPos, m_effects + 1);
			}
			return;
		case 1:
			if (m_music < kMaxVolume)
			{
				SetOptionValue(m_uiSelectedPos, m_music + 1);
			}
			return;
		case 2:
			if (m_voice < kMaxVolume)
			{
				SetOptionValue(m_uiSelectedPos, m_voice + 1);
			}
			return;
		case 3:
			if (m_crowd < kMaxVolume)
			{
				SetOptionValue(m_uiSelectedPos, m_crowd + 1);
			}
			return;
		case 5:
			if (m_microphoneVolume < kMaxVolume)
			{
				SetOptionValue(m_uiSelectedPos, m_microphoneVolume + 1);
			}
			return;
		case 4:
			m_microphoneOn = 0;
			SumoPlatform::GetInstance()->m_userManager.GetMasterUser()->SetAllowedCommunication(0);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->MoveToggle(m_uiSelectedPos, 0);
			return;
		case 6:
			m_pushToTalk = 0;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->MoveToggle(m_uiSelectedPos, 0);
			return;
		}
	}
}

void cOptionsAudio::TouchMenu_ValueChanged(unsigned int row, unsigned int value)
{
	if (m_state == kSceneState_Update && m_updateStep == kStep_Input)
	{
		SetOptionValue(row, value);
	}
}

cOptionsAudio::~cOptionsAudio()
{
}
