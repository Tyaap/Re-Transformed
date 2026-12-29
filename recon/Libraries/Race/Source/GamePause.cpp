#include "WTEventInfo.h"
#include "GamePause.h"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "ToolSceneManager.h"
#include "PauseHandler.h"
#include "PauseMenu.h"
#include "PauseMenuPopupCallback.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SlInput/Common/SlGamepad.h"
#include "World.h"
#include "Libraries/Race/Source/Frontend/cFrontEndScene.h"
#include "Libraries/Race/Source/RacingGame/HudMsgParam.h"
#include "GenHashTable_GameHashes.h"
#include "GenHashTable_TextHashes.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/Frontend/cVerticalMenuHelper.h"
#include "PartyManager.h"
#include "Racer.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "AudioDebugMenu.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "GameManager.h"
#include "UserManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeTickRate.h"
#include "SlInput/Common/SlKeyboardRecord.h"
#include "Libraries/Race/Source/SartTestHooks.h"
#include <chrono>
#include "Libraries/MemoryCard/Common/SeMemoryCardManager.h"
#include "Libraries/Race/Source/Frontend/cASNProfile.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "Libraries/Race/Source/Frontend/WTBaseNodeInfo.h"
#include "GrandPrixTournament.h"
#include "Libraries/Race/Source/Frontend/cButtonBar.h"
#include "GameDatabase.h"
#include "Libraries/Race/Source/Frontend/cProgressUnlockHelpers.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Race/Source/Frontend/cGrandPrixSelect.h"
#include "GameConfig.h"
#include "CarRaceStats.h"
#include "ErrorHandlingManager.h"
#include "SlInput/Common/SlInput.h"
#include "SecondaryScreenManager.h"
#include "StateMachine.h"
#include "Libraries/Race/Source/Frontend/cHeaderHelper.h"
#include "HUDManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandlerObject.h"
#include "Libraries/Race/Source/Frontend/cTouchAreaList.h"
#include "Libraries/Race/Source/Frontend/cTouchMenuHelper.h"
#include "Libraries/Race/Source/Frontend/cMouseMenuHelper.h"
#include "MotionFXRumble.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "Libraries/SumoNet/SumoNet/SoundInputMgr.h"
#include "User.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "Libraries/SumoPlatform/Common/SumoUser.h"
#include "SlInput/Common/SlInputDevices.h"
#include "HUDInstance.h"
#include "ControlScheme.h"
#include "SlInput/Common/SlInputDevice.h"
#include "SlInput/Common/SlGamepadTouchTilt_Platform.h"
#include "CSizedStringGen.inl"
#include "PauseMenuCallback.h"
#include "GameModeInformation.h"
#include "NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/UIDataFunctions.h"
#include "SceneHelper.h"
#include "SlCore/Common/SlDebug.h"
#include "GenHashTable_ServiceHashes.h"
#include "SlInput/PcDx9/SlInput_Platform.h"
#include "RaceNetworkManager.h"
#include "VehicleAudioTweaks.h"
#include <stdio.h>
#include <string.h>
#include <float.h>

extern int (*g_SlKeyboard_Platform_testHeldKey)();  // SlKeyboard_Platform.cpp: a test run's held key
namespace
{
	// SART_PAUSETEST (SartTestHooks.h): a key held 40 ms every 2.5 s from 6 s into racing, at a random time within a
	// 60 Hz tick: in turn the racer pad's Start (Escape), pausing, and the menu pad's Start (Space), resuming
	struct PauseTestState
	{
		__int64 m_next;       // the next press (microseconds; 0: not started)
		__int64 m_press;      // the latest press
		__int64 m_release;    // its release (0: none held)
		unsigned int m_presses;
		int m_paused;         // a pause started and has not ended
		int m_timed;          // the latest press's pause was timed
		unsigned int m_random;
	};
	PauseTestState g_PauseHandler_test = { 0, 0, 0, 0, 0, 1, 12345u };

	__int64 PauseHandler_TestNow()
	{
		return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
	}

	int PauseHandler_TestKey()
	{
		PauseTestState& test = g_PauseHandler_test;
		const __int64 now = PauseHandler_TestNow();
		if (test.m_release != 0 && now >= test.m_release)
		{
			test.m_release = 0;
			test.m_next = now + 2500000;
		}
		if (test.m_release == 0 && now >= test.m_next)
		{
			test.m_random = test.m_random * 1103515245u + 12345u;
			test.m_press = now + static_cast<__int64>(static_cast<double>((test.m_random >> 8) & 0xFFFF) / 65536.0 * 1000000.0 / 60.0);
			test.m_release = test.m_press + 40000;
			test.m_timed = 0;
			++test.m_presses;
			++SeTickRate::g_statPausePresses;
		}
		return test.m_release != 0 && now >= test.m_press ? ((test.m_presses & 1) != 0 ? kSlKey_Escape : kSlKey_Space) : -1;
	}

	// at the pause handler's update: the key, once racing
	void PauseHandler_PauseTest()
	{
		if (g_PauseHandler_test.m_next == 0 && SartTestHooks::PauseTest() && RaceHandler::m_eRaceSituation == eRaceSituation_Racing)
		{
			g_PauseHandler_test.m_next = PauseHandler_TestNow() + 6000000;
			g_SlKeyboard_Platform_testHeldKey = &PauseHandler_TestKey;
		}
	}

	void PauseHandler_PauseTestStarted()
	{
		PauseTestState& test = g_PauseHandler_test;
		if (test.m_next == 0)
		{
			return;
		}
		if (test.m_paused != 0)
		{
			++SeTickRate::g_statPauseDouble;
		}
		test.m_paused = 1;
		++SeTickRate::g_statPauseStarts;
		if (!SeTickRate::IsBaseTick())
		{
			++SeTickRate::g_statPauseFastStarts;
		}
		if (test.m_timed == 0)
		{
			test.m_timed = 1;
			const float ms = static_cast<float>(static_cast<double>(PauseHandler_TestNow() - test.m_press) / 1000.0);
			SeTickRate::g_statPauseLatency += ms;
			if (SeTickRate::g_statPauseLatencyMax < ms)
			{
				SeTickRate::g_statPauseLatencyMax = ms;
			}
		}
	}

	void PauseHandler_PauseTestEnded()
	{
		if (g_PauseHandler_test.m_next != 0 && g_PauseHandler_test.m_paused != 0)
		{
			g_PauseHandler_test.m_paused = 0;
			++SeTickRate::g_statPauseEnds;
		}
	}
}

namespace
{
	// the output of the pause music / sounds (no controller)
	// Guessed: the names.
	enum
	{
		kSndCat_PauseMusic = 19,
		kSndCat_PauseSound = 20
	};

	const unsigned int kNumFinishPositions = 10;

	const unsigned int kOption_SoundEffects = DESC_Text_Sound_Effects;
	const unsigned int kDefaultBrightness = 75;
	const unsigned int kDefaultVolume = 75;

	const unsigned int kOptionHash_TiltCalibration = HASH_CONFIGURE_TILT;

	// m_tiltChoice: the tilt calibration choices (the touch areas): the TILT_CALIBRATION OPTION_SET_LEFT,
	// OPTION_CANCEL and OPTION_SET_RIGHT objects. Guessed: the names.
	enum
	{
		kTilt_SetLeft = 0,
		kTilt_Cancel = 1,
		kTilt_SetRight = 2
	};

	const int kMaxOptions = 10;
}

// the one audio debug menu the pause handler opens (constructed at start-up, destroyed at exit)
AudioDebugMenu g_AudioDebugMenu;  // 0x00BD6C80

// Pausing, the controller screen and the difficulty panel

int g_UsePadSlots;  // 0x00BC7B6C

// Building the menus: the rows, the handler's nine menus and their texts

PauseMenu::PauseMenu()
	: m_initCallback(0), m_exitCallback(0), m_numOptions(0), m_selected(0), m_firstTouchObject(0), m_saveOnRelease(0),
	m_primaryGoesBack(0), m_hibernating(0), m_canUnpause(0), m_goingBack(0), m_pMenuHelper(0), m_pHandler(0),
	m_pParentMenu(0), m_repeatDelay(0.0f), m_repeatTime(0.0f), m_repeatLimit(0.0f), m_isSubMenu(0)
{
	for (int i = 0; i < kMaxOptions + 1; ++i)
	{
		PauseMenuOption& option = m_options[i];
		option.m_callback = 0;
		option.m_hash = Hash("DUMMY");
		option.m_pSubMenu = 0;  // and the value it shares its place with
		option.m_type = PauseMenuOptionType_Action;
		option.m_visible = 1;
		option.m_row = i;
		option.m_needsConfirm = 0;
		option.m_confirmText = Hash("(none)");
		option.m_text = 0;
		option.m_pChoiceTexts = 0;
		option.m_numChoices = 0;
	}
	m_tiltCalibrating = 0;
	m_tiltPressed = 0;
	m_tiltChoice = kTilt_SetLeft;
	m_pMenuHelper = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu;
	m_repeatLimit = 0.1f;
	m_repeatDelay = 0.1f;
	m_repeatTime = 0.0f;
}

// the visible option with the hash takes the value, and its row shows it
void PauseMenu::ChangeOptionValue(unsigned int hash, unsigned int value)
{
	for (unsigned int i = 0; i < m_numOptions; ++i)
	{
		if (m_options[i].m_hash != hash || m_options[i].m_visible == 0)
		{
			continue;
		}
		const unsigned int row = m_options[i].m_row;
		m_options[i].m_value = value;
		switch (m_options[i].m_type)
		{
		case PauseMenuOptionType_Toggle:
		case PauseMenuOptionType_OnOff:
			m_pMenuHelper->MoveToggle(row - m_firstTouchObject + 9, value);
			return;
		case PauseMenuOptionType_Three:
			m_pMenuHelper->SetThreeOptionValue(row - m_firstTouchObject + 9, value & 0xFFFF, false);
			return;
		case PauseMenuOptionType_Slider:
			m_pMenuHelper->MoveSlider(row - m_firstTouchObject + 9, value);
			return;
		}
		return;
	}
}

// a row that opens a sub menu
void PauseMenu::AddOption(unsigned int hash, PauseMenu* subMenu, unsigned int text)
{
	if (m_numOptions < kMaxOptions)
	{
		m_options[m_numOptions].m_callback = 0;
		m_options[m_numOptions].m_type = PauseMenuOptionType_SubMenu;
		m_options[m_numOptions].m_pSubMenu = subMenu;
		m_options[m_numOptions].m_needsConfirm = 0;
		m_options[m_numOptions].m_confirmText = Hash("(none)");
		m_options[m_numOptions].m_text = text;
		m_options[m_numOptions].m_hash = hash;
		++m_numOptions;
	}
}

// a row whose callback runs on the handler with the row's value
void PauseMenu::AddOption(PauseMenuCallback callback, unsigned int hash, unsigned int value, PauseMenuOptionType type, unsigned int text)
{
	if (m_numOptions < kMaxOptions)
	{
		m_options[m_numOptions].m_callback = callback;
		m_options[m_numOptions].m_value = value;
		m_options[m_numOptions].m_type = type;
		m_options[m_numOptions].m_needsConfirm = 0;
		m_options[m_numOptions].m_confirmText = Hash("(none)");
		m_options[m_numOptions].m_text = text;
		m_options[m_numOptions].m_hash = hash;
		++m_numOptions;
	}
}

int PauseMenu::GetType(unsigned int option) const
{
	if (option == 0xFFFFFFFF)
	{
		option = m_selected;
	}
	if (option >= m_numOptions)
	{
		return static_cast<int>(Hash("DUMMY"));
	}
	return m_options[option].m_type;
}

PauseMenu* PauseMenu::GetSubMenu(unsigned int option) const
{
	if (option == 0xFFFFFFFF)
	{
		option = m_selected;
	}
	if (option < m_numOptions && GetType(option) == PauseMenuOptionType_SubMenu)
	{
		return m_options[option].m_pSubMenu;
	}
	return 0;
}

const PauseMenuOption* PauseMenu::GetOption(unsigned int option) const
{
	if (option == 0xFFFFFFFF)
	{
		option = m_selected;
	}
	if (option >= m_numOptions)
	{
		return &m_options[kMaxOptions];
	}
	return &m_options[option];
}

// the option with this hash (the dummy record when there is none)
const PauseMenuOption* PauseMenu::GetOptionFromHash(unsigned int hash) const
{
	for (unsigned int i = 0; i < m_numOptions; ++i)
	{
		if (GetTextHash(i) == hash)
		{
			return GetOption(i);
		}
	}
	return &m_options[kMaxOptions];
}

// while the tilt calibration pop-up is up: once its choice animation has played the scene goes
// (or, before a choice, the touch helper runs); true while the pop-up holds the menu
bool PauseMenu::UpdateTiltCalibration()
{
	if (m_tiltCalibrating == 1)
	{
		if (m_tiltPressed == 1)
		{
			const char* object;
			if (m_tiltChoice == kTilt_SetLeft)
			{
				object = "TILT_CALIBRATION\\OPTION_SET_LEFT";
			}
			else if (m_tiltChoice == kTilt_Cancel)
			{
				object = "TILT_CALIBRATION\\OPTION_CANCEL";
			}
			else if (m_tiltChoice == kTilt_SetRight)
			{
				object = "TILT_CALIBRATION\\OPTION_SET_RIGHT";
			}
			else
			{
				return false;
			}
			if (EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsObjectAnimFinished(Hash(object)) != 0)
			{
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->KillScene(Hash("TILT_CALIBRATION"));
				m_tiltCalibrating = 0;
				m_tiltPressed = 0;
			}
		}
		else
		{
			if (EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsObjectAnimFinished(Hash("TILT_CALIBRATION\\POP_UP_TILT_CALIBRATION")) != 0)
			{
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
			}
			return true;
		}
	}
	return false;
}

void PauseMenu::CallExit(unsigned int option)
{
	const PauseMenuHook exit = m_exitCallback;
	if (exit != 0)
	{
		(m_pHandler->*exit)(this, option);
	}
}

void PauseMenu::HideOption(unsigned int hash)
{
	for (unsigned int i = 0; i < m_numOptions; ++i)
	{
		if (m_options[i].m_hash == hash)
		{
			m_options[i].m_visible = 0;
			return;
		}
	}
}

void PauseMenu::Hibernate()
{
	if (m_hibernating == 0)
	{
		m_pMenuHelper->TriggerOff(true, false, false);
		m_state = PauseMenuState_Opening;
		m_hibernating = 1;
	}
}

// a touch "progress" press: the pausing racer's pad presses accept
void PauseMenu::TouchMenu_Progress()
{
	if (m_state != PauseMenuState_Open)
	{
		return;
	}
	unsigned int pad = 0;
	for (unsigned int i = 0;;)
	{
		Racer* const racer = RaceHandler::GetCar(m_pHandler->m_racer);
		const int control = racer->m_control;
		pad = i;
		if (static_cast<int>(PartyManager::GetPadIndexByCount(i)) == control)
		{
			break;
		}
		++i;
		pad = 0;
		if (i >= 4)
		{
			break;
		}
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(pad, cFrontEndManager::Button_Accept);
	cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
}

void PauseMenu::SetHelperText(unsigned int option)
{
	const int canUnpause = m_canUnpause;
	const PauseMenuOption* const entry = GetOption(option);
	unsigned int accept;
	unsigned int back;
	switch (entry->m_type)
	{
	case PauseMenuOptionType_Toggle:
		accept = Hash("ACCEPT");
		back = Hash("CANCEL");
		break;
	case PauseMenuOptionType_OnOff:
		accept = Hash("ACCEPT");
		back = Hash("CANCEL");
		break;
	case PauseMenuOptionType_Three:
		accept = Hash("ACCEPT");
		back = Hash("CANCEL");
		break;
	case PauseMenuOptionType_Slider:
		accept = Hash("ACCEPT");
		back = Hash("CANCEL");
		break;
	case PauseMenuOptionType_SubMenu:
		accept = Hash("SELECT");
		back = Hash("BACK");
		break;
	default:
		if (GetOption(option)->m_callback == 0 && GetOption(option)->m_pSubMenu == 0)
		{
			accept = 0;
		}
		else
		{
			accept = Hash("SELECT");
		}
		back = m_pParentMenu != 0 ? Hash("BACK") : 0;
		break;
	}
	if (m_pParentMenu != 0)
	{
		if (accept != 0)
		{
			if (canUnpause != 0)
			{
				cButtonBar* const buttonBar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
				buttonBar->SetText(Hash("HEADER"), GetOption(option)->m_text, false, 3, false, "{A}", accept, "{B}", back, "{G}",
					Hash("UNPAUSE"), 0);
			}
			else
			{
				cButtonBar* const buttonBar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
				buttonBar->SetText(Hash("HEADER"), GetOption(option)->m_text, false, 2, false, "{A}", accept, "{B}", back, 0);
			}
		}
		else if (canUnpause != 0)
		{
			cButtonBar* const buttonBar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
			buttonBar->SetText(Hash("HEADER"), GetOption(option)->m_text, false, 2, false, "{B}", back, "{G}", Hash("UNPAUSE"), 0);
		}
		else
		{
			cButtonBar* const buttonBar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
			buttonBar->SetText(Hash("HEADER"), GetOption(option)->m_text, false, 1, false, "{B}", back, 0);
		}
	}
	else if (accept != 0)
	{
		if (canUnpause != 0)
		{
			cButtonBar* const buttonBar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
			buttonBar->SetText(Hash("HEADER"), GetOption(option)->m_text, false, 2, false, "{A}", accept, "{G}", Hash("UNPAUSE"), 0);
		}
		else
		{
			cButtonBar* const buttonBar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
			buttonBar->SetText(Hash("HEADER"), GetOption(option)->m_text, false, 1, false, "{A}", accept, 0);
		}
	}
	else if (canUnpause != 0)
	{
		cButtonBar* const buttonBar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
		buttonBar->SetText(Hash("HEADER"), GetOption(option)->m_text, false, 1, false, "{G}", Hash("UNPAUSE"), 0);
	}
	else
	{
		cButtonBar* const buttonBar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
		buttonBar->SetText(Hash("HEADER"), GetOption(option)->m_text, false, 0, false, 0);
	}
	if (m_primaryGoesBack != 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->m_extraButton = cFrontEndManager::Button_Accept;
	}
	else
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->m_extraButton = cFrontEndManager::Button_Cancel;
	}
}

// the difficulty panel: releasing the highlighted (pressed) difficulty accepts it
void PauseMenu::TouchMenu_AreaReleased(unsigned int area)
{
	if (m_state != PauseMenuState_Open)
	{
		return;
	}
	PauseHandler* const handler = m_pHandler;
	if (area == handler->m_difficulty && handler->m_difficultyPressed == 1)
	{
		handler->m_difficultyPressed = 0;
		if ((g_ASNProfile != 0 && static_cast<unsigned char>(g_ASNProfile->m_allStarClass) != 0) || area != 3)  // not in the original: the test of the profile
		{
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, cFrontEndManager::Button_Accept);
		}
	}
}

void PauseHandler::Render()
{
	if (GameManager::ms_pSE_RTTI_SINGLETON->m_audioDebug != 0 && g_AudioDebugMenu.m_request == AudioDebugMenu::kRequest_Open)
	{
		g_AudioDebugMenu.RenderMenu();
	}
}

bool PauseHandler::IsPaused()
{
	if (m_forced != 0)
	{
		return false;
	}
	return m_pActiveMenu != 0 || g_AudioDebugMenu.m_request == AudioDebugMenu::kRequest_Open;
}

void PauseHandler::AudioStartPause()
{
	if (m_audioPaused == 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(cFrontEndManager::FE_Music_Pause,
			RaceHandler::m_pWorld->m_pAudioManager->GetAudioOutputRoutingIndexFromControllerTypeAndSoundCat(EControlType_None,
			kSndCat_PauseMusic));
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_Pause,
			RaceHandler::m_pWorld->m_pAudioManager->GetAudioOutputRoutingIndexFromControllerTypeAndSoundCat(EControlType_None,
			kSndCat_PauseSound));
		RaceHandler::m_pWorld->m_pAudioManager->SetMixingState(AudioState_Paused);
		m_audioPaused = 1;
	}
}

void PauseHandler::AudioEndPause()
{
	if (m_audioPaused != 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(cFrontEndManager::FE_Music_None,
			RaceHandler::m_pWorld->m_pAudioManager->GetAudioOutputRoutingIndexFromControllerTypeAndSoundCat(EControlType_None,
			kSndCat_PauseMusic));
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_Unpause,
			RaceHandler::m_pWorld->m_pAudioManager->GetAudioOutputRoutingIndexFromControllerTypeAndSoundCat(EControlType_None,
			kSndCat_PauseSound));
		RaceHandler::m_pWorld->m_pAudioManager->SetMixingState(AudioState_Normal_DEFAULT);
		m_audioPaused = 0;
	}
}

// INVERT_Y (shown the other way round: on = not inverted)
void PauseHandler::ChangeInverseYValue(void* value)
{
	const bool on = *static_cast<int*>(value) != 0;
	Racer* const car = RaceHandler::GetCar(m_racer);
	::User* const user = car != 0 ? car->m_pUser : 0;
	if (user != 0)
	{
		user->m_controlOptions.m_invertFlight = !on;
	}
}

// RUMBLE: the option, the racer's motion rumble service, and a test rumble when turned on
void PauseHandler::ChangeRumbleValue(void* value)
{
	const bool on = *static_cast<int*>(value) != 0;
	Racer* const car = RaceHandler::GetCar(m_racer);
	if (car != 0 && car->m_pUser != 0)
	{
		car->m_pUser->m_controlOptions.m_rumble = on;
		MotionFXRumble* const rumble = static_cast<MotionFXRumble*>(car->m_services.GetService(ServiceHash_MOTIONFX_RUMBLE));
		if (rumble != 0)
		{
			rumble->SetEnabled(on);
			if (on)
			{
				car->PostRumbleEvent(kStop_Rumble_Level_2_FallOff, 0);
			}
		}
	}
}

// INVERT_STUNTS (shown the other way round)
void PauseHandler::ChangeStuntInverse(void* value)
{
	const bool on = *static_cast<int*>(value) != 0;
	Racer* const car = RaceHandler::GetCar(m_racer);
	::User* const user = car != 0 ? car->m_pUser : 0;
	if (user != 0)
	{
		user->m_controlOptions.m_invertStunts = !on;
	}
}

// FLIGHT_ASSIST
void PauseHandler::ChangeFlightAssist(void* value)
{
	const bool on = *static_cast<int*>(value) != 0;
	Racer* const car = RaceHandler::GetCar(m_racer);
	::User* const user = car != 0 ? car->m_pUser : 0;
	if (user != 0)
	{
		user->m_controlOptions.m_flightAssist = on;
	}
}

// the controller screen's pointer set for the racer's control (pad, tilt or touch) and its
// default or advanced configuration
void PauseHandler::ShowControllerConfig(Racer* racer)
{
	unsigned int pointers = Hash("CONTROLLER_OPTIONS\\POINTERS_360");
	::User* const user = racer->m_pUser;
	if (user != 0)
	{
		const int control = user->m_controlOptions.GetActiveAltControl();
		if (control == UserControlOptions::kAltControl_Touch)
		{
			pointers = Hash("CONTROLLER_OPTIONS\\POINTERS_TOUCH");
		}
		else if (control == UserControlOptions::kAltControl_Tilt)
		{
			pointers = Hash("CONTROLLER_OPTIONS\\POINTERS_TILT");
		}
	}
	const char* config;
	if (user != 0 && user->m_controlOptions.m_advanced != 0)  // not in the original: the test of the user
	{
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(pointers, Hash("ADVANCED_CONFIG"), Hash("ADVANCED_CONFIG"), PLAYBACK_LINEAR, true);
		config = "ADVANCED_CONFIG";
	}
	else
	{
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(pointers, Hash("DEFAULT_CONFIG"), Hash("DEFAULT_CONFIG"), PLAYBACK_LINEAR, true);
		config = "DEFAULT_CONFIG";
	}
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ChangeTextObjectString(Hash("CONTROLLER_OPTIONS\\TITLE_ADV"), Hash(config));
}

// the on-screen buttons' position (high, middle, low) and the matching pointer picture
void PauseHandler::ChangeButtonPosition(void* value)
{
	Racer* const car = RaceHandler::GetCar(m_racer);
	::User* const user = car != 0 ? car->m_pUser : 0;
	if (user == 0)
	{
		return;
	}
	switch (*static_cast<int*>(value))
	{
	case UserControlOptions::kButtonPosition_High:
		user->m_controlOptions.m_buttonPosition = UserControlOptions::kButtonPosition_High;
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hash("CONTROLLER_OPTIONS\\POINTERS_POS_TILT"),
			Hash("HIGH"), Hash("HIGH"), PLAYBACK_LINEAR, false);
		break;
	case UserControlOptions::kButtonPosition_Middle:
		user->m_controlOptions.m_buttonPosition = UserControlOptions::kButtonPosition_Middle;
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hash("CONTROLLER_OPTIONS\\POINTERS_POS_TILT"),
			Hash("MIDDLE"), Hash("MIDDLE"), PLAYBACK_LINEAR, false);
		break;
	case UserControlOptions::kButtonPosition_Low:
		user->m_controlOptions.m_buttonPosition = UserControlOptions::kButtonPosition_Low;
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hash("CONTROLLER_OPTIONS\\POINTERS_POS_TILT"),
			Hash("LOW_"), Hash("LOW_"), PLAYBACK_LINEAR, false);
		break;
	}
}

// PILOT_AID (0 .. 2)
void PauseHandler::ChangePilotAid(void* value)
{
	Racer* const car = RaceHandler::GetCar(m_racer);
	::User* const user = car != 0 ? car->m_pUser : 0;
	if (user == 0)
	{
		return;
	}
	switch (*static_cast<int*>(value))
	{
	case 0:
		user->m_controlOptions.m_pilotAid = 0;
		break;
	case 1:
		user->m_controlOptions.m_pilotAid = 1;
		break;
	case 2:
		user->m_controlOptions.m_pilotAid = 2;
		break;
	}
}

// the volume sliders: the new value, a test sound (louder or quieter) and the slider's RTPC
void PauseHandler::ChangeSoundEffectVolume(void* value)
{
	const unsigned int volume = *static_cast<unsigned int*>(value);
	bool louder = false;
	if (volume > m_soundEffectVolume)
	{
		louder = true;
	}
	m_soundEffectVolume = volume;
	GameAudioManager::PlayVolumeTestSound(GameAudioManager::kVolumeTest_Effects, louder);
	const float level = static_cast<float>(volume);
	SlAudio_Wwise::SetRTPCValue(SlAudio_Wwise::GetIDFromString("Slider_SFX"), level, 0xFFFFFFFF);
	SetSoundEffectsVolume(level / 100.0f);
}

void PauseHandler::ChangeMusicVolume(void* value)
{
	const unsigned int volume = *static_cast<unsigned int*>(value);
	bool louder = false;
	if (volume > m_musicVolume)
	{
		louder = true;
	}
	m_musicVolume = volume;
	GameAudioManager::PlayVolumeTestSound(GameAudioManager::kVolumeTest_Music, louder);
	SlAudio_Wwise::SetRTPCValue(SlAudio_Wwise::GetIDFromString("Slider_Music"), static_cast<float>(volume), 0xFFFFFFFF);
}

void PauseHandler::ChangeVoiceVolume(void* value)
{
	const unsigned int volume = *static_cast<unsigned int*>(value);
	bool louder = false;
	if (volume > m_voiceVolume)
	{
		louder = true;
	}
	m_voiceVolume = volume;
	GameAudioManager::PlayVolumeTestSound(GameAudioManager::kVolumeTest_Voice, louder);
	SlAudio_Wwise::SetRTPCValue(SlAudio_Wwise::GetIDFromString("Slider_Announcer"), static_cast<float>(volume), 0xFFFFFFFF);
}

void PauseHandler::ChangeCrowdVolume(void* value)
{
	const unsigned int volume = *static_cast<unsigned int*>(value);
	bool louder = false;
	if (volume > m_crowdVolume)
	{
		louder = true;
	}
	m_crowdVolume = volume;
	GameAudioManager::PlayVolumeTestSound(GameAudioManager::kVolumeTest_Crowd, louder);
	SlAudio_Wwise::SetRTPCValue(SlAudio_Wwise::GetIDFromString("Slider_Audience"), static_cast<float>(volume), 0xFFFFFFFF);
}

void PauseHandler::ChangeMicrophoneVolume(void* value)
{
	const unsigned int volume = *static_cast<unsigned int*>(value);
	SoundInputMgr::Instance()->SetVolume(static_cast<float>(volume));
}

void PauseHandler::ChangePushToTalk(void* value)
{
	m_pushToTalk = *static_cast<unsigned int*>(value);
}

// BRIGHTNESS: a click and the profile's brightness
void PauseHandler::ChangeGamma(void* value)
{
	const unsigned int brightness = *static_cast<unsigned int*>(value);
	if (g_ASNProfile != 0)
	{
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_NavTicker, OutputRouting_Main);
		g_ASNProfile->SetBrightness(brightness, false);
	}
}

// opening the audio settings: without communication allowed the microphone rows go (stage 0);
// else the rows show the communication setting, the microphone volume, push to talk and the
// profile's volumes (75 each without a profile), which the sliders' callbacks start from
void PauseHandler::OnAudioOptionInit(PauseMenu* menu, unsigned int stage)
{
	const int communication = SumoPlatform::GetInstance()->m_userManager.GetMasterUser()->IsAllowedCommunication();
	if (stage == 0)
	{
		if (communication == 0)
		{
			menu->HideOption(HASH_MICROPHONE_VOLUME);
			menu->HideOption(HASH_PUSH_TO_TALK);
		}
		return;
	}
	if (RaceHandler::GetCar(m_racer) == 0)
	{
		return;
	}
	menu->ChangeOptionValue(HASH_MICROPHONE_ENABLED, communication);
	menu->ChangeOptionValue(HASH_MICROPHONE_VOLUME, static_cast<unsigned int>(SoundInputMgr::Instance()->GetVolume()));
	if (g_ASNProfile != 0)  // not in the original: the test of the profile
	{
		m_pushToTalk = g_ASNProfile->m_pushToTalk;
	}
	menu->ChangeOptionValue(HASH_PUSH_TO_TALK, m_pushToTalk);
	if (g_ASNProfile != 0)
	{
		menu->ChangeOptionValue(kOption_SoundEffects, g_ASNProfile->m_sFXVolume);
		menu->ChangeOptionValue(HASH_MUSIC, g_ASNProfile->m_musicVolume);
		menu->ChangeOptionValue(HASH_VOICE, g_ASNProfile->m_announcerVolume);
		menu->ChangeOptionValue(HASH_CROWD, g_ASNProfile->m_audienceVolume);
		m_soundEffectVolume = g_ASNProfile->m_sFXVolume;
		m_voiceVolume = g_ASNProfile->m_announcerVolume;
		m_crowdVolume = g_ASNProfile->m_audienceVolume;
		m_musicVolume = g_ASNProfile->m_musicVolume;
		return;
	}
	menu->ChangeOptionValue(kOption_SoundEffects, kDefaultVolume);
	menu->ChangeOptionValue(HASH_MUSIC, kDefaultVolume);
	menu->ChangeOptionValue(HASH_VOICE, kDefaultVolume);
	menu->ChangeOptionValue(HASH_CROWD, kDefaultVolume);
}

// leaving the audio settings: kept, the values go to the profile; else the profile's values are
// played back (slider RTPCs, microphone, communication, effects volume)
void PauseHandler::OnAudioOptionExit(PauseMenu* menu, unsigned int stage)
{
	if (stage == 0)
	{
		if (RaceHandler::GetCar(m_racer) != 0 && g_ASNProfile != 0)
		{
			g_ASNProfile->m_sFXVolume = menu->GetOptionFromHash(kOption_SoundEffects)->m_value;
			g_ASNProfile->m_musicVolume = menu->GetOptionFromHash(HASH_MUSIC)->m_value;
			g_ASNProfile->m_announcerVolume = menu->GetOptionFromHash(HASH_VOICE)->m_value;
			g_ASNProfile->m_audienceVolume = menu->GetOptionFromHash(HASH_CROWD)->m_value;
			g_ASNProfile->m_microphoneVolume = menu->GetOptionFromHash(HASH_MICROPHONE_VOLUME)->m_value;
			g_ASNProfile->m_communication = menu->GetOptionFromHash(HASH_MICROPHONE_ENABLED)->m_value;
			g_ASNProfile->m_pushToTalk = menu->GetOptionFromHash(HASH_PUSH_TO_TALK)->m_value;
		}
		return;
	}
	if (g_ASNProfile == 0)  // not in the original: the test of the profile
	{
		return;
	}
	SlAudio_Wwise::SetRTPCValue(SlAudio_Wwise::GetIDFromString("Slider_SFX"), (static_cast<float>(g_ASNProfile->m_sFXVolume)), 0xFFFFFFFF);
	SlAudio_Wwise::SetRTPCValue(SlAudio_Wwise::GetIDFromString("Slider_Music"), (static_cast<float>(g_ASNProfile->m_musicVolume)), 0xFFFFFFFF);
	// (the voice and audience volumes go to each other's slider here, unlike the sliders' callbacks)
	SlAudio_Wwise::SetRTPCValue(SlAudio_Wwise::GetIDFromString("Slider_Audience"), (static_cast<float>(g_ASNProfile->m_announcerVolume)), 0xFFFFFFFF);
	SlAudio_Wwise::SetRTPCValue(SlAudio_Wwise::GetIDFromString("Slider_Announcer"), (static_cast<float>(g_ASNProfile->m_audienceVolume)), 0xFFFFFFFF);
	SoundInputMgr::Instance()->SetVolume(static_cast<float>(static_cast<unsigned int>(g_ASNProfile->m_microphoneVolume)));
	SumoPlatform::GetInstance()->m_userManager.GetMasterUser()->SetAllowedCommunication(g_ASNProfile->m_communication);
	SetSoundEffectsVolume(static_cast<float>(g_ASNProfile->m_sFXVolume) / 100.0f);
}

// opening the display settings: the brightness row shows the profile's (75 without a profile)
void PauseHandler::OnDisplayOptionInit(PauseMenu* menu, unsigned int stage)
{
	if (stage != 0 && RaceHandler::GetCar(m_racer) != 0)
	{
		if (g_ASNProfile != 0)
		{
			menu->ChangeOptionValue(HASH_GAMMA, g_ASNProfile->m_brightness);
			return;
		}
		menu->ChangeOptionValue(HASH_GAMMA, kDefaultBrightness);
	}
}

// leaving the display settings: kept, the row's brightness is stored; else the profile's is restored
void PauseHandler::OnDisplayOptionExit(PauseMenu* menu, unsigned int stage)
{
	if (g_ASNProfile == 0)  // not in the original: the test of the profile
	{
		return;
	}
	if (stage == 0)
	{
		g_ASNProfile->SetBrightness(menu->GetOptionFromHash(HASH_GAMMA)->m_value, true);
		return;
	}
	g_ASNProfile->SetBrightness(g_ASNProfile->m_brightness, false);
}

void PauseHandler::DisplayGPInfo()
{
	static const char* medals[4] = { "Bronze", "Silver", "Gold", "AllStar" };  // 0x00B78C5C
	ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GOAL_TEXT"), (Hash("GRANDPRIX_DESC")), Hash("GOAL_TEXT"));
	ToolSceneManager()->SetNewTexture(Hash("DIFFICULTY_SELECT\\GAME_MODE_ICON"), (Hash("GameMode_Race.tga")));
	const GPInfo* const gp = GameDatabase::m_pGPInfo[cGrandPrixSelect::m_uiSelectedGP];
	if (gp != 0)
	{
		ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GAME_MODE_TITLE"), gp->m_nameHash, Hash("GOAL_TEXT"));
		if (gp->m_bestTime > 0.0f && gp->m_bestTime < FLT_MAX)
		{
			strcpy_s(m_pPanelTexts[0]->m_pBuffer, 64, CreateStringFromTimeMS(gp->m_bestTime, false, false));
		}
		else
		{
			strcpy_s(m_pPanelTexts[0]->m_pBuffer, 64, "--:--:--");
		}
		ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GRAND_PRIX_BEST_TIME_TITLE"), m_pPanelTexts[0]);
	}
	char texture[64];
	sprintf_s(texture, sizeof(texture), "GP_Coin_%s.tga", medals[m_difficulty]);
	ToolSceneManager()->SetNewTexture(Hash("DIFFICULTY_SELECT\\MEDAL_ICON"), (Hash(texture)));
}

void PauseHandler::DisplaySRInfo()
{
	static const char* medals[4] = { "Bronze", "Silver", "Gold", "AllStar" };  // 0x00B78C6C
	const EventInfo* const event = RaceHandler::m_pCurrentEvent;
	ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GAME_MODE_TITLE"), event->m_sumoToolRefHash, Hash("GOAL_TEXT"));
	ToolSceneManager()->SetNewTexture(Hash("DIFFICULTY_SELECT\\GAME_MODE_ICON"), event->m_sumoToolImageHash);
	ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GOAL_TEXT"), (Hash("RACE_DESC")), Hash("GOAL_TEXT"));
	char texture[64];
	sprintf_s(texture, sizeof(texture), "Medal_Generic_%s.tga", medals[m_difficulty]);
	ToolSceneManager()->SetNewTexture(Hash("DIFFICULTY_SELECT\\MEDAL_ICON"), (Hash(texture)));
}

unsigned int PauseHandler::GetPauseRenderList()
{
	if (RaceHandler::IsFullScreen() == 0 && RaceHandler::m_pWorld != 0)
	{
		return RaceHandler::m_pWorld->m_pCameraManager->m_renderList;
	}
	return 0;
}

PauseMenuCallback PauseMenu::GetCallback(unsigned int option) const
{
	if (option == 0xFFFFFFFF)
	{
		option = m_selected;
	}
	if (m_numOptions <= option)
	{
		return 0;
	}
	return m_options[option].m_callback;
}

// an option's value (0xFFFFFFFF for sub menus and options out of range)
unsigned int PauseMenu::GetValue(unsigned int option) const
{
	if (option == 0xFFFFFFFF)
	{
		option = m_selected;
	}
	if (option < m_numOptions && GetType(option) != PauseMenuOptionType_SubMenu)
	{
		if (GetType(option) == PauseMenuOptionType_Three)
		{
			return m_options[option].m_value & PauseMenuOption::kThree_ValueMask;
		}
		return m_options[option].m_value;
	}
	return 0xFFFFFFFF;
}

// leaves the menu (back), calls its exit callback and saves the options when asked
void PauseMenu::GoBack(unsigned int option)
{
	if (m_pParentMenu != 0)
	{
		m_goingBack = 0;
		if (m_isSubMenu != 0)
		{
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_LargePaneOff, OutputRouting_Main);
		}
		else
		{
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_SmallPaneOff, OutputRouting_Main);
		}
		if (m_hibernating != 0)
		{
			m_hibernating = 0;
		}
		else
		{
			m_pMenuHelper->TriggerOff(false, false, true);
		}
		m_state = PauseMenuState_GoingBack;
	}
	const PauseMenuHook exit = m_exitCallback;
	if (exit != 0)
	{
		(m_pHandler->*exit)(this, option);
	}
	if (m_saveOnRelease != 0 && g_ASNProfile != 0 && option == 0)
	{
		g_ASNProfile->OnSave();
		SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->StartAutoSave();
	}
}

PauseMenu::~PauseMenu()
{
	// (the body plays the close sound and turns the vertical menu off unless the menu is hibernating)
	m_goingBack = 0;
	if (m_isSubMenu != 0)
	{
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_LargePaneOff, OutputRouting_Main);
	}
	else
	{
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_SmallPaneOff, OutputRouting_Main);
	}
	if (m_hibernating != 0)
	{
		m_hibernating = 0;
	}
	else
	{
		m_pMenuHelper->TriggerOff(true, false, true);
	}
	m_pMenuHelper = 0;
}

inline unsigned int PauseMenu::GetTextHash(unsigned int option) const
{
	if (option == 0xFFFFFFFF)
	{
		option = m_selected;
	}
	if (option >= m_numOptions)
	{
		return Hash("DUMMY");
	}
	return m_options[option].m_hash;
}

void PauseMenu::TouchMenu_SelectionChanged(unsigned int touchObject)
{
	if (m_state != PauseMenuState_Open)
	{
		return;
	}
	const PauseMenuOption* found = 0;
	unsigned int option = 0;
	for (; option < m_numOptions; ++option)
	{
		if (m_options[option].m_row - m_firstTouchObject + 9 == touchObject)
		{
			found = &m_options[option];
			break;
		}
	}
	if (found != 0 && m_selected != option)
	{
		m_selected = option;
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_Navigate, OutputRouting_Main);
		SetHelperText(m_selected);
	}
}

PauseHandler::~PauseHandler()
{
	delete m_pSubTitle;
	for (int i = 0; i < 2; ++i)
	{
		delete m_pPanelTexts[i];
	}
}

// a racer can pause during the race when it is a human with a pad, has not finished,
// is not teleporting, the clock is not frame stepping and the countdown is not showing
bool PauseHandler::CanRacerPause(Racer* racer)
{
	if (racer == 0)
	{
		return 0;
	}
	const EventInfo* const event = g_GameConfig.m_pEvent;
	if ((event != 0 && event->m_nameHash == HASH_ApprovalsViewer) || g_GameConfig.m_replayMode == EReplayMode_Playing || g_GameConfig.IsAllAI() != 0 ||
		RaceHandler::m_eRaceSituation != eRaceSituation_Racing)
	{
		return 0;
	}
	if (!racer->IsHumanControlled() || racer->GetGamepad() == 0 || !racer->IsHumanControlled())
	{
		return 0;
	}
	RacerStats* const stats = racer->m_pRacerStats;
	if (stats == 0 || stats->GetIsMyRaceComplete() != 0 || RaceHandler::GetIsFinished(racer->m_index) != 0)
	{
		return 0;
	}
	if (Network_IsNetworkGame() && RaceHandler::m_iNumActiveRacers == RaceHandler::m_iNumFinishers)
	{
		return 0;
	}
	if (racer->IsInTeleportState(0) == 1 || SeClockManager::ms_pSE_RTTI_SINGLETON->IsFrameStepping() != 0)
	{
		return 0;
	}
	if (EmSumoToolManager::ms_pSE_RTTI_SINGLETON != 0 && EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsSceneCreated(Hash("COUNTDOWN")) != 0)
	{
		return 0;
	}
	return 1;
}

void PauseHandler::StopTheClock()
{
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_running = 0;
	SeClockManager::ms_pSE_RTTI_SINGLETON->Pause();
}

void PauseHandler::StartTheClock()
{
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_running = 1;
	SeClockManager::ms_pSE_RTTI_SINGLETON->Resume();
}

// the "little pause" (a pop-up over the race): stats, physics, the clock and rumble stop
void PauseHandler::StartLittlePause(unsigned int withAudio)
{
	if (!(m_forced != 0 || (m_pActiveMenu == 0 && g_AudioDebugMenu.m_request != AudioDebugMenu::kRequest_Open)))
	{
		return;
	}
	GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->PauseStats(1);
	if (!Network_IsNetworkGame())
	{
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_running = 0;
		SeClockManager::ms_pSE_RTTI_SINGLETON->Pause();
	}
	if (withAudio != 0)
	{
		AudioStartPause();
	}
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		const int control = racer->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
		{
			SlGamepad* const gamepad = racer->GetGamepad();
			if (gamepad != 0)
			{
				gamepad->SetRumbleEX(0.0f, 0.0f);
			}
		}
	}
}

void PauseHandler::EndLittlePause(unsigned int withAudio)
{
	if (!(m_forced != 0 || (m_pActiveMenu == 0 && g_AudioDebugMenu.m_request != AudioDebugMenu::kRequest_Open)))
	{
		return;
	}
	GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->PauseStats(0);
	if (!Network_IsNetworkGame())
	{
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_running = 1;
		SeClockManager::ms_pSE_RTTI_SINGLETON->Resume();
	}
	if (withAudio != 0)
	{
		AudioEndPause();
	}
}

// a pause asked for by the platform (overlay, controller lost); acted on in Update
void PauseHandler::StartPausePlatformCallback(int racer, unsigned int controller, unsigned int a, unsigned int b)
{
	Racer* const car = RaceHandler::GetCar(racer);
	if (car != 0 && (CanRacerPause(car) != 0 || RaceHandler::m_eRaceSituation == eRaceSituation_Countdown))
	{
		m_requestPending = 1;
		m_requestRacer = racer;
		m_requestTakeFocus = a;
		m_requestOpenMenu = b;
		m_requestFocus = controller;
	}
}

// drops the pause at once (no animations): menus, scenes and helpers go, the profile is saved, the
// race runs again when asked and the pausing player's pad gets its alternative control setting back
void PauseHandler::EndPauseImmediately(unsigned int showHud, unsigned int restart)
{
	PauseHandler_PauseTestEnded();  // not in the original: a test run's pause key (SART_PAUSETEST)
	PauseMenu* const menu = m_pActiveMenu;
	if (menu != 0)
	{
		menu->CallExit(0);
		menu->m_goingBack = 0;
		if (menu->m_hibernating == 0)
		{
			menu->m_pMenuHelper->TriggerOff(true, false, true);
		}
		else
		{
			menu->m_hibernating = 0;
		}
		m_pActiveMenu = 0;
	}
	if (g_ASNProfile != 0)
	{
		g_ASNProfile->OnSave();
	}
	m_forced = 0;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->m_pGamepad = 0;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	g_UsePadSlots = 0;
	if (showHud != 0 && RaceHandler::m_eRaceSituation != eRaceSituation_Countdown)
	{
		RaceHandler::m_pWorld->m_pHUDManager->ShowHud();
	}
	if (ToolSceneManager()->IsSceneCreated(Hash("GRADS")) != 0)
	{
		ToolSceneManager()->KillScene(Hash("GRADS"));
	}
	if (ToolSceneManager()->IsSceneCreated(Hash("CONTROLLER_OPTIONS")) != 0)
	{
		ToolSceneManager()->KillScene(Hash("CONTROLLER_OPTIONS"));
	}
	if (ToolSceneManager()->IsSceneCreated(Hash("DIFFICULTY_SELECT")) != 0)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\MAINGROUP"), Hash("OFF_END"), Hash("OFF_END"), PLAYBACK_LINEAR, true);
		ToolSceneManager()->KillScene(Hash("DIFFICULTY_SELECT"));
	}
	if (!Network_IsNetworkGame() && restart != 0)
	{
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_running = 1;
		SeClockManager::ms_pSE_RTTI_SINGLETON->Resume();
	}
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetPaused(0);
	if (m_racer != -1)
	{
		Racer* const racer = RaceHandler::GetCar(m_racer);
		if (g_ASNProfile != 0 && racer != 0)
		{
			::User* const user = racer->m_pUser;
			SlGamepad* const gamepad = racer->GetGamepad();
			if (user != 0 && gamepad != 0 && user->m_controlOptions.GetActiveAltControl() != UserControlOptions::kAltControl_Pad)
			{
				gamepad->m_advancedControls = user->m_controlOptions.m_advanced != 0;
			}
		}
	}
	m_racer = -1;
	ToolSceneManager()->HideObject(Hash("HEADER\\SUB_TITLE_TEXT"), true);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	if (m_savedFocus < 8)
	{
		if (PopUpManager::ms_pSE_RTTI_SINGLETON->IsPopUpDisplayed() == 0)
		{
			SlInput::SetFocusChannel(0);
		}
		else
		{
			PopUpManager::ms_pSE_RTTI_SINGLETON->SetReturnFocus(m_savedFocus);
		}
		m_savedFocus = 8;
	}
	AudioEndPause();
	GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->PauseStats(0);
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetCloneRenderList(0, 0xFFFFFFFF);
}

// the controller screen ("CONTROLLER_OPTIONS") with the PC layout; the console pointer sets hidden
void PauseHandler::SetupControllers(unsigned int device)
{
	if (ToolSceneManager()->IsSceneCreated(Hash("CONTROLLER_OPTIONS")) == 0)
	{
		unsigned int renderList = 0;
		if (RaceHandler::IsFullScreen() == 0 && RaceHandler::m_pWorld != 0)
		{
			renderList = RaceHandler::m_pWorld->m_pCameraManager->m_renderList;
		}
		ToolSceneManager()->CreateScene(Hash("CONTROLLER_OPTIONS"), true, renderList);
	}
	m_controllerLayout = GetControllerOptionsLayout(device);
	ToolSceneManager()->HideObject(Hash("CONTROLLER_OPTIONS\\POINTERS_360"), true);
	ToolSceneManager()->HideObject(Hash("CONTROLLER_OPTIONS\\POINTERS_PS3"), true);
	ToolSceneManager()->HideObject(Hash("CONTROLLER_OPTIONS\\POINTERS_VITA"), true);
}

// closes the pause: the menu and its backer go off, the race runs again (outside network games), the
// HUD, input focus and the second screen come back and the pause music stops
void PauseHandler::EndPause(void*)
{
	if (m_forced != 0)
	{
		return;
	}
	PauseHandler_PauseTestEnded();  // not in the original: a test run's pause key (SART_PAUSETEST)
	g_UsePadSlots = 0;
	PauseMenu* const menu = m_pActiveMenu;
	if (menu != 0)
	{
		menu->CallExit(0);
		menu->m_goingBack = 0;
		if (menu->m_isSubMenu != 0)
		{
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_LargePaneOff, OutputRouting_Main);
		}
		else
		{
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_SmallPaneOff, OutputRouting_Main);
		}
		if (menu->m_hibernating != 0)
		{
			menu->m_hibernating = 0;
		}
		else
		{
			menu->m_pMenuHelper->TriggerOff(true, false, true);
		}
		ToolSceneManager()->PlayObjectAnimByHash(Hash("VERTICAL_MENU_SMALL\\PAUSE_MENU_BACKER"), Hash("ON"), Hash("OFF"), PLAYBACK_LINEAR, true);
		menu->m_state = PauseMenuState_Closing;
	}
	ToolSceneManager()->PlayObjectAnimByHash(Hash("GRADS\\MAINGROUP"), Hash("ON"), Hash("OFF"), PLAYBACK_LINEAR, true);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
	if (RaceHandler::GetCurrentStateID() == StateID_ManageRaceEnd && RaceHandler::m_pRaceHandler->m_stateMachine != 0 &&
		RaceHandler::m_pRaceHandler->m_stateMachine->m_pCurrent != 0)
	{
		GameState_ManageRaceEnd::Show(RaceHandler::GetCar(m_racer)->m_view);
	}
	if (!Network_IsNetworkGame())
	{
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_running = 1;
		SeClockManager::ms_pSE_RTTI_SINGLETON->Resume();
	}
	if (RaceHandler::m_eRaceSituation != eRaceSituation_Countdown)
	{
		RaceHandler::m_pWorld->m_pHUDManager->ShowHud();
	}
	if (m_savedFocus < 8)
	{
		if (PopUpManager::ms_pSE_RTTI_SINGLETON->IsPopUpDisplayed() == 0)
		{
			SlInput::SetFocusChannel(0);
		}
		else
		{
			PopUpManager::ms_pSE_RTTI_SINGLETON->SetReturnFocus(m_savedFocus);
		}
		m_savedFocus = 8;
	}
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetPaused(0);
	ToolSceneManager()->HideObject(Hash("HEADER\\SUB_TITLE_TEXT"), true);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->PauseStats(0);
	AudioEndPause();
	ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\MAINGROUP"), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, true);
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetClone(0);
	m_forced = 1;
}

// restarts the grand prix from its first round (or just the race)
void PauseHandler::RestartGP(void*)
{
	EndPauseImmediately(0, 0);
	if (Network_IsNetworkGame())
	{
		return;
	}
	if (RaceHandler::m_pCurrentEvent->m_numRounds > 1 && GrandPrixTournament::m_CurrentRound != 0)
	{
		static_cast<GameManager*>(GameManager::ms_pSE_RTTI_SINGLETON)->TournamentSetRound(0);
		return;
	}
	RaceHandler::RestartRace();
}

// QUIT_GAME: drop the pause; in a network game hand the host on (with other players left) and go
// back to the lobby (game type 0x10) or leave the network; then quit the game
void PauseHandler::QuitRace(void*)
{
	EndPauseImmediately(0, 1);
	if (Network_IsNetworkGame())
	{
		if (Network_AmIHost() && Network_GetNumPlayingPeers() > 1)
		{
			Network_FindNewHost();
		}
		if (Network_GetGameType() == NetGameType_PartyPlay)
		{
			Network_ReturnToLobby();
			GameManager::ms_pSE_RTTI_SINGLETON->QuitGame();
			return;
		}
		Network_Reset(false);
	}
	GameManager::ms_pSE_RTTI_SINGLETON->QuitGame();
}

// END_SESSION (time trial): every racer finishes now and the race completes
void PauseHandler::TimeTrialEnd(void*)
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const car = RaceHandler::GetCar(i);
		if (car != 0 && car->m_pRacerStats != 0)
		{
			car->m_pRacerStats->m_finished = 1;
		}
	}
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		SlDebugPrintfNoLevel("Adding Racer %u finisher. TimeTrialEnd().\n", i);
		RaceHandler::AddFinisher(i, eFinishReason_Finished);
	}
	RaceHandler::ForceRaceComplete();
	EndPauseImmediately(0, 1);
}

// the advanced controls toggle (only with an alternative control): the option, the controller
// picture and the HUD's control hints
void PauseHandler::ChangeConfiguration(void* value)
{
	Racer* const car = RaceHandler::GetCar(m_racer);
	if (car == 0 || car->m_pUser == 0 || car->m_pUser->m_controlOptions.GetActiveAltControl() == UserControlOptions::kAltControl_Pad)
	{
		return;
	}
	const bool advanced = *static_cast<int*>(value) != 0;
	if (car->m_pUser == 0)
	{
		return;
	}
	car->m_pUser->m_controlOptions.m_advanced = advanced;
	ShowControllerConfig(car);
	HUD::HUDInstance* const hud = RaceHandler::m_pWorld->m_pHUDManager->m_instances[car->m_view];
	HUD::MsgParam show(0);
	HUD::MsgParam hide(0);
	if (!advanced)
	{
		hide.m_int = HUD::HUDElementFlag_TabletRearView;
	}
	else if (car->m_pUser->m_controlOptions.GetActiveAltControl() != UserControlOptions::kAltControl_Pad)
	{
		show.m_int |= HUD::HUDElementFlag_TabletRearView;
	}
	// the control hints of the racer's HUD: reset, then the groups to hide and to show
	if (hud != 0)
	{
		hud->HandleMessage(HUD::HUD_MSG_TABLET_APPLY_POSITION, 0, 0);
		if (hide.m_int != 0)
		{
			hud->HandleMessage(HUD::HUD_MSG_DISABLE_ELEMENTS, &hide, 1);
			hud->HandleMessage(HUD::HUD_MSG_HIDE_ELEMENTS, &hide, 1);
		}
		if (show.m_int != 0)
		{
			hud->HandleMessage(HUD::HUD_MSG_ENABLE_ELEMENTS, &show, 1);
			hud->HandleMessage(HUD::HUD_MSG_SHOW_ELEMENTS, &show, 1);
		}
	}
}

// leaving the controller settings: the panel slides out; kept, the toggles go to the profile (and
// the advanced flag to the pad of an alternative control); else the user's options are reset from
// the profile
void PauseHandler::OnControllerOptionExit(PauseMenu* menu, unsigned int stage)
{
	ToolSceneManager()->PlayObjectAnimByHash(Hash("CONTROLLER_OPTIONS\\MAINGROUP"), Hash("ON"), Hash("OFF"), PLAYBACK_LINEAR, true);
	if (stage == 0)
	{
		Racer* const car = RaceHandler::GetCar(m_racer);
		if (car != 0 && car->m_pUser != 0 && g_ASNProfile != 0)
		{
			g_ASNProfile->m_invertFlight = menu->GetOptionFromHash(HASH_OPTIONS_INVERT_FLIGHT)->m_value != 0;
			g_ASNProfile->m_invertStunts = menu->GetOptionFromHash(HASH_OPTIONS_INVERT_STUNTS)->m_value != 0;
			g_ASNProfile->m_userFlags = menu->GetOptionFromHash(HASH_RUMBLE)->m_value != 0;
			g_ASNProfile->m_flightAssist = menu->GetOptionFromHash(HASH_FLIGHT_ASSIST)->m_value != 0;
			g_ASNProfile->m_advanced = menu->GetOptionFromHash(HASH_OPTIONS_CONTROLLERTYPE)->m_value != 0;
			if (car->GetGamepad() != 0 && car->m_pUser->m_controlOptions.GetActiveAltControl() != UserControlOptions::kAltControl_Pad)
			{
				car->GetGamepad()->m_advancedControls = g_ASNProfile->m_advanced;
			}
		}
		return;
	}
	Racer* const car = RaceHandler::GetCar(m_racer);
	::User* const user = car != 0 ? car->m_pUser : 0;
	if (user != 0 && g_ASNProfile != 0)  // not in the original: the test of the profile
	{
		user->m_controlOptions.m_invertFlight = g_ASNProfile->m_invertFlight;
		user->m_controlOptions.m_invertStunts = g_ASNProfile->m_invertStunts;
		user->m_controlOptions.m_rumble = g_ASNProfile->m_userFlags;
		user->m_controlOptions.m_flightAssist = g_ASNProfile->m_flightAssist;
		user->m_controlOptions.m_advanced = g_ASNProfile->m_advanced;
	}
}

// opens the menu for a handler (under a parent menu): every option visible, the vertical menu
// (small unless an option is a slider) with its rows, highlight, help text and button bar
void PauseMenu::Init(PauseHandler* handler, PauseMenu* parent, bool animate, bool fromSide, bool playSound, int selected)
{
	m_goingBack = 0;
	for (unsigned int i = 0; i < m_numOptions; ++i)
	{
		m_options[i].m_visible = 1;
	}
	m_state = PauseMenuState_Opening;
	m_pHandler = handler;
	handler->m_pActiveMenu = this;
	if (parent != 0)
	{
		m_pParentMenu = parent;
	}
	bool small = true;
	for (unsigned int i = 0; i < m_numOptions; ++i)
	{
		if (GetType(i) == PauseMenuOptionType_Slider)
		{
			small = false;
		}
	}
	const unsigned int renderList = PauseHandler::GetPauseRenderList();
	::cVerticalMenuHelper::SetDetails(m_pMenuHelper, renderList, small, 1, 0, static_cast<int>(Hash("HEADER")), 0, 0);
	if (m_initCallback != 0)
	{
		(handler->*m_initCallback)(this, 0);
	}
	// number the visible rows
	m_firstTouchObject = 0;
	for (unsigned int i = 0; i < m_numOptions; ++i)
	{
		if (GetOption(i)->m_visible == 0)
		{
			m_options[i].m_row = 0xFF;
		}
		else
		{
			m_options[i].m_row = m_firstTouchObject;
			m_firstTouchObject += 1;
		}
	}
	if (playSound)
	{
		if (m_isSubMenu != 0)
		{
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_LargePaneOn, OutputRouting_Main);
		}
		else
		{
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_SmallPaneOn, OutputRouting_Main);
		}
	}
	if (m_initCallback != 0)
	{
		(handler->*m_initCallback)(this, 1);
	}
	for (unsigned int i = 0; i < m_numOptions; ++i)
	{
		if (GetOption(i)->m_visible == 0)
		{
			continue;
		}
		int type = GetType(i);
		unsigned int value = 0;
		if (type == PauseMenuOptionType_SubMenu)
		{
			type = PauseMenuOptionType_Action;
		}
		else
		{
			value = GetValue(i);
		}
		const unsigned int text = GetTextHash(i);
		m_pMenuHelper->SetOption(GetOption(i)->m_row - m_firstTouchObject + 9, text, static_cast<unsigned int>(type), value);
	}
	if (selected < 0)
	{
		for (unsigned int i = 0; i < m_numOptions; ++i)
		{
			if (GetOption(i)->m_visible != 0)
			{
				m_selected = i;
				break;
			}
		}
	}
	else
	{
		m_selected = selected;
	}
	m_pMenuHelper->SetHighlighter(GetOption(m_selected)->m_row - m_firstTouchObject + 9, true, true, true, true, false);
	SetHelperText(m_selected);
	m_pMenuHelper->TriggerOn(animate, fromSide);
	m_pMenuHelper->m_shown = 0;
	m_pMenuHelper->m_pTouchListener = static_cast<ITouchMenu*>(this);
	m_pMenuHelper->m_pMouseListener = static_cast<IMouseMenu*>(this);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar
		->TriggerOn(false, true, true, true, RaceHandler::m_pWorld->m_pCameraManager->m_renderList, 0);
	// the three-choice rows' texts and values
	for (unsigned int i = 0; i < m_numOptions; ++i)
	{
		const PauseMenuOption* const option = GetOption(i);
		if (option->m_visible == 0 || option->m_pChoiceTexts == 0)
		{
			continue;
		}
		for (unsigned int choice = 0; choice < option->m_numChoices; ++choice)
		{
			m_pMenuHelper->SetThreeOptionText(option->m_row - m_firstTouchObject + 9, choice, option->m_pChoiceTexts[choice]);
		}
		m_pMenuHelper->SetThreeOptionValue(option->m_row - m_firstTouchObject + 9, static_cast<unsigned int>(option->m_choice), true);
	}
}

void PauseMenu::Awaken()
{
	if (m_hibernating != 0)
	{
		m_pMenuHelper->m_shown = 0;
		m_pMenuHelper->TriggerOn(false, false);
		m_state = PauseMenuState_Opening;
		m_hibernating = 0;
		Init(m_pHandler, m_pParentMenu, false, false, true, -1);
	}
}

// the first racer that may pause and holds its pause control, or -1
int PauseHandler::GetPausingRacer()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0 || CanRacerPause(racer) == 0)
		{
			continue;
		}
		SlInputDevice* const pad = racer->GetGamepad();
		if (pad == 0)
		{
			continue;
		}
		const ControlScheme* const scheme = racer->GetControlScheme();
		if (scheme->GetInputAmount(eControlFunction_Pause, pad, eControlButtonType_Pressed, 0) != 0.0f)
		{
			return i;
		}
	}
	return -1;
}

// a player paused: the button bar follows their pad, the mode's menu opens (when asked), the race
// stops, the pause screens ("GRADS", the header with the player's name) come on and rumble stops
void PauseHandler::StartPause(int racerIndex, unsigned int takeFocus, unsigned int openMenu)
{
	PauseHandler_PauseTestStarted();  // not in the original: a test run's pause key (SART_PAUSETEST)
	const unsigned int pad = PartyManager::IsInitialised() != 0 ? PartyManager::GetPadIndexByCount(racerIndex) : 0;
	cButtonBar* const bar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
	bar->m_pGamepad = static_cast<SlGamepad*>(g_InputDevicesByPad[pad]);
	bar->m_gamepadIndex = 0;
	m_racer = racerIndex;
	if (openMenu == 1 && m_pActiveMenu == 0)
	{
		const int mode = GetGameMode();
		PauseMenu* menu;
		if (mode == eGameMode_PartyPlay)
		{
			menu = Network_IsNetworkGame() ? m_pModeMenus[1] : m_pModeMenus[2];
		}
		else
		{
			menu = m_pModeMenus[mode];
		}
		menu->Init(this, 0, true, true, true, 0);
		m_menuOpened = 1;
	}
	GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->PauseStats(1);
	m_forced = 0;
	m_step = 0;
	if (RaceHandler::GetCurrentStateID() == StateID_ManageRaceEnd && RaceHandler::m_pRaceHandler->m_stateMachine != 0 &&
		RaceHandler::m_pRaceHandler->m_stateMachine->m_pCurrent != 0)
	{
		GameState_ManageRaceEnd::Hide(RaceHandler::GetCar(racerIndex)->m_view);
	}
	if (GameManager::ms_pSE_RTTI_SINGLETON->m_noControllerScreen == 0)
	{
		const unsigned int member = PartyManager::GetPadIndexByCount(racerIndex);
		if (PartyManager::HasMemberPadTypeChanged(member) != 0)
		{
			PartyManager::UpdateMemberPadType(member);
		}
		SetupControllers(static_cast<unsigned int>(PartyManager::GetMemberPadType(member)));
	}
	RaceHandler::m_pWorld->m_pHUDManager->HideHud();
	if (!Network_IsNetworkGame())
	{
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_running = 0;
		SeClockManager::ms_pSE_RTTI_SINGLETON->Pause();
	}
	if (takeFocus != 0)
	{
		m_savedFocus = SlInput::ms_uCurrentFocusChannel;
		if (PopUpManager::ms_pSE_RTTI_SINGLETON->IsPopUpDisplayed() != 0)
		{
			PopUpManager::ms_pSE_RTTI_SINGLETON->SetReturnFocus(1);
		}
		else
		{
			SlInput::SetFocusChannel(1);
		}
	}
	unsigned int renderList = 0;
	if (RaceHandler::IsFullScreen() == 0 && RaceHandler::m_pWorld != 0)
	{
		renderList = RaceHandler::m_pWorld->m_pCameraManager->m_renderList;
	}
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetPaused(1);
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetCloneRenderList(1, renderList);
	m_allowed = ToolSceneManager()->CreateScene(Hash("GRADS"), true, renderList) != 0;
	if (m_allowed != 0)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("GRADS\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
	}
	const unsigned int headerList = GetPauseRenderList();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("HEADER"), Hash("GAME_PAUSED"), 0, 1, headerList);
	if (PartyManager::IsInitialised() != 0)
	{
		const char* const name = PartyManager::GetMemberName(PartyManager::GetPadIndexByCount(racerIndex));
		strcpy_s(m_pSubTitle->m_pBuffer, 64, name);
	}
	ToolSceneManager()->ShowObject(Hash("HEADER\\SUB_TITLE_TEXT"), true);
	ToolSceneManager()->ChangeTextObjectString(Hash("HEADER\\SUB_TITLE_TEXT"), m_pSubTitle);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
	m_fadeSoundPlayed = 0;
	m_fadeDelay = 0.15f;
	m_fadeLength = 0.15f;
	m_fadeTime = 0.0f;
	AudioStartPause();
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		const int control = racer->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
		{
			SlGamepad* const gamepad = racer->GetGamepad();
			if (gamepad != 0)
			{
				gamepad->SetRumbleEX(0.0f, 0.0f);
			}
			racer->ClearRecordedInputs();
		}
	}
}

// the start button pressed again by the racer who paused ends the pause
void PauseHandler::HandlePause()
{
	if (m_allowed == 0)
	{
		return;
	}
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		const unsigned int control = static_cast<unsigned int>(racer->m_control);
		if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
		{
			continue;
		}
		if ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(control) & cFrontEndManager::Button_Start) == 0 || m_pActiveMenu == 0 ||
			m_pActiveMenu->m_canUnpause == 0 || m_step != 0 || m_menuOpened != 0)
		{
			continue;
		}
		if (i != m_racer)
		{
			if (!EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsObjectAnimFinished(Hash("GRADS\\MAINGROUP")))
			{
				continue;
			}
		}
		EndPause(0);
		return;
	}
}

// the in-game controls (0 pad, 1 tilt, 2 touch; pad only with several local players): the user's
// alternative control, the HUD's hints, the button bar's pad, then the menu reopens
void PauseHandler::ChangeTiltValue(void* value)
{
	Racer* const car = RaceHandler::GetCar(m_racer);
	if (car == 0 || car->m_pUser == 0)
	{
		return;
	}
	if (RaceHandler::GetNumLocalHumanRacers() > 1)
	{
		car->m_pUser->m_controlOptions.m_altControl = UserControlOptions::kAltControl_Pad;
		m_pActiveMenu->ChangeOptionValue(HASH_IN_GAME_CONTROLS, 0);
		return;
	}
	HUD::HUDInstance* const hud = RaceHandler::m_pWorld->m_pHUDManager->m_instances[car->m_view];
	HUD::MsgParam show(0);
	HUD::MsgParam hide(0);
	switch (*static_cast<int*>(value))
	{
	case UserControlOptions::kAltControl_Pad:
		car->m_pUser->m_controlOptions.m_altControl = UserControlOptions::kAltControl_Pad;
		car->m_pUser->m_controlOptions.m_tiltOn = 0;
		if (hud != 0)
		{
			hide.m_int = HUD::HUDElementFlag_TabletControls | HUD::HUDElementFlag_TouchControls | HUD::HUDElementFlag_TiltControls;
		}
		break;
	case UserControlOptions::kAltControl_Tilt:
		car->m_pUser->m_controlOptions.m_altControl = UserControlOptions::kAltControl_Tilt;
		car->m_pUser->m_controlOptions.m_tiltOn = 1;
		if (hud != 0)
		{
			hide.m_int = HUD::HUDElementFlag_TabletControls | HUD::HUDElementFlag_TouchControls;
			show.m_int = HUD::HUDElementFlag_TabletControls | HUD::HUDElementFlag_TiltControls;
		}
		break;
	case UserControlOptions::kAltControl_Touch:
		car->m_pUser->m_controlOptions.m_altControl = UserControlOptions::kAltControl_Touch;
		car->m_pUser->m_controlOptions.m_tiltOn = 0;
		if (hud != 0)
		{
			hide.m_int = HUD::HUDElementFlag_TabletControls | HUD::HUDElementFlag_TiltControls;
			show.m_int = HUD::HUDElementFlag_TabletControls | HUD::HUDElementFlag_TouchControls;
		}
		break;
	}
	if (car->m_pUser->m_controlOptions.m_advanced != 0 && car->m_pUser->m_controlOptions.GetActiveAltControl() != UserControlOptions::kAltControl_Pad)
	{
		if (car->m_pUser->m_controlOptions.GetActiveAltControl() != UserControlOptions::kAltControl_Pad)
		{
			show.m_int |= HUD::HUDElementFlag_TabletRearView;
		}
	}
	else
	{
		hide.m_int |= HUD::HUDElementFlag_TabletRearView;
	}
	// the control hints of the racer's HUD: reset, then the groups to hide and to show
	if (hud != 0)
	{
		hud->HandleMessage(HUD::HUD_MSG_TABLET_APPLY_POSITION, 0, 0);
		if (hide.m_int != 0)
		{
			hud->HandleMessage(HUD::HUD_MSG_DISABLE_ELEMENTS, &hide, 1);
			hud->HandleMessage(HUD::HUD_MSG_HIDE_ELEMENTS, &hide, 1);
		}
		if (show.m_int != 0)
		{
			hud->HandleMessage(HUD::HUD_MSG_ENABLE_ELEMENTS, &show, 1);
			hud->HandleMessage(HUD::HUD_MSG_SHOW_ELEMENTS, &show, 1);
		}
	}
	if (car->m_pUser->m_controlOptions.GetActiveAltControl() != UserControlOptions::kAltControl_Pad)
	{
		// (looks the touch and tilt pad up without using it)
		for (unsigned int i = 0; i <SlInput::GetNumInputDevices(); ++i)
		{
			if (_stricmp("SlGamepadTouchTilt_Platform", SlInput::GetInputDevice(i)->GetClassName()) == 0)
			{
				break;
			}
		}
	}
	car->GetGamepad();
	cButtonBar* const bar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
	bar->m_pGamepad = static_cast<SlGamepad*>(g_InputDevicesByPad[car->m_control]);
	bar->m_gamepadIndex = 0;
	PauseMenu* const menu = m_pActiveMenu;
	menu->m_goingBack = 0;
	if (menu->m_isSubMenu != 0)
	{
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_LargePaneOff, OutputRouting_Main);
	}
	else
	{
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_SmallPaneOff, OutputRouting_Main);
	}
	if (menu->m_hibernating != 0)
	{
		menu->m_hibernating = 0;
	}
	else
	{
		menu->m_pMenuHelper->TriggerOff(true, false, true);
	}
	m_pActiveMenu->Init(this, 0, true, false, true, -1);
}

// the microphone toggle: the master user's communication setting, then the menu reopens
void PauseHandler::ChangeMicrophoneEnabled(void* value)
{
	const unsigned char enabled = *static_cast<unsigned char*>(value);
	SumoPlatform::GetInstance()->m_userManager.GetMasterUser()->SetAllowedCommunication(enabled);
	PauseMenu* const menu = m_pActiveMenu;
	menu->m_goingBack = 0;
	if (menu->m_isSubMenu != 0)
	{
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_LargePaneOff, OutputRouting_Main);
	}
	else
	{
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_SmallPaneOff, OutputRouting_Main);
	}
	if (menu->m_hibernating != 0)
	{
		menu->m_hibernating = 0;
	}
	else
	{
		menu->m_pMenuHelper->TriggerOff(true, false, true);
	}
	m_pActiveMenu->Init(this, 0, true, false, true, -1);
}

// opening the controller settings. Stage 0 hides what does not apply (flight assist above the
// second class, the in-game controls without touch or tilt, and per alternative control: none -
// the button position, steering assist and controller type rows; tilt - rumble; touch - rumble
// and the button position). Else the rows show the user's options, the in-game controls the
// available ones, the panel slides in with the racer's controller and, with tilt, the button
// position pointers.
void PauseHandler::OnControllerOptionInit(PauseMenu* menu, unsigned int stage)
{
	Racer* const racer = RaceHandler::GetCar(m_racer);
	if (racer == 0)
	{
		return;
	}
	::User* const user = racer->m_pUser;
	if (user == 0)
	{
		return;
	}
	if (stage == 0)
	{
		if (g_ASNProfile == 0 || g_ASNProfile->m_difficulty >= 2)
		{
			menu->HideOption(HASH_FLIGHT_ASSIST);
		}
		if (!IsTouchScreenAvailable() && !IsTiltSensorAvailable())
		{
			menu->HideOption(HASH_IN_GAME_CONTROLS);
		}
		const unsigned int controllers = Hash("CONTROLLER_OPTIONS\\CONTROLLERS_GROUP");
		ToolSceneManager()->HideObject(controllers, true);
		switch (user->m_controlOptions.GetActiveAltControl())
		{
		case UserControlOptions::kAltControl_Pad:
			ToolSceneManager()->ShowObject(Hash("CONTROLLER_OPTIONS\\CONTROL_MESSAGE_GROUP"), true);
			ToolSceneManager()->HideObject(Hash("CONTROLLER_OPTIONS\\POINTERS_TOUCH"), true);
			ToolSceneManager()->HideObject(Hash("CONTROLLER_OPTIONS\\TILT_GROUP"), true);
			menu->HideOption(HASH_BUTTON_POS);
			menu->HideOption(HASH_STEERING_ASSIST);
			menu->HideOption(HASH_OPTIONS_CONTROLLERTYPE);
			return;
		case UserControlOptions::kAltControl_Tilt:
			ToolSceneManager()->HideObject(Hash("CONTROLLER_OPTIONS\\CONTROL_MESSAGE_GROUP"), true);
			ToolSceneManager()->HideObject(Hash("CONTROLLER_OPTIONS\\POINTERS_TOUCH"), true);
			ToolSceneManager()->ShowObject(Hash("CONTROLLER_OPTIONS\\TILT_GROUP"), true);
			menu->HideOption(HASH_RUMBLE);
			return;
		case UserControlOptions::kAltControl_Touch:
			ToolSceneManager()->HideObject(Hash("CONTROLLER_OPTIONS\\CONTROL_MESSAGE_GROUP"), true);
			ToolSceneManager()->ShowObject(Hash("CONTROLLER_OPTIONS\\POINTERS_TOUCH"), true);
			ToolSceneManager()->HideObject(Hash("CONTROLLER_OPTIONS\\TILT_GROUP"), true);
			menu->HideOption(HASH_RUMBLE);
			menu->HideOption(HASH_BUTTON_POS);
			return;
		}
		return;
	}
	UserControlOptions& options = user->m_controlOptions;
	menu->ChangeOptionValue(HASH_OPTIONS_INVERT_FLIGHT, options.m_invertFlight == 0);
	menu->ChangeOptionValue(HASH_OPTIONS_INVERT_STUNTS, options.m_invertStunts == 0);
	menu->ChangeOptionValue(HASH_RUMBLE, options.m_rumble);
	menu->ChangeOptionValue(HASH_FLIGHT_ASSIST, options.m_flightAssist);
	menu->ChangeOptionValue(HASH_OPTIONS_CONTROLLERTYPE, (options.m_advanced & 0xFFFF) | 2 << PauseMenuOption::kThree_CountShift);
	// the in-game controls' texts: the pad (with pads), tilt and touch where available
	const unsigned int devices = g_pInputDevices != 0 ? g_pInputDevices->size() : 0;
	const unsigned int pad = devices != 0 ? HASH_CONTROLS_DEFAULT : 0;
	const unsigned int tilt = IsTiltSensorAvailable() ? HASH_CONTROLS_TILT : 0;
	const unsigned int touch = IsTouchScreenAvailable() ? HASH_CONTROLS_TOUCH : 0;
	unsigned int count = 0;
	if (pad != 0)
	{
		m_tiltTexts[count] = pad;
		++count;
	}
	if (tilt != 0)
	{
		m_tiltTexts[count] = tilt;
		++count;
	}
	if (touch != 0)
	{
		m_tiltTexts[count] = touch;
		++count;
	}
	// (clears from one past the last text)
	for (unsigned int i = count + 1; i < 3; ++i)
	{
		m_tiltTexts[i] = 0;
	}
	menu->ChangeOptionValue(HASH_IN_GAME_CONTROLS, static_cast<unsigned short>(options.GetActiveAltControl()) | (count + 1) << PauseMenuOption::kThree_CountShift);
	menu->ChangeOptionValue(HASH_BUTTON_POS, (options.m_buttonPosition & 0xFFFF) | 3 << PauseMenuOption::kThree_CountShift);
	menu->ChangeOptionValue(HASH_STEERING_ASSIST, (options.m_pilotAid & 0xFFFF) | 3 << PauseMenuOption::kThree_CountShift);
	Racer* const car = RaceHandler::GetCar(m_racer);
	ToolSceneManager()->PlayObjectAnimByHash(Hash("CONTROLLER_OPTIONS\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
	if (car != 0)
	{
		ShowControllerConfig(car);
	}
	if (options.GetActiveAltControl() != UserControlOptions::kAltControl_Tilt)
	{
		return;
	}
	unsigned int position = 0;
	switch (options.m_buttonPosition)
	{
	case UserControlOptions::kButtonPosition_High:
		position = Hash("HIGH");
		break;
	case UserControlOptions::kButtonPosition_Middle:
		position = Hash("MIDDLE");
		break;
	case UserControlOptions::kButtonPosition_Low:
		position = Hash("LOW_");
		break;
	}
	ToolSceneManager()->PlayObjectAnimByHash(Hash("CONTROLLER_OPTIONS\\POINTERS_POS_TILT"), position, position, PLAYBACK_LINEAR, false);
}

// as GameState_ShowSelectDifficulty::DisplayWTInfo: the class's bonus experience, the event's
// title, icon, goal and target (with its {n}, {p}, {d} and {t} fields), the medal and the stars
void PauseHandler::DisplayWTInfo()
{
	static const char* positions[kNumFinishPositions] = {
		"FINISH_1ST", "FINISH_2ND", "FINISH_3RD", "FINISH_4TH",
		"FINISH_5TH", "FINISH_6TH", "FINISH_7TH", "FINISH_8TH",
		"FINISH_9TH", "FINISH_10TH"
	};  // 0x00B78C8C
	static const char* medals[4] = { "Bronze", "Silver", "Gold", "AllStar" };  // 0x00B78C7C
	const int chapter = GetSelectedWTChapter();
	const int eventIndex = GetSelectedWTEvent();
	const EventInfo* const event = RaceHandler::m_pCurrentEvent;
	const WTBaseNodeInfo record = GameDatabase::m_pWTChapterInfo[chapter]->m_nodes[eventIndex];
	const WTEventInfo* const info = record.m_pEvent;
	const unsigned int selected = m_difficulty;

	unsigned int bonus = 0;
	switch (selected)
	{
	case 0:
		bonus = static_cast<unsigned int>(GameDatabase::GetBonusXPInfo()->m_bonusXP[kBonusXP_PerClass + 0]);
		break;
	case 1:
		bonus = static_cast<unsigned int>(GameDatabase::GetBonusXPInfo()->m_bonusXP[kBonusXP_PerClass + 1]);
		break;
	case 2:
		bonus = static_cast<unsigned int>(GameDatabase::GetBonusXPInfo()->m_bonusXP[kBonusXP_PerClass + 2]);
		break;
	case 3:
		bonus = static_cast<unsigned int>(GameDatabase::GetBonusXPInfo()->m_bonusXP[kBonusXP_PerClass + 3]);
		break;
	}
	sprintf_s(m_pPanelTexts[0]->m_pBuffer, 64, "%d", bonus);
	ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\EVENT_XP_POINTS"), m_pPanelTexts[0]);
	ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GAME_MODE_TITLE"), event->m_sumoToolRefHash, Hash("GOAL_TEXT"));
	ToolSceneManager()->SetNewTexture(Hash("DIFFICULTY_SELECT\\GAME_MODE_ICON"), event->m_sumoToolImageHash);
	ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GOAL_TEXT"), (static_cast<unsigned int>(info->m_hDDescription)), Hash("GOAL_TEXT"));

	if (info->m_timeBased)
	{
		sprintf_s(m_pPanelTexts[1]->m_pBuffer, 64, "%s",
			::cProgressUnlockHelpers::GetWorldTourPrimaryGoalString(selected));
	}
	else
	{
		const int value = ::cProgressUnlockHelpers::GetWorldTourPrimaryGoalValue(selected);
		char number[64];
		sprintf_s(number, sizeof(number), "%d", value);
		SlStringT<char> target(ToolSceneManager()->GetTextString(Hash("GOAL_TEXT"), event->m_targetHash));
		target.Replace("{n}", number);
		if (value >= 1 && value <= kNumFinishPositions)
		{
			sprintf_s(number, sizeof(number), "%s", ToolSceneManager()->GetTextString(Hash("GOAL_TEXT"), (Hash(positions[value - 1]))));
			target.Replace("{p}", number);
		}
		const unsigned int versusNames[4] = { Hash("VERSUS_EASY"), Hash("VERSUS_MEDIUM"), Hash("VERSUS_HARD"), Hash("VERSUS_EXPERT") };
		const unsigned int tankNames[4] = { Hash("PURSUIT_TANK_EASY"), Hash("PURSUIT_TANK_MEDIUM"), Hash("PURSUIT_TANK_HARD"),
										   Hash("PURSUIT_TANK_EXPERT") };
		target.Replace("{d}", ToolSceneManager()->GetTextString(Hash("GOAL_TEXT"), versusNames[selected]));
		target.Replace("{t}", ToolSceneManager()->GetTextString(Hash("GOAL_TEXT"), tankNames[selected]));
		target.SetToUpper();
		strcpy_s(m_pPanelTexts[1]->m_pBuffer, 64, target.AsChar());
	}
	ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\EVENT_TARGET"), m_pPanelTexts[1]);
	ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\EVENT_GOAL"), event->m_objectiveHash, Hash("GOAL_TEXT"));
	char texture[64];
	sprintf_s(texture, sizeof(texture), "Medal_%s_%s.tga", "WorldTour", medals[selected]);
	ToolSceneManager()->SetNewTexture(Hash("DIFFICULTY_SELECT\\MEDAL_ICON"), (Hash(texture)));

	// a star per class: earned ones lit, the selected one flashing
	const unsigned int earned = record.m_stars;
	for (unsigned int star = 0; star < ((g_ASNProfile != 0 && g_ASNProfile->m_allStarClass != 0) ? 4u : 3u); ++star)
	{
		char object[50];
		char from[30];
		char to[30];
		sprintf_s(object, sizeof(object), "DIFFICULTY_SELECT\\STAR_%d", star + 1);
		sprintf_s(from, sizeof(from), "EARNED");
		sprintf_s(to, sizeof(to), "EARNED");
		if (earned <= star)
		{
			if (selected < star)
			{
				sprintf_s(from, sizeof(from), "UNEARNED");
				sprintf_s(to, sizeof(to), "UNEARNED");
			}
			else
			{
				sprintf_s(from, sizeof(from), "FLASH_LOOP_START");
				sprintf_s(to, sizeof(to), "FLASH_LOOP_END");
			}
		}
		ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash(from), Hash(from), Hash(to), PLAYBACK_LINEAR, -1, true);
	}
}

// the answer to an option's confirmation pop-up: yes runs the option's callback
void PauseMenu::HandlePopupCallback(int answer)
{
	m_state = PauseMenuState_Open;
	if (answer == 1)
	{
		const PauseMenuCallback callback = GetCallback(0xFFFFFFFF);
		if (callback != 0)
		{
			Callback(m_selected, 1);
		}
		m_pendingConfirm = 0;
		return;
	}
	Awaken();
}

// the information panel for the game mode (world tour, single race or grand prix)
void PauseHandler::DisplayInfo()
{
	m_difficultyPressed = 0;
	const int mode = GetGameMode();
	switch (mode)
	{
	case eGameMode_WorldTour:
		DisplayWTInfo();
		break;
	case eGameMode_SingleRace:
		DisplaySRInfo();
		break;
	case eGameMode_GrandPrix:
		DisplayGPInfo();
		break;
	}
	SceneManager* const scenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
	const unsigned int end = Hash("KEYFRAME_26");
	const unsigned int start = Hash("KEYFRAME_22");
	scenes->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\FLARE_MEDAL"), start, end, PLAYBACK_LINEAR, true);
}

// the yes / no pop-up's answer goes to the menu that asked
void PauseMenuPopupCallback::Callback(void* menu, int answer)
{
	static_cast<PauseMenu*>(menu)->HandlePopupCallback(answer);
}

// runs an option's callback (option 0xFFFFFFFF = the selected one) on the handler with its value: a
// sub menu option opens its menu (after a yes / no pop-up when it asks for confirmation); with
// confirmed 0 a sub menu's own callback waits for that
void PauseMenu::Callback(unsigned int option, unsigned int confirmed)
{
	const unsigned int index = option == 0xFFFFFFFF ? m_selected : option;
	PauseHandler* const handler = m_pHandler;
	if (handler == 0 || handler->m_racer < 0 || m_numOptions <= index)
	{
		return;
	}
	if (GetType(index) == PauseMenuOptionType_SubMenu)
	{
		if (GetOption(index)->m_needsConfirm != 0 && m_hibernating == 0)
		{
			Hibernate();
			// (the answers and the render list are looked up but never used)
			Hash("NO");
			Hash("YES");
			m_pHandler->GetPauseRenderList();
			PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(GetOption(index)->m_confirmText, PauseMenuPopupCallback::Callback, this,
				RaceHandler::GetCar(m_pHandler->m_racer)->m_control, 0, 0,
				-1, 0);
			PopUpManager::ms_pSE_RTTI_SINGLETON->SetBackIndex(GetOption(index)->m_confirmText, 0);
			m_pendingConfirm = 0;
			m_state = PauseMenuState_Confirming;
		}
		else if (GetOption(index)->m_needsConfirm == 0 && GetSubMenu(index) != 0)
		{
			m_state = PauseMenuState_SubMenu;
			m_goingBack = 0;
			if (m_isSubMenu != 0)
			{
				cFrontEndScene::PlaySound(cFrontEndScene::kSound_LargePaneOff, OutputRouting_Main);
			}
			else
			{
				cFrontEndScene::PlaySound(cFrontEndScene::kSound_SmallPaneOff, OutputRouting_Main);
			}
			if (m_hibernating == 0)
			{
				m_pMenuHelper->TriggerOff(true, false, true);
			}
			else
			{
				m_hibernating = 0;
			}
		}
	}
	const PauseMenuCallback callback = GetCallback(index);
	if (callback != 0 && (confirmed != 0 || GetType(index) != PauseMenuOptionType_SubMenu))
	{
		unsigned int value = m_options[m_selected].m_value;
		if (m_options[m_selected].m_type == PauseMenuOptionType_Three)
		{
			value &= 0xFFFF;
		}
		(handler->*callback)(&value);
	}
}

// the menu's frame: up / down move the selection (wrapping, with a repeat delay), then the state
// changes (open, reopen, sub menu, close) and the selected row's input: toggles, three-way choices
// and sliders change their value and run the callback, confirm runs it (or opens the tilt
// calibration pop-up), back goes back
void PauseMenu::Update()
{
	if (UpdateTiltCalibration())
	{
		return;
	}
	m_pMenuHelper->UpdateTouchpad();
	m_repeatTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_time + m_repeatTime;
	if (m_hibernating == 0 && m_repeatLimit <= m_repeatTime &&
		(m_state == PauseMenuState_Open || m_pMenuHelper->HasVerticalMenuHelperAnimFinished()))
	{
		unsigned int buttons = 0;
		if (m_goingBack != 0)
		{
			buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(static_cast<unsigned int>(RaceHandler::GetCar(m_pHandler->m_racer)->m_control));
		}
		bool moved = false;
		if ((buttons & cFrontEndManager::Button_Down) != 0)
		{
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_Navigate, OutputRouting_Main);
			unsigned int selected = m_selected;
			do
			{
				++selected;
				m_selected = selected;
				if (selected >= m_numOptions)
				{
					selected = 0;
					m_selected = 0;
					m_state = PauseMenuState_WrapTop;
				}
			} while (GetOption(selected)->m_visible == 0);
			if (m_state == PauseMenuState_Open)
			{
				m_pMenuHelper->SetHighlighter(GetOption(m_selected)->m_row - m_firstTouchObject + 9, false, true, false, false, false);
			}
			else
			{
				m_state = PauseMenuState_Open;
				m_pMenuHelper->SetHighlighter(8 - m_firstTouchObject, true, false, false, false, false);
				m_pMenuHelper->SetHighlighter(9 - m_firstTouchObject, false, true, false, false, false);
			}
			SetHelperText(m_selected);
			moved = true;
		}
		else if ((buttons & cFrontEndManager::Button_Up) != 0)
		{
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_Navigate, OutputRouting_Main);
			const unsigned int count = m_numOptions;
			unsigned int selected = m_selected;
			for (;;)
			{
				unsigned int from = selected;
				if (selected == 0)
				{
					m_selected = count;
					m_state = PauseMenuState_WrapBottom;
					from = count;
				}
				selected = from - 1;
				m_selected = selected;
				if (GetOption(selected)->m_visible != 0)
				{
					break;
				}
			}
			if (m_state == PauseMenuState_Open)
			{
				m_pMenuHelper->SetHighlighter(GetOption(selected)->m_row - m_firstTouchObject + 9, false, false, false, false, false);
				SetHelperText(m_selected);
			}
			else
			{
				m_pMenuHelper->SetHighlighter(9, true, false, false, false, false);
				m_pMenuHelper->SetHighlighter(8, false, false, false, false, false);
				SetHelperText(m_selected);
				m_state = PauseMenuState_Open;
			}
			moved = true;
		}
		if (moved)
		{
			m_repeatLimit = 0.1f;
			m_repeatDelay = 0.1f;
			m_repeatTime = 0.0f;
		}
	}
	if (!m_pMenuHelper->HasVerticalMenuHelperAnimFinished())
	{
		return;
	}
	if (ToolSceneManager()->IsObjectAnimFinished(Hash("DIFFICULTY_SELECT\\MAINGROUP")) == 0)
	{
		return;
	}
	const PauseMenuState state = m_state;
	if (state != PauseMenuState_Open || m_hibernating != 0)
	{
		if (state == PauseMenuState_Opening)
		{
			m_pMenuHelper->m_shown = 1;
			g_UsePadSlots = 1;
			m_pMenuHelper->SetHighlighter(GetOption(m_selected)->m_row - m_firstTouchObject + 9, true, true, true, false, false);
			SetHelperText(m_selected);
			m_goingBack = 1;
			m_pHandler->m_menuOpened = 0;
			m_state = PauseMenuState_Open;
			return;
		}
		if (state == PauseMenuState_GoingBack)
		{
			m_pParentMenu->Init(m_pHandler, 0, false, false, true, -1);
			m_state = PauseMenuState_Open;
			return;
		}
		if (state == PauseMenuState_SubMenu)
		{
			if (GetType(m_selected) == PauseMenuOptionType_SubMenu)
			{
				PauseMenu* const sub = GetSubMenu(0xFFFFFFFF);
				if (sub != 0)
				{
					sub->Init(m_pHandler, this, true, false, true, -1);
					m_state = PauseMenuState_Open;
					return;
				}
			}
		}
		else
		{
			if (state == PauseMenuState_Closing)
			{
				m_pHandler->EndPauseImmediately(1, 1);
				return;
			}
			if (state != PauseMenuState_WrapBottom && state != PauseMenuState_WrapTop)
			{
				return;
			}
		}
		m_state = PauseMenuState_Open;
		return;
	}

	unsigned int buttons = 0;
	if (m_goingBack != 0)
	{
		buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(static_cast<unsigned int>(RaceHandler::GetCar(m_pHandler->m_racer)->m_control));
	}
	PauseMenuOption* const option = &m_options[m_selected];
	const int type = option->m_type;
	const bool compact = m_primaryGoesBack != 0;
	if ((type == PauseMenuOptionType_Toggle || type == PauseMenuOptionType_OnOff) &&
		(((buttons & cFrontEndManager::Button_Accept) != 0 && !compact) || ((buttons & cFrontEndManager::Button_Left) != 0 && option->m_value == 0) ||
			((buttons & cFrontEndManager::Button_Right) != 0 && option->m_value == 1)))
	{
		const unsigned int value = option->m_value == 0;
		option->m_value = value;
		m_pMenuHelper->MoveToggle(GetOption(m_selected)->m_row - m_firstTouchObject + 9, value);
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_NavAlt, OutputRouting_Main);
		Callback(m_selected, 0);
		return;
	}
	if (type == PauseMenuOptionType_Three && (((buttons & cFrontEndManager::Button_Accept) != 0 && !compact) || (buttons & (cFrontEndManager::Button_Left | cFrontEndManager::Button_Right)) != 0))
	{
		const unsigned short count = option->m_choiceCount;
		short value = static_cast<short>((((buttons & (cFrontEndManager::Button_Left | cFrontEndManager::Button_Accept)) != 0) ? 1 : -1) + option->m_choice);
		if (value < 0)
		{
			value = static_cast<short>(value + count);
		}
		if (value >= static_cast<short>(count))
		{
			value = static_cast<short>(value - count);
		}
		option->m_value = static_cast<unsigned int>(count) * 0x10000 + static_cast<int>(value);
		m_pMenuHelper->SetThreeOptionValue(GetOption(m_selected)->m_row - m_firstTouchObject + 9, static_cast<unsigned int>(static_cast<int>(value)), false);
		Callback(m_selected, 0);
		return;
	}
	if (type == PauseMenuOptionType_Slider &&
		(((buttons & cFrontEndManager::Button_Left) != 0 && option->m_value != 0) || ((buttons & cFrontEndManager::Button_Right) != 0 && option->m_value < 100)))
	{
		int value = (((buttons & cFrontEndManager::Button_Left) == 0) ? 2 : 0) - 1 + static_cast<int>(option->m_value);
		if (value < 0)
		{
			value = 0;
		}
		else if (value >= 100)
		{
			value = 100;
		}
		option->m_value = static_cast<unsigned int>(value);
		m_pMenuHelper->MoveSlider(GetOption(m_selected)->m_row - m_firstTouchObject + 9, static_cast<unsigned int>(value));
		Callback(m_selected, 0);
		return;
	}
	if ((buttons & cFrontEndManager::Button_Accept) == 0)
	{
		if ((buttons & cFrontEndManager::Button_Cancel) != 0)
		{
			GoBack(1);
		}
		return;
	}
	if (type != PauseMenuOptionType_Slider)
	{
		if (!((type == PauseMenuOptionType_Toggle || type == PauseMenuOptionType_OnOff || type == PauseMenuOptionType_Three) && compact))
		{
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
			Callback(m_selected, 0);
			if (!compact)
			{
				return;
			}
		}
	}
	else if (!compact)
	{
		return;
	}
	if (option->m_hash != kOptionHash_TiltCalibration)
	{
		GoBack(0);
		return;
	}
	// the tilt calibration pop-up with its three touch areas
	Hibernate();
	m_tiltCalibrating = 1;
	ToolSceneManager()->CreateScene(Hash("TILT_CALIBRATION"), true, 0);
	ToolSceneManager()->PlayObjectAnimByHash(Hash("TILT_CALIBRATION\\POP_UP_TILT_CALIBRATION"), Hash("ANIM_ON_START"), Hash("ANIM_ON_END"), PLAYBACK_LINEAR, true);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("TILT_CALIBRATION\\OPTION_SET_LEFT_POINTER"), 0,
		::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("TILT_CALIBRATION\\OPTION_CANCEL_POINTER"), 1,
		::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("TILT_CALIBRATION\\OPTION_SET_RIGHT_POINTER"), 2,
		::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cMouseMenuHelper* const mouse = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper;
	mouse->m_pListener = this;
	mouse->Start();
	cTouchMenuHelper* const touch = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr;
	touch->m_pListener = this;
	touch->SetDefaultPadAndTracker();
	touch->Start();
	cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
}

// a slider / multi option's value changed by touch
void PauseMenu::TouchMenu_ValueChanged(unsigned int area, unsigned int value)
{
	if (m_state != PauseMenuState_Open)
	{
		return;
	}
	PauseMenuOption* option = 0;
	unsigned int i = 0;
	for (; i < m_numOptions; ++i)
	{
		if (m_options[i].m_row - m_firstTouchObject + 9 == area)
		{
			option = &m_options[i];
			break;
		}
	}
	if (option == 0)
	{
		return;
	}
	unsigned int current = option->m_value;
	unsigned int high = 0;
	if (option->m_type == PauseMenuOptionType_Three)
	{
		high = option->m_choiceCount;
		current = static_cast<unsigned short>(current);
	}
	if (current != value)
	{
		option->m_value = high << 16 | value;
		Callback(i, 0);
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_Navigate, OutputRouting_Main);
	}
}

// moves the class selection panel (0 = show the selected class, 0x10 right, else left; arrived =
// jump to the end of the move), then the help text of the class and the event details
void PauseHandler::SetDifficulty(unsigned int move, bool arrived)
{
	char from[50];
	char to[50];
	const int selected = m_difficulty;
	if (move == 0)
	{
		if (selected == 3)
		{
			sprintf_s(from, sizeof(from), "%d_TO_%d_END", 3, 4);
		}
		else
		{
			sprintf_s(from, sizeof(from), "%d_TO_%d_START", selected + 1, selected + 2);
		}
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\DIFF_SELECT_PANEL"), Hash(from), Hash(from), PLAYBACK_LINEAR, true);
	}
	else
	{
		int first;
		int last;
		if (move == 0x10)
		{
			sprintf_s(from, sizeof(from), "%d_TO_%d_START", selected, selected + 1);
			first = m_difficulty;
			last = first;
		}
		else
		{
			sprintf_s(from, sizeof(from), "%d_TO_%d_START", selected + 2, selected + 1);
			last = m_difficulty;
			first = last + 2;
		}
		sprintf_s(to, sizeof(to), "%d_TO_%d_END", first, last + 1);
		if (arrived)
		{
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\DIFF_SELECT_PANEL"), Hash(to), Hash(to), PLAYBACK_LINEAR, true);
		}
		else
		{
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\DIFF_SELECT_PANEL"), Hash(from), Hash(to), PLAYBACK_LINEAR, true);
		}
	}
	EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ShowObject(Hash("DIFFICULTY_SELECT\\HILITE"), true);
	unsigned int help[8];
	help[0] = Hash("HIGHLIGHT_GP_CCLASS");
	help[1] = Hash("HIGHLIGHT_GP_BCLASS");
	help[2] = Hash("HIGHLIGHT_GP_ACLASS");
	help[3] = Hash("HIGHLIGHT_GP_ASCLASS");
	help[4] = Hash("HIGHLIGHT_WT_CCLASS_NO_AI");
	help[5] = Hash("HIGHLIGHT_WT_BCLASS_NO_AI");
	help[6] = Hash("HIGHLIGHT_WT_ACLASS_NO_AI");
	help[7] = Hash("HIGHLIGHT_WT_SCLASS_NO_AI");
	cButtonBar* const bar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
	bar->SetText(Hash("HEADER"), 0, false, 2, false, "{A}", Hash("SELECT"), "{B}", Hash("BACK"), 0);
	// (with only human racers the "no AI" texts, four entries on)
	int index = m_difficulty;
	if (RaceHandler::m_iNumActiveRacers == RaceHandler::GetNumHumanRacers())
	{
		index += 4;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetHelpText(help[index], Hash("DIFFICULTY_SELECT"));
	DisplayInfo();
}

// the class panel's touch areas (no calibration) pick a class (again: confirm), the tilt calibration
// pop-up's three choices play their press and close it
void PauseMenu::TouchMenu_AreaPressed(unsigned int area)
{
	if (m_state != PauseMenuState_Open)
	{
		return;
	}
	if (m_tiltCalibrating == 0)
	{
		PauseHandler* const handler = m_pHandler;
		const char allStar = g_ASNProfile->m_allStarClass;
		handler->m_difficultyPressed = 0;
		if ((allStar != 0 ? 3u : 2u) < area)
		{
			return;
		}
		if (area == handler->m_difficulty)
		{
			handler->m_difficultyPressed = 1;
			return;
		}
		handler->m_difficulty = area;
		handler->SetDifficulty(0, false);
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_Navigate, OutputRouting_Main);
		return;
	}
	if (area == kTilt_Cancel)
	{
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hash("TILT_CALIBRATION\\OPTION_CANCEL"),
			Hash("PRESS_START"), Hash("PRESS_END"), PLAYBACK_LINEAR, true);
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_Back, OutputRouting_Main);
		m_tiltChoice = kTilt_Cancel;
	}
	else
	{
		switch (area)
		{
		case kTilt_SetLeft:
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hash("TILT_CALIBRATION\\OPTION_SET_LEFT"),
				Hash("PRESS_START"), Hash("PRESS_END"), PLAYBACK_LINEAR, true);
			break;
		case kTilt_SetRight:
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hash("TILT_CALIBRATION\\OPTION_SET_RIGHT"),
				Hash("PRESS_START"), Hash("PRESS_END"), PLAYBACK_LINEAR, true);
			break;
		}
		if (g_pTouchScreenDevice != 0)
		{
			g_pTouchScreenDevice->CalibrateTilt();
		}
		cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
		m_tiltChoice = area;
	}
	m_tiltPressed = 1;
	Awaken();
}

// acts on a platform pause request, opens the pause for a racer holding pause (or the audio debug
// menu), runs the open menu and the class selection panel (left / right / confirm restarts the
// event in the new class / back), plays the pause sound after a short delay and handles the audio
// debug menu's requests
void PauseHandler::Update()
{
	PauseHandler_PauseTest();  // not in the original: a test run's pause key (SART_PAUSETEST)
	if (m_requestPending != 0)
	{
		Racer* const racer = RaceHandler::GetCar(m_requestRacer);
		if (racer != 0)
		{
			if (CanRacerPause(racer) != 0)
			{
				StartPause(m_requestRacer, m_requestTakeFocus, m_requestOpenMenu);
				if (m_requestFocus != 8)
				{
					m_savedFocus = m_requestFocus;
				}
				m_requestPending = 0;
			}
			else if (EmSumoToolManager::ms_pSE_RTTI_SINGLETON == 0 || ToolSceneManager()->IsSceneCreated(Hash("COUNTDOWN")) == 0)
			{
				m_requestPending = 0;
			}
		}
	}
	if (m_forced == 0 && m_pActiveMenu == 0 && g_AudioDebugMenu.m_request != AudioDebugMenu::kRequest_Open)
	{
		const int racer = GetPausingRacer();
		if (racer < 0)
		{
			return;
		}
		if (GameManager::ms_pSE_RTTI_SINGLETON->m_audioDebug != 0)
		{
			g_AudioDebugMenu.Reset();
			g_AudioDebugMenu.m_request = AudioDebugMenu::kRequest_Open;
			g_AudioDebugMenu.m_pad = racer;
			StopTheClock();
			return;
		}
		StartPause(racer, 1, 0);
		const int mode = GetGameMode();
		PauseMenu* menu;
		if (mode == eGameMode_PartyPlay)
		{
			menu = Network_IsNetworkGame() ? m_pModeMenus[1] : m_pModeMenus[2];
		}
		else
		{
			menu = m_pModeMenus[mode];
		}
		menu->Init(this, 0, true, true, false, 0);

		return;
	}
	if (PartyManager::IsInitialised() != 0)
	{
		const unsigned int member = PartyManager::GetPadIndexByCount(m_racer);
		if (PartyManager::HasMemberPadTypeChanged(member) != 0)
		{
			PartyManager::UpdateMemberPadType(member);
			Racer* const racer = RaceHandler::GetCar(m_racer);
			if (racer != 0)
			{
				ShowControllerConfig(racer);
			}
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->RefreshButtonPrompts(member, 0xFFFFFFFF);
		}
	}
	if (m_pActiveMenu == 0)
	{
		EndPauseImmediately(1, 1);
	}
	else
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->UpdateControllers(1, true);
		m_pActiveMenu->Update();
	}
	if (m_racer == -1 || (Network_IsNetworkGame() && RaceHandler::m_iNumActiveRacers == RaceHandler::m_iNumFinishers))
	{
		EndPauseImmediately(1, 1);
		return;
	}
	if (m_forced != 0)
	{
		return;
	}
	if (m_step != 1 || GetGameMode() == eGameMode_Online || GetGameMode() == eGameMode_TimeAttack)
	{
		// the class panel going away: once its animation is over the scene goes and the menu wakes
		if (m_difficultyAnimDone != 0)
		{
			if (ToolSceneManager()->IsObjectAnimFinished(Hash("DIFFICULTY_SELECT\\MAINGROUP")) != 0)
			{
				if (ToolSceneManager()->IsSceneCreated(Hash("DIFFICULTY_SELECT")) != 0)
				{
					ToolSceneManager()->KillScene(Hash("DIFFICULTY_SELECT"));
				}
				if (m_pActiveMenu != 0)
				{
					m_pActiveMenu->Awaken();
				}
				m_difficultyAnimDone = 0;
			}
		}
	}
	else
	{
		bool ready = false;
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("DIFFICULTY_SELECT\\MAINGROUP")) != 0)
		{
			if (ToolSceneManager()->IsObjectAnimFinished(Hash("DIFFICULTY_SELECT\\DIFF_SELECT_PANEL")) != 0)
			{
				if (m_difficultyAnimDone == 0)
				{
					m_difficultyAnimDone = 1;
				}
				else
				{
					ready = true;
				}
			}
		}
		if (ready || m_difficultyAnimDone != 0)
		{
			const unsigned int buttons =
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(static_cast<unsigned int>(RaceHandler::GetCar(m_racer)->m_control));
			unsigned int move = 0;
			unsigned int selected = m_difficulty;
			if ((buttons & cFrontEndManager::Button_Left) != 0)
			{
				if (selected != 0)
				{
					selected = selected - 1;
					move = 8;
				}
			}
			else if ((buttons & cFrontEndManager::Button_Right) != 0)
			{
				const unsigned int classes = g_ASNProfile != 0 ? (g_ASNProfile->m_allStarClass != 0 ? 3 : 2) : 3;
				if (selected < classes)
				{
					selected = selected + 1 < classes ? selected + 1 : classes;
					move = 0x10;
				}
			}
			else if ((buttons & cFrontEndManager::Button_Accept) != 0)
			{
				if (g_ASNProfile != 0)
				{
					g_ASNProfile->m_difficulty = selected;
				}
				g_GameConfig.m_difficulty = selected;
				g_GameConfig.m_aiDifficulty = selected;
				EndPauseImmediately(0, 0);
				if (Network_IsNetworkGame())
				{
					return;
				}
				if (GetGameMode() == eGameMode_GrandPrix)
				{
					RestartGP(0);
				}
				else
				{
					RaceHandler::RestartRace();
				}
			}
			else if ((buttons & cFrontEndManager::Button_Cancel) != 0)
			{
				ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\MAINGROUP"), Hash("ON"),
					Hash("OFF"), PLAYBACK_LINEAR, false);
				m_difficultyAnimDone = 1;
				m_step = 0;
			}
			if (move != 0)
			{
				m_difficulty = selected;
				SetDifficulty(move, false);
				cFrontEndScene::PlaySound(cFrontEndScene::kSound_Navigate, OutputRouting_Main);
			}
		}
	}
	HandlePause();
	if (m_fadeSoundPlayed == 0)
	{
		m_fadeTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_time + m_fadeTime;
		if (m_fadeDelay <= m_fadeTime)
		{
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_TileLargeOn, OutputRouting_Main);
			m_fadeSoundPlayed = 1;
		}
	}
	if (GameManager::ms_pSE_RTTI_SINGLETON->m_audioDebug != 0 && g_AudioDebugMenu.m_request == AudioDebugMenu::kRequest_Open)
	{
		g_AudioDebugMenu.UpdateMenu(SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime);
	}
	if (g_AudioDebugMenu.m_request == AudioDebugMenu::kRequest_PauseMenu)
	{
		// the audio debug menu closed into the pause menu
		StartPause(g_AudioDebugMenu.m_pad, 1, 0);
		const int mode = GetGameMode();
		PauseMenu* menu;
		if (mode == eGameMode_PartyPlay)
		{
			menu = Network_IsNetworkGame() ? m_pModeMenus[1] : m_pModeMenus[2];
		}
		else
		{
			menu = m_pModeMenus[mode];
		}
		menu->Init(this, 0, true, true, true, 0);

		g_AudioDebugMenu.Reset();
	}
	else if (g_AudioDebugMenu.m_request == AudioDebugMenu::kRequest_Exit)
	{
		StartTheClock();
		g_AudioDebugMenu.Reset();
	}
}

// RESTART / RESTART_CUP: a network game just drops the pause; party games (and mode 4) restart at
// once; otherwise the class selection opens (the mode's panel, the all star class only once it is
// unlocked, four touch areas) on the class the profile last chose
void PauseHandler::RestartRace(void*)
{
	if (Network_IsNetworkGame())
	{
		EndPauseImmediately(0, 0);
		return;
	}
	if (GetGameMode() == eGameMode_TimeAttack || GetGameMode() == eGameMode_PartyPlay)
	{
		EndPauseImmediately(0, 1);
		RaceHandler::RestartRace();
		return;
	}
	m_step = 1;
	if (ToolSceneManager()->IsSceneCreated(Hash("DIFFICULTY_SELECT")) == 0)
	{
		ToolSceneManager()->CreateScene(Hash("DIFFICULTY_SELECT"), true, GetPauseRenderList());
	}
	m_difficulty = 0;
	if (g_ASNProfile != 0)
	{
		m_difficulty = g_ASNProfile->m_difficulty;
	}
	ToolSceneManager()->HideObject(Hash("DIFFICULTY_SELECT\\GRAND_PRIX_PANEL"), true);
	ToolSceneManager()->HideObject(Hash("DIFFICULTY_SELECT\\PARTY_PANEL"), true);
	ToolSceneManager()->HideObject(Hash("DIFFICULTY_SELECT\\WORLD_TOUR_PANEL"), true);
	switch (GetGameMode())
	{
	case eGameMode_WorldTour:
		ToolSceneManager()->ShowObject(Hash("DIFFICULTY_SELECT\\WORLD_TOUR_PANEL"), true);
		break;
	case eGameMode_PartyPlay:
		ToolSceneManager()->ShowObject(Hash("DIFFICULTY_SELECT\\PARTY_PANEL"), true);
		break;
	case eGameMode_GrandPrix:
		ToolSceneManager()->ShowObject(Hash("DIFFICULTY_SELECT\\GRAND_PRIX_PANEL"), true);
		break;
	}
	ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
	if (g_ASNProfile != 0 && g_ASNProfile->m_allStarClass == 0)
	{
		// three classes only
		ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\DIFF_SELECT_POS"), Hash("3_OPTIONS"), Hash("3_OPTIONS"), PLAYBACK_LINEAR, true);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\STARS_GROUP"), Hash("3_OPTIONS"),
			Hash("3_OPTIONS"), PLAYBACK_LINEAR, false);
		ToolSceneManager()->HideObject(Hash("DIFFICULTY_SELECT\\4_SELECT_ALL_STAR_CLASS"), true);
		ToolSceneManager()->HideObject(Hash("DIFFICULTY_SELECT\\STAR_4_MOVE"), true);
	}
	ToolSceneManager()->HideObject(Hash("DIFFICULTY_SELECT\\HILITE"), true);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("DIFFICULTY_SELECT\\C_BUTTON_SELECT"), 0,
		::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("DIFFICULTY_SELECT\\B_BUTTON_SELECT"), 1,
		::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("DIFFICULTY_SELECT\\A_BUTTON_SELECT"), 2,
		::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("DIFFICULTY_SELECT\\ALL_STAR_BUTTON_SELECT"), 3,
		::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->m_pListener = m_pActiveMenu;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Start();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = m_pActiveMenu;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
	SetDifficulty(0x10, true);
	m_difficultyAnimDone = 0;
	DisplayInfo();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, RaceHandler::m_pWorld->m_pCameraManager->m_renderList, 0);
}

// the settings menus (controller, display, audio and the options menu over them) and the pause
// menu of each kind of game: resume, restart (asks first), options and quit (asks first)
PauseHandler::PauseHandler()
	: m_controllerLayout(5), m_difficulty(0), m_racer(-1), m_forced(0), m_menuOpened(1), m_difficultyPressed(0), m_step(0),
	m_difficultyAnimDone(0), m_savedFocus(8), m_fadeSoundPlayed(0), m_fadeLength(0.0f), m_fadeTime(0.0f), m_fadeDelay(0.0f)
{
	m_pActiveMenu = 0;
	m_requestPending = 0;
	m_requestTakeFocus = 0;
	m_requestOpenMenu = 0;
	m_requestRacer = -1;
	m_requestFocus = 8;
	m_fadeDelay = 0.0f;
	m_fadeLength = 0.0f;
	m_fadeTime = 0.0f;

	// controller options
	m_controllerMenu.AddOption(&PauseHandler::ChangeTiltValue, HASH_IN_GAME_CONTROLS, 0, PauseMenuOptionType_Three, HASH_OPTIONS_CONTROLLERTYPE_DESC);        // IN_GAME_CONTROLS, OPTIONS_CONTROLLERTYPE_DESC
	m_controllerMenu.AddOption(&PauseHandler::ChangeInverseYValue, HASH_OPTIONS_INVERT_FLIGHT, 0, PauseMenuOptionType_Toggle, HASH_INVERT_Y_DESC);    // OPTIONS_INVERT_FLIGHT, INVERT_Y_DESC
	m_controllerMenu.AddOption(&PauseHandler::ChangeRumbleValue, HASH_RUMBLE, 0, PauseMenuOptionType_Toggle, HASH_RUMBLE_DESC);      // RUMBLE, RUMBLE_DESC
	m_controllerMenu.AddOption(&PauseHandler::ChangeStuntInverse, HASH_OPTIONS_INVERT_STUNTS, 0, PauseMenuOptionType_Toggle, HASH_INVERT_STUNT_DESC);     // OPTIONS_INVERT_STUNTS, INVERT_STUNT_DESC
	m_controllerMenu.AddOption(&PauseHandler::ChangeFlightAssist, HASH_FLIGHT_ASSIST, 0, PauseMenuOptionType_Toggle, HASH_FLIGHT_ASSIST_DESC);
	m_controllerMenu.AddOption(&PauseHandler::ChangeConfiguration, HASH_OPTIONS_CONTROLLERTYPE, 0, PauseMenuOptionType_Three, HASH_CONFIGURATION_DESC);    // OPTIONS_CONTROLLERTYPE, CONFIGURATION_DESC
	m_controllerMenu.AddOption(&PauseHandler::ChangeButtonPosition, HASH_BUTTON_POS, 0, PauseMenuOptionType_Three, HASH_BUTTON_POS_DESC);   // BUTTON_POS, BUTTON_POS_DESC
	m_controllerMenu.AddOption(&PauseHandler::ChangePilotAid, HASH_STEERING_ASSIST, 0, PauseMenuOptionType_Three, HASH_STEERING_ASSIST_DESC);         // STEERING_ASSIST, STEERING_ASSIST_DESC
	m_tiltTexts[0] = HASH_CONTROLS_DEFAULT;        // CONTROLS_DEFAULT
	m_tiltTexts[1] = HASH_CONTROLS_TILT;        // CONTROLS_TILT
	m_tiltTexts[2] = HASH_CONTROLS_TOUCH;        // CONTROLS_TOUCH
	m_buttonPosTexts[0] = HASH_BUTTON_POS_HIGH;   // BUTTON_POS_HIGH
	m_buttonPosTexts[1] = HASH_BUTTON_POS_MEDIUM;
	m_buttonPosTexts[2] = HASH_BUTTON_POS_LOW;
	m_pilotAidTexts[0] = HASH_STEERING_NONE;    // STEERING_NONE
	m_pilotAidTexts[1] = HASH_CONTROLS_DEFAULT;    // CONTROLS_DEFAULT
	m_pilotAidTexts[2] = HASH_STEERING_EXTRA;    // STEERING_EXTRA
	for (unsigned int i = 0; i < m_controllerMenu.m_numOptions; ++i)
	{
		if (m_controllerMenu.m_options[i].m_hash == HASH_IN_GAME_CONTROLS)
		{
			m_controllerMenu.m_options[i].m_pChoiceTexts = m_tiltTexts;
			m_controllerMenu.m_options[i].m_numChoices = 3;
			break;
		}
	}
	for (unsigned int i = 0; i < m_controllerMenu.m_numOptions; ++i)
	{
		if (m_controllerMenu.m_options[i].m_hash == HASH_BUTTON_POS)
		{
			m_controllerMenu.m_options[i].m_pChoiceTexts = m_buttonPosTexts;
			m_controllerMenu.m_options[i].m_numChoices = 3;
			break;
		}
	}
	for (unsigned int i = 0; i < m_controllerMenu.m_numOptions; ++i)
	{
		if (m_controllerMenu.m_options[i].m_hash == HASH_STEERING_ASSIST)
		{
			m_controllerMenu.m_options[i].m_pChoiceTexts = m_pilotAidTexts;
			m_controllerMenu.m_options[i].m_numChoices = 3;
			break;
		}
	}
	m_configurationTexts[0] = HASH_CONTROLS_DEFAULT;   // CONTROLS_DEFAULT
	m_configurationTexts[1] = HASH_CONTROLS_ADVANCED;   // CONTROLS_ADVANCED
	for (unsigned int i = 0; i < m_controllerMenu.m_numOptions; ++i)
	{
		if (m_controllerMenu.m_options[i].m_hash == HASH_OPTIONS_CONTROLLERTYPE)
		{
			m_controllerMenu.m_options[i].m_pChoiceTexts = m_configurationTexts;
			m_controllerMenu.m_options[i].m_numChoices = 2;
			break;
		}
	}
	m_controllerMenu.m_initCallback = &PauseHandler::OnControllerOptionInit;
	m_controllerMenu.m_exitCallback = &PauseHandler::OnControllerOptionExit;
	m_controllerMenu.m_saveOnRelease = 1;
	m_controllerMenu.m_primaryGoesBack = 1;
	m_controllerMenu.m_isSubMenu = 1;

	// audio options
	m_audioMenu.AddOption(&PauseHandler::ChangeSoundEffectVolume, kOption_SoundEffects, 100, PauseMenuOptionType_Slider, HASH_SOUND_EFFECTS_DESC);   // SOUND_EFFECTS_DESC
	m_audioMenu.AddOption(&PauseHandler::ChangeMusicVolume, HASH_MUSIC, 100, PauseMenuOptionType_Slider, HASH_MUSIC_DESC);         // MUSIC, MUSIC_DESC
	m_audioMenu.AddOption(&PauseHandler::ChangeVoiceVolume, HASH_VOICE, 100, PauseMenuOptionType_Slider, HASH_VOICE_DESC);         // VOICE, VOICE_DESC
	m_audioMenu.AddOption(&PauseHandler::ChangeCrowdVolume, HASH_CROWD, 100, PauseMenuOptionType_Slider, HASH_CROWD_DESC);         // CROWD, CROWD_DESC
	m_audioMenu.AddOption(&PauseHandler::ChangeMicrophoneEnabled, HASH_MICROPHONE_ENABLED, 1, PauseMenuOptionType_Toggle, HASH_MICROPHONE_ENABLED_DESC);     // MICROPHONE_ENABLED(_DESC)
	m_audioMenu.AddOption(&PauseHandler::ChangeMicrophoneVolume, HASH_MICROPHONE_VOLUME, 100, PauseMenuOptionType_Slider, HASH_MICROPHONE_VOLUME_DESC);    // MICROPHONE_VOLUME(_DESC)
	m_audioMenu.AddOption(&PauseHandler::ChangePushToTalk, HASH_PUSH_TO_TALK, 1, PauseMenuOptionType_Toggle, HASH_PUSH_TO_TALK);            // PUSH_TO_TALK
	m_audioMenu.m_initCallback = &PauseHandler::OnAudioOptionInit;
	m_audioMenu.m_exitCallback = &PauseHandler::OnAudioOptionExit;
	m_audioMenu.m_saveOnRelease = 1;
	m_audioMenu.m_primaryGoesBack = 1;

	// display options
	m_displayMenu.AddOption(&PauseHandler::ChangeGamma, HASH_GAMMA, 100, PauseMenuOptionType_Slider, HASH_GAMMA_DESC);             // GAMMA, GAMMA_DESC
	m_displayMenu.m_initCallback = &PauseHandler::OnDisplayOptionInit;
	m_displayMenu.m_exitCallback = &PauseHandler::OnDisplayOptionExit;
	m_displayMenu.m_saveOnRelease = 1;
	m_displayMenu.m_primaryGoesBack = 1;

	m_optionsMenu.AddOption(DESC_Text_Control_Options, &m_controllerMenu, DESC_Text_Control_Options_Info);
	m_optionsMenu.AddOption(HASH_AUDIO, &m_audioMenu, HASH_AUDIO_OPTIONS_DESC);                                                    // AUDIO, AUDIO_OPTIONS_DESC

	m_raceMenu.AddOption(&PauseHandler::EndPause, HASH_RESUME, 0, PauseMenuOptionType_Action, HASH_RESUME_DESC);                     // RESUME, RESUME_DESC
	m_raceMenu.AddOption(&PauseHandler::RestartRace, HASH_RESTART, 0, PauseMenuOptionType_SubMenu, HASH_RESTART_DESC);                 // RESTART, RESTART_DESC
	m_raceMenu.AddOption(HASH_OPTIONS, &m_optionsMenu, HASH_OPTIONS_DESC);                                                     // OPTIONS, OPTIONS_DESC
	m_raceMenu.AddOption(&PauseHandler::QuitRace, HASH_QUIT_GAME, 0, PauseMenuOptionType_SubMenu, HASH_QUIT_DESC);                    // QUIT_GAME, QUIT_DESC
	m_raceMenu.m_options[1].m_needsConfirm = 1;
	m_raceMenu.m_options[1].m_confirmText = Hash("kRESTART");
	m_raceMenu.m_options[3].m_needsConfirm = 1;
	m_raceMenu.m_options[3].m_confirmText = Hash("kQUIT");
	m_raceMenu.m_canUnpause = 1;

	m_cupMenu.AddOption(&PauseHandler::EndPause, HASH_RESUME, 0, PauseMenuOptionType_Action, HASH_RESUME_DESC);
	m_cupMenu.AddOption(&PauseHandler::RestartRace, HASH_RESTART_CUP, 0, PauseMenuOptionType_SubMenu, HASH_RESTART_CUP_DESC);
	m_cupMenu.AddOption(HASH_OPTIONS, &m_optionsMenu, HASH_OPTIONS_DESC);
	m_cupMenu.AddOption(&PauseHandler::QuitRace, HASH_QUIT_GAME, 0, PauseMenuOptionType_SubMenu, HASH_QUIT_DESC);
	m_cupMenu.m_options[1].m_needsConfirm = 1;
	m_cupMenu.m_options[1].m_confirmText = Hash("kRESTART_GP");
	m_cupMenu.m_options[3].m_needsConfirm = 1;
	m_cupMenu.m_options[3].m_confirmText = Hash("kQUIT");
	m_cupMenu.m_canUnpause = 1;

	m_networkMenu.AddOption(&PauseHandler::EndPause, HASH_RESUME, 0, PauseMenuOptionType_Action, HASH_RESUME_DESC);
	m_networkMenu.AddOption(HASH_OPTIONS, &m_optionsMenu, HASH_OPTIONS_DESC);
	m_networkMenu.AddOption(&PauseHandler::QuitRace, HASH_QUIT_GAME, 0, PauseMenuOptionType_SubMenu, HASH_QUIT_DESC);
	m_networkMenu.m_options[2].m_needsConfirm = 1;
	m_networkMenu.m_options[2].m_confirmText = Hash("kQUIT");
	m_networkMenu.m_canUnpause = 1;

	m_partyMenu.AddOption(&PauseHandler::EndPause, HASH_RESUME, 0, PauseMenuOptionType_Action, HASH_RESUME_DESC);
	m_partyMenu.AddOption(HASH_OPTIONS, &m_optionsMenu, HASH_OPTIONS_DESC);
	m_partyMenu.AddOption(&PauseHandler::RestartRace, HASH_RESTART, 0, PauseMenuOptionType_SubMenu, HASH_RESTART_DESC);
	m_partyMenu.AddOption(&PauseHandler::QuitRace, HASH_QUIT_GAME, 0, PauseMenuOptionType_SubMenu, HASH_QUIT_DESC);
	m_partyMenu.m_options[2].m_needsConfirm = 1;
	m_partyMenu.m_options[2].m_confirmText = Hash("kRESTART");
	m_partyMenu.m_options[3].m_needsConfirm = 1;
	m_partyMenu.m_options[3].m_confirmText = Hash("kQUIT");
	m_partyMenu.m_canUnpause = 1;

	m_timeTrialMenu.AddOption(&PauseHandler::EndPause, HASH_RESUME, 0, PauseMenuOptionType_Action, HASH_RESUME_DESC);
	m_timeTrialMenu.AddOption(&PauseHandler::RestartRace, HASH_RESTART, 0, PauseMenuOptionType_SubMenu, HASH_RESTART_DESC);
	m_timeTrialMenu.AddOption(HASH_OPTIONS, &m_optionsMenu, HASH_OPTIONS_DESC);
	m_timeTrialMenu.AddOption(&PauseHandler::TimeTrialEnd, HASH_END_SESSION, 0, PauseMenuOptionType_SubMenu, HASH_END_SESSION_DESC);
	m_timeTrialMenu.m_options[1].m_needsConfirm = 1;
	m_timeTrialMenu.m_options[1].m_confirmText = Hash("kRESTART");
	m_timeTrialMenu.m_options[3].m_needsConfirm = 1;
	m_timeTrialMenu.m_options[3].m_confirmText = Hash("kEND_SESSION");
	m_timeTrialMenu.m_canUnpause = 1;

	m_pModeMenus[0] = &m_raceMenu;
	m_pModeMenus[1] = &m_networkMenu;
	m_pModeMenus[2] = &m_partyMenu;
	m_pModeMenus[3] = &m_raceMenu;
	m_pModeMenus[4] = &m_timeTrialMenu;
	m_pModeMenus[5] = &m_cupMenu;

	m_pSubTitle = new CSizedStringGen(64);
	for (int i = 0; i < 2; ++i)
	{
		m_pPanelTexts[i] = new CSizedStringGen(64);
	}
	m_audioPaused = 0;
}
