#include "AudioDebugMenu.h"
#include "SeCore/Common/SeDebugRenderManager.h"
#include "VehicleAudioPlaneTweaks.h"
#include "VehicleAudioBoatTweaks.h"
#include "VehicleAudioCarTweaks.h"
#include "SlInput/Common/SlInputDevice.h"
#include "SlInput/Common/SlInputDevices.h"
#include "SlInput/Common/SlInput.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlCore/Common/SlColourStatic.h"
#include "SlCore/Common/SlStringT.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "Racer.h"
#include "World.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "DopplerCalcuator.h"
#include "AudioDistanceBaseMixing.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Audio_Occlusion.h"
#include "VehicleAudioTweaks.h"
#include <stdio.h>
#include <xmmintrin.h>

namespace
{
	const int kMenuChannel = 10;
}

int AudioDebugMenu::m_ResponseTime = -1;  // 0x00BA2DFC
float m_ftMenuScale = 1.0f;  // 0x00BA2EBC
// the screen rows of the tables' lines, a line apart (each table counts on from its counter)
float fYStep = 18.0f;  // 0x00BA2F10
float fX = 350.0f;  // 0x00BA2F14
float fY = 200.0f;  // 0x00BA2F18
extern const char* VolumeRTCPS[9] = {
	"Character_Voice_Volume", "Frontend_SFX_Volume", "Global_Ambience_Volume", "Local_Ambience_Volume",
	"Music_Volume", "Surfaces_Volume", "TrackFurniture_Volume", "Vehicle_Volume",
	"Weapons_Volume"
};  // 0x00BA2F1C
// the values the line tables below change
float fTwkx = 100.0f;  // 0x00BA2F40
float fDopplerOffOn = 1.0f;  // 0x00BA2F44
float fMaxSpeedConstant = 340.0f;  // 0x00BA2F48
float fFrameSkip = 4.0f;  // 0x00BA2F50
float fSmoothing = 0.005f;  // 0x00BA2F54
float fOcclusionOnOff = 1.0f;  // 0x00BA2F58
int sdmy;  // 0x00C51F7C
int twkdmy;  // 0x00C51F80
int twkdmyl;  // 0x00C51F84
int twkdmy2;  // 0x00C51F8C
int AudioDistanceBaseMixing::m_bDrawValues;  // 0x00C4E838
float fListeners[4];  // 0x00C51F6C
float fAllAi;  // 0x00C51F88
float fDrawEventsToScreen;  // 0x00C51F90
float fDistanceMixing;  // 0x00C51F94
float fToggleRumble;  // 0x00C51F98
float bShakey;  // 0x00C51F9C

// pages 1 and 7 draw nothing
static void AudioDebugMenu_RenderNone(AudioDebugMenu*)
{
}

struct AudioDebugMenuPage
{
	float m_fX; // +0x00
	float m_fY; // +0x04 the screen row
	int m_id; // +0x08
	const char* m_pszName; // +0x0C
	unsigned int m_unknown10;
	void (*m_render)(AudioDebugMenu* menu); // +0x14
	void (*m_update)(AudioDebugMenu* menu, float elapsed, int action); // +0x18
	void (*m_onSelect)(AudioDebugMenu* menu); // +0x1C
};
void InitTweaksOtions(AudioDebugMenu* menu);
void RenderTweaksOption(AudioDebugMenu* menu);
void RenderMainMenu(AudioDebugMenu* menu);
void RenderVolumeMenu(AudioDebugMenu* menu);
void UpdateTweaksOption(AudioDebugMenu* menu, float, int action);
void UpdateMainMenu(AudioDebugMenu* menu, float, int action);
void UpdateGenericOption(AudioDebugMenu* menu, float, int);
void UpdateVolumeMenu(AudioDebugMenu* menu, float, int action);

// a line of a value page: its value (none for a heading) and the limits and step it changes by
struct AudioDebugMenuLine
{
	float m_fX; // +0x00
	float m_fY; // +0x04 the screen row
	const char* m_pszName; // +0x08
	void (*m_onChange)(); // +0x0C
	float* m_pValue; // +0x10
	float m_min; // +0x14
	float m_max; // +0x18
	float m_step; // +0x1C
};

// the value page being shown: its line table, the selected line and the number of lines
// (the type name is a guess; the object is the console's TweakData)
struct AudioDebugMenuTweakData
{
	AudioDebugMenuTweakData()
		: m_pLines(0),
		m_currentLine(0)
	{
	}

	~AudioDebugMenuTweakData()
	{
	}

	AudioDebugMenuLine* m_pLines; // +0x00
	int m_currentLine; // +0x04
	int m_lineCount; // +0x08
};

AudioDebugMenuPage Audio_menu[8] = {
	{ 0.0f, sdmy * fYStep, 0, "Audio Debug Menu", 0, RenderMainMenu, UpdateMainMenu, 0 },
	{ 0.0f, ++sdmy * fYStep, 1, "Continue to Pause Menu", 0, AudioDebugMenu_RenderNone, UpdateGenericOption, 0 },
	{ 0.0f, ++sdmy * fYStep, 2, "Set Volume Controls", 0, RenderVolumeMenu, UpdateVolumeMenu, 0 },
	{ 0.0f, ++sdmy * fYStep, 3, "Tweaks", 0, RenderTweaksOption, UpdateTweaksOption, InitTweaksOtions },
	{ 0.0f, ++sdmy * fYStep, 4, "Listener", 0, RenderTweaksOption, UpdateTweaksOption, InitTweaksOtions },
	{ 0.0f, ++sdmy * fYStep, 5, "Doppler", 0, RenderTweaksOption, UpdateTweaksOption, InitTweaksOtions },
	{ 0.0f, ++sdmy * fYStep, 6, "Additional", 0, RenderTweaksOption, UpdateTweaksOption, InitTweaksOtions },
	{ 0.0f, ++sdmy * fYStep, 7, "Exit Menu", 0, AudioDebugMenu_RenderNone, UpdateGenericOption, 0 }
};  // 0x00BA2F78 (descriptive name)

AudioDebugMenuTweakData TweakData;  // 0x00C52060

// The line tables' rows: each line one line height below the last, counted by the table's line counter.
AudioDebugMenuLine Tweakables[41] = {
	{ 0.0f, twkdmy * fYStep, "General Tweaks", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++twkdmy * fYStep, "", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++twkdmy * fYStep, "Car Col Thresh Soft", 0, &g_CarTwks.m_softCollision, 0.0f, 100.0f, 0.1f },
	{ 0.0f, ++twkdmy * fYStep, "Car Col Thresh Med", 0, &g_CarTwks.m_hardCollision, 0.0f, 100.0f, 0.1f },
	{ 0.0f, ++twkdmy * fYStep, "Boat Col Thresh Soft", 0, &g_BtTwks.m_softCollision, 0.0f, 100.0f, 0.1f },
	{ 0.0f, ++twkdmy * fYStep, "Boat Col Thresh Med", 0, &g_BtTwks.m_hardCollision, 0.0f, 100.0f, 0.1f },
	{ 0.0f, ++twkdmy * fYStep, "Plane Col Thresh Soft", 0, &g_PlnTwks.m_softCollision, 0.0f, 100.0f, 0.1f },
	{ 0.0f, ++twkdmy * fYStep, "Plane Col Thresh Med", 0, &g_PlnTwks.m_mediumCollision, 0.0f, 100.0f, 0.1f },
	{ 0.0f, ++twkdmy * fYStep, "", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++twkdmy * fYStep, "Car Tweaks", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++twkdmy * fYStep, "", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++twkdmy * fYStep, "k_SIDE_SKID_THRESHOLD", 0, &g_CarTwks.m_sideSkidThreshold, 0.0f, 100.0f, 1.0f },
	{ 0.0f, ++twkdmy * fYStep, "k_FWD_SKID_THRESHOLD", 0, &g_CarTwks.m_fwdSkidThreshold, 0.0f, 100.0f, 1.0f },
	{ 0.0f, ++twkdmy * fYStep, "k_VALUE_MULTI", 0, &g_CarTwks.m_valueMulti, 0.0f, 100.0f, 0.1f },
	{ 0.0f, ++twkdmy * fYStep, "K_DRIFT_VOL_MULTI", 0, &g_CarTwks.m_driftVolMulti, 359.0f, 360.0f, 0.0f },
	{ 0.0f, ++twkdmy * fYStep, "K_SKID_VOL_MULTI", 0, &g_CarTwks.m_skidVolMulti, 0.0f, 1.0f, 0.01f },
	{ 0.0f, ++twkdmy * fYStep, "K_AUDIO_BOOST_MAX_SHIFT", 0, &g_CarTwks.m_audioBoostMaxShift, 0.0f, 100.0f, 1.0f },
	{ 0.0f, ++twkdmy * fYStep, "K_LIMITER_WAVE_FREQ", 0, &g_CarTwks.m_limiterWaveFreq, 0.0f, 1.0f, 0.0001f },
	{ 0.0f, ++twkdmy * fYStep, "K_LIMITER_RPM_MULTI", 0, &g_CarTwks.m_limiterRpmMulti, 0.0f, 1.0f, 0.01f },
	{ 0.0f, ++twkdmy * fYStep, "k_DRIFT_IN_OUT_TIME", 0, &g_CarTwks.m_driftInOutTime, 0.0f, 5.0f, 0.1f },
	{ 0.0f, ++twkdmy * fYStep, "K_FADE_TIME_MS", 0, &g_CarTwks.m_fadeTimeMs, 0.0f, 1000.0f, 5.0f },
	{ 0.0f, ++twkdmy * fYStep, "", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++twkdmy * fYStep, "Boat Tweaks", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++twkdmy * fYStep, "", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++twkdmy * fYStep, "k_ACCOUNT_FOR_SLIP", 0, &g_BtTwks.m_accountForSlip, 0.0f, 2500.0f, 50.0f },
	{ 0.0f, ++twkdmy * fYStep, "k_VALUE_MULTI", 0, &g_BtTwks.m_valueMulti, 0.0f, 100.0f, 1.0f },
	{ 0.0f, ++twkdmy * fYStep, "k_BOAT_MAX_SPEED", 0, &g_BtTwks.m_topSpeed, 0.0f, 100.0f, 1.0f },
	{ 0.0f, ++twkdmy * fYStep, "k_CELL_DEPTH_THRESHOLD", 0, &g_BtTwks.m_cellDepthThreshold, 0.0f, 1.0f, 0.01f },
	{ 0.0f, ++twkdmy * fYStep, "k_BIG_SPLASH_THRES", 0, &g_BtTwks.m_bigSplashThreshold, 0.0f, 1.0f, 0.01f },
	{ 0.0f, ++twkdmy * fYStep, "k_MED_SPLASH_THRES", 0, &g_BtTwks.m_mediumSplashThreshold, 0.0f, 1.0f, 0.01f },
	{ 0.0f, ++twkdmy * fYStep, "k_SMAL_SPLASH_THRES", 0, &g_BtTwks.m_smallSplashThreshold, 0.0f, 1.0f, 0.01f },
	{ 0.0f, ++twkdmy * fYStep, "k_MAX_AVRG_LOAD", 0, &g_BtTwks.m_maxAverageLoad, 0.0f, 1.0f, 0.01f },
	{ 0.0f, ++twkdmy * fYStep, "k_AT_REST_REVS", 0, &g_BtTwks.m_atRestRevs, 0.0f, 3000.0f, 50.0f },
	{ 0.0f, ++twkdmy * fYStep, "", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++twkdmy * fYStep, "Plane Tweaks", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++twkdmy * fYStep, "", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++twkdmy * fYStep, "k_VALUE_MULTI", 0, &g_PlnTwks.m_valueMulti, 0.0f, 100.0f, 1.0f },
	{ 0.0f, ++twkdmy * fYStep, "k_MAX_PLANE_LINEAR_VEL", 0, &g_PlnTwks.m_maxPlaneLinearVel, 0.0f, 100.0f, 1.0f },
	{ 0.0f, ++twkdmy * fYStep, "k_MAX_ANGULAR_VEL", 0, &g_PlnTwks.m_maxAngularVel, 0.0f, 100.0f, 0.1f },
	{ 0.0f, ++twkdmy * fYStep, "k_MAX_ANGULAR_VEL_RANGE", 0, &g_PlnTwks.m_maxAngularVelRange, 359.0f, 360.0f, 0.0f },
	{ 0.0f, ++twkdmy * fYStep, "k_MAX_PITCH_ROLL_MUL", 0, &g_PlnTwks.m_maxPitchRollMul, 0.0f, 30000.0f, 100.0f }
};  // 0x00BA3078
void ListenerCallBack();
void AllToAi();
AudioDebugMenuLine ListenerSettings[7] = {
	{ 0.0f, twkdmyl * fYStep, "Listener Settings", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++twkdmyl * fYStep, "", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++twkdmyl * fYStep, "Listener 0", ListenerCallBack, &fListeners[0], 0.0f, 1.0f, 1.0f },
	{ 0.0f, ++twkdmyl * fYStep, "Listener 1", ListenerCallBack, &fListeners[1], 0.0f, 1.0f, 1.0f },
	{ 0.0f, ++twkdmyl * fYStep, "Listener 2", ListenerCallBack, &fListeners[2], 0.0f, 1.0f, 1.0f },
	{ 0.0f, ++twkdmyl * fYStep, "Listener 3", ListenerCallBack, &fListeners[3], 0.0f, 1.0f, 1.0f },
	{ 0.0f, ++twkdmyl * fYStep, "Toggle ai control", AllToAi, &fAllAi, 0.0f, 1.0f, 1.0f }
};  // 0x00BA3598
void DopplerCallBack();
AudioDebugMenuLine DopplerSettings[6] = {
	{ 0.0f, twkdmyl * fYStep, "Doppler Settings", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++twkdmyl * fYStep, "", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++twkdmyl * fYStep, "On / Off", DopplerCallBack, &fDopplerOffOn, 0.0f, 1.0f, 1.0f },
	{ 0.0f, ++twkdmyl * fYStep, "Speed of Sound", DopplerCallBack, &fMaxSpeedConstant, 0.0f, 1000.0f, 1.0f },
	{ 0.0f, ++twkdmyl * fYStep, "PitchSmoothing", DopplerCallBack, &fSmoothing, 0.001f, 1.0f, 0.001f },
	{ 0.0f, ++twkdmyl * fYStep, "FrameSkip (optimisation)", DopplerCallBack, &fFrameSkip, 0.0f, 16.0f, 1.0f }
};  // 0x00BA3678
void AdditionalCallBack();
AudioDebugMenuLine AdditionalSettings[7] = {
	{ 0.0f, twkdmy2 * fYStep, "Additional Settings", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++twkdmy2 * fYStep, "", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++twkdmy2 * fYStep, "Draw Events to Screen On / Off", AdditionalCallBack, &fDrawEventsToScreen, 0.0f, 1.0f, 1.0f },
	{ 0.0f, ++twkdmy2 * fYStep, "Occlusion On / Off", AdditionalCallBack, &fOcclusionOnOff, 0.0f, 1.0f, 1.0f },
	{ 0.0f, ++twkdmy2 * fYStep, "Draw distance mixing On / Off", AdditionalCallBack, &fDistanceMixing, 0.0f, 1.0f, 1.0f },
	{ 0.0f, ++twkdmy2 * fYStep, "Start Shake", AdditionalCallBack, &fToggleRumble, 0.0f, 1.0f, 1.0f },
	{ 0.0f, ++twkdmy2 * fYStep, "Occlusion Strength", AdditionalCallBack, &AudioOcclusionManager::sfOcclusionStrength, 0.0f, 0.4f, 0.001f }
};  // 0x00BA3738

void AudioDebugMenu::RenderMenu()
{
	const unsigned int page = m_page;
	Audio_menu[page].m_render(this);
}

void AudioDebugMenu::Reset()
{
	m_pad = 0;
	m_page = kPage_Main;
	m_selectedPage = kPage_PauseMenu;
	m_request = kRequest_None;
	m_line = 0;
}

// nothing to free
AudioDebugMenu::~AudioDebugMenu()
{
}

// the main page: choosing a page opens it, the cursor wraps over the pages after the title
void UpdateMainMenu(AudioDebugMenu* menu, float, int action)
{
	switch (action)
	{
	case AudioDebugMenu::kAction_Select:
		if (menu->m_page != menu->m_selectedPage)
		{
			menu->m_page = menu->m_selectedPage;
			if (Audio_menu[menu->m_selectedPage].m_onSelect != 0)
			{
				Audio_menu[menu->m_selectedPage].m_onSelect(menu);
			}
		}
		break;
	case AudioDebugMenu::kAction_Back:
		menu->m_request = AudioDebugMenu::kRequest_Exit;
		break;
	case AudioDebugMenu::kAction_Up:
		--menu->m_selectedPage;
		break;
	case AudioDebugMenu::kAction_Down:
		++menu->m_selectedPage;
		break;
	}
	if (static_cast<int>(menu->m_selectedPage) > AudioDebugMenu::kPage_Exit)
	{
		menu->m_selectedPage = AudioDebugMenu::kPage_PauseMenu;
	}
	else if (static_cast<int>(menu->m_selectedPage) <AudioDebugMenu::kPage_PauseMenu)
	{
		menu->m_selectedPage = AudioDebugMenu::kPage_Exit;
	}
}

// The update of pages PauseMenu and Exit: it only posts the page's request
// (PauseMenu or Exit).
void UpdateGenericOption(AudioDebugMenu* menu, float, int)
{
	switch (Audio_menu[menu->m_page].m_id)
	{
	case AudioDebugMenu::kPage_PauseMenu:
		menu->m_request = AudioDebugMenu::kRequest_PauseMenu;
		break;
	case AudioDebugMenu::kPage_Exit:
		menu->m_request = AudioDebugMenu::kRequest_Exit;
		break;
	}
}

// the Listener page's switches as the active listener bits
void ListenerCallBack()
{
	unsigned int mask = fListeners[0] != 0.0f;
	if (fListeners[1] != 0.0f)
	{
		mask |= 2;
	}
	if (fListeners[2] != 0.0f)
	{
		mask |= 4;
	}
	if (fListeners[3] != 0.0f)
	{
		mask |= 8;
	}
	RaceHandler::m_pWorld->m_pAudioManager->m_activeListeners = mask;
	SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->SetActiveListeners(mask);
}

void InitListeners()
{
	const unsigned int mask = RaceHandler::m_pWorld->m_pAudioManager->m_activeListeners;
	fListeners[0] = (mask & 1) != 0 ? 1.0f : 0.0f;
	fListeners[1] = (mask & 2) != 0 ? 1.0f : 0.0f;
	fListeners[2] = (mask & 4) != 0 ? 1.0f : 0.0f;
	fListeners[3] = (mask & 8) != 0 ? 1.0f : 0.0f;
}

// "Toggle ai control": the first four racers
void AllToAi()
{
	for (int i = 0; i < 4; ++i)
	{
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace)
		{
			Racer* const racer = RaceHandler::m_ppCar[i];
			if (racer != 0)
			{
				if (fAllAi != 0.0f)
				{
					racer->SwitchToAIControl();
				}
				else
				{
					racer->SwitchToHumanControl();
				}
			}
		}
	}
}

void DopplerCallBack()
{
	DopplerCalcuator* const doppler = RaceHandler::m_pWorld->m_pAudioManager->m_pDoppler;
	if (doppler != 0)
	{
		doppler->SetActive(static_cast<unsigned int>(fDopplerOffOn));
		doppler->SetSpeedOfSound(fMaxSpeedConstant);
		doppler->SetSmoothing(fSmoothing);
		doppler->SetFrameSkip(static_cast<int>(fFrameSkip));
	}
}

void InitDopplerMenu()
{
	DopplerCalcuator* const doppler = RaceHandler::m_pWorld->m_pAudioManager->m_pDoppler;
	if (doppler != 0)
	{
		fMaxSpeedConstant = doppler->m_speedOfSound;
		fDopplerOffOn = static_cast<float>(doppler->GetActive());
		fFrameSkip = static_cast<float>(doppler->m_frameSkip);
		fSmoothing = doppler->m_smoothing;
	}
}

// the Additional page's switches; "Start Shake" fires when its value changes
void AdditionalCallBack()
{
	RaceHandler::m_pWorld->m_pAudioManager->m_debugEventsOn = static_cast<unsigned int>(fDrawEventsToScreen);
	RaceHandler::m_pWorld->m_pAudioManager->m_occlusionOn = static_cast<unsigned int>(fOcclusionOnOff);
	AudioDistanceBaseMixing::m_bDrawValues = static_cast<unsigned int>(fDistanceMixing);
	if (bShakey != fToggleRumble)
	{
		RaceHandler::ApplyEventCameraShake();
		bShakey = fToggleRumble;
	}
}

// a page of lines opens with the current values read back and its first line chosen
void InitTweaksOtions(AudioDebugMenu* menu)
{
	const int id = Audio_menu[menu->m_page].m_id;
	if (id == 4)
	{
		InitListeners();
		TweakData.m_pLines = ListenerSettings;
	}
	else
	{
		if (id == 3)
		{
			TweakData.m_pLines = Tweakables;
			TweakData.m_lineCount = 41;
			TweakData.m_currentLine = 0;
			return;
		}
		if (id == 5)
		{
			InitDopplerMenu();
			TweakData.m_pLines = DopplerSettings;
			TweakData.m_lineCount = 6;
			TweakData.m_currentLine = 0;
			return;
		}
		if (id != 6)
		{
			return;
		}
		fDrawEventsToScreen = static_cast<float>(RaceHandler::m_pWorld->m_pAudioManager->m_debugEventsOn);
		TweakData.m_pLines = AdditionalSettings;
	}
	TweakData.m_lineCount = 7;
	TweakData.m_currentLine = 0;
}

// back to the main page, a step down or up on the chosen line's value, or another line
void UpdateTweaksOption(AudioDebugMenu* menu, float, int action)
{
	switch (action)
	{
	case AudioDebugMenu::kAction_Back:
		menu->m_page = AudioDebugMenu::kPage_Main;
		menu->m_selectedPage = AudioDebugMenu::kPage_PauseMenu;
		break;
	case AudioDebugMenu::kAction_Decrease:
	{
		float* const value = TweakData.m_pLines[TweakData.m_currentLine].m_pValue;
		if (value != 0)
		{
			*value -= TweakData.m_pLines[TweakData.m_currentLine].m_step;
			const AudioDebugMenuLine& line = TweakData.m_pLines[TweakData.m_currentLine];
			*value = *value < line.m_min ? line.m_min : (*value > line.m_max ? line.m_max : *value);
			if (TweakData.m_pLines[TweakData.m_currentLine].m_onChange != 0)
			{
				TweakData.m_pLines[TweakData.m_currentLine].m_onChange();
			}
		}
		break;
	}
	case AudioDebugMenu::kAction_Increase:
	{
		float* const value = TweakData.m_pLines[TweakData.m_currentLine].m_pValue;
		if (value != 0)
		{
			*value += TweakData.m_pLines[TweakData.m_currentLine].m_step;
			const AudioDebugMenuLine& line = TweakData.m_pLines[TweakData.m_currentLine];
			*value = *value < line.m_min ? line.m_min : (*value > line.m_max ? line.m_max : *value);
			if (TweakData.m_pLines[TweakData.m_currentLine].m_onChange != 0)
			{
				TweakData.m_pLines[TweakData.m_currentLine].m_onChange();
			}
		}
		break;
	}
	case AudioDebugMenu::kAction_Up:
		--TweakData.m_currentLine;
		if (TweakData.m_currentLine < 0)
		{
			TweakData.m_currentLine = TweakData.m_lineCount - 1;
		}
		break;
	case AudioDebugMenu::kAction_Down:
		++TweakData.m_currentLine;
		if (TweakData.m_currentLine > TweakData.m_lineCount - 1)
		{
			TweakData.m_currentLine = 0;
		}
		break;
	}
}

// a text of the menu at (x, y)
void AudioDebugMenu::PrintText(SlColourRGBA colour, float x, float y, const char* text)
{
	const SlSimdMath::SlVector4 position = SlSimdMath::SlVec(x, y, 0.0f, 0.0f);
	SeDebugRenderManager::ms_pSE_RTTI_SINGLETON->Text2D(position, text, colour, 5, -1.0f, -1.0f);
}

// every volume line at half volume and enabled, then reset to the first page
AudioDebugMenu::AudioDebugMenu()
{
	for (int i = 0; i < 9; ++i)
	{
		m_volumes[i] = 0.5f;
		m_enabled[i] = 1;
	}
	Reset();
}

// the title and the pages, the chosen one in red
void RenderMainMenu(AudioDebugMenu* menu)
{
	menu->PrintText(SlColourStatic<SlColourRGBA>::YELLOW, Audio_menu[0].m_fX + fX,
		Audio_menu[0].m_fY + fY, Audio_menu[0].m_pszName);
	for (int i = 1; i < 8; ++i)
	{
		if (menu->m_selectedPage == static_cast<unsigned int>(i))
		{
			menu->PrintText(SlColourStatic<SlColourRGBA>::RED, Audio_menu[i].m_fX + fX,
				Audio_menu[i].m_fY * m_ftMenuScale + fY, Audio_menu[i].m_pszName);
		}
		else
		{
			menu->PrintText(SlColourStatic<SlColourRGBA>::YELLOW, Audio_menu[i].m_fX + fX,
				Audio_menu[i].m_fY * m_ftMenuScale + fY, Audio_menu[i].m_pszName);
		}
	}
}

// a line's name; with a value, the name is moved over to the column and the value goes first
void DrawOption(AudioDebugMenu* menu, int index, SlColourRGBA colour)
{
	if (TweakData.m_pLines[index].m_pValue != 0)
	{
		menu->PrintText(colour, fX + fTwkx + TweakData.m_pLines[index].m_fX,
			TweakData.m_pLines[index].m_fY * m_ftMenuScale + fY, TweakData.m_pLines[index].m_pszName);
		char buffer[128];
		sprintf_s(buffer, sizeof(buffer), "%2.3f", static_cast<double>(*TweakData.m_pLines[index].m_pValue));
		menu->PrintText(colour, TweakData.m_pLines[index].m_fX + fX,
			TweakData.m_pLines[index].m_fY * m_ftMenuScale + fY, buffer);
	}
	else
	{
		menu->PrintText(colour, TweakData.m_pLines[index].m_fX + fX,
			TweakData.m_pLines[index].m_fY * m_ftMenuScale + fY, TweakData.m_pLines[index].m_pszName);
	}
}

void RenderTweaksOption(AudioDebugMenu* menu)
{
	for (int i = 0; i < TweakData.m_lineCount; ++i)
	{
		if (TweakData.m_currentLine == i)
		{
			DrawOption(menu, i, SlColourStatic<SlColourRGBA>::RED);
		}
		else
		{
			DrawOption(menu, i, SlColourStatic<SlColourRGBA>::YELLOW);
		}
	}
}

int AudioDebugMenu::UpdateControls()
{
	static int time = 0;  // 0x00C5206C
	--time;
	int action = kAction_None;
	SlInputDevice* const device = SlInput::GetInputDevice(m_pad);
	if (device != 0)
	{
		if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_pressed & SlGamepadButton_DPadUp) != 0)
		{
			action = kAction_Up;
		}
		else if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_pressed & SlGamepadButton_DPadDown) != 0)
		{
			action = kAction_Down;
		}
		if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_pressed & SlGamepadButton_DPadLeft) != 0 ||
			(device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_held & SlGamepadButton_DPadLeft) != 0)
		{
			action = kAction_Decrease;
		}
		else if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_pressed & SlGamepadButton_DPadRight) != 0 ||
			(device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_held & SlGamepadButton_DPadRight) != 0)
		{
			action = kAction_Increase;
		}
		else if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_pressed & SlGamepadButton_A) != 0)
		{
			action = kAction_Select;
		}
		else if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_pressed & SlGamepadButton_B) != 0)
		{
			action = kAction_Back;
		}
	}
	if (time < 0 && action != kAction_None)
	{
		time = m_ResponseTime;
		return action;
	}
	return 0;
}

// the volume page: toggle, step or choose a line; every volume is clamped and goes to its RTPC
// Guessed: the names.
void UpdateVolumeMenu(AudioDebugMenu* menu, float, int action)
{
	static float volumeStep = 0.005f;  // 0x00BA3818
	switch (action)
	{
	case AudioDebugMenu::kAction_Select:
		menu->m_enabled[menu->m_line] = menu->m_enabled[menu->m_line] == 0;
		break;
	case AudioDebugMenu::kAction_Back:
		menu->m_page = AudioDebugMenu::kPage_Main;
		menu->m_selectedPage = AudioDebugMenu::kPage_PauseMenu;
		break;
	case AudioDebugMenu::kAction_Decrease:
		menu->m_volumes[menu->m_line] -= volumeStep;
		break;
	case AudioDebugMenu::kAction_Increase:
		menu->m_volumes[menu->m_line] += volumeStep;
		break;
	case AudioDebugMenu::kAction_Up:
		--menu->m_line;
		break;
	case AudioDebugMenu::kAction_Down:
		++menu->m_line;
		break;
	}
	int line = menu->m_line;
	if (line < 0)
	{
		line = 0;
	}
	else if (line > 8)
	{
		line = 8;
	}
	menu->m_line = line;
	for (int i = 0; i < 9; ++i)
	{
		menu->m_volumes[i] = menu->m_volumes[i] < 0.0f ? 0.0f : (menu->m_volumes[i] > 1.0f ? 1.0f : menu->m_volumes[i]);
		const SlStringT<char> name(VolumeRTCPS[i]);
		SlAudio_Wwise::SetRTPCValue(name.AsChar(), menu->m_volumes[i] * 100.0f, 0xFFFFFFFF);
	}
}

void DrawVolumeBar(SlColourRGBA colour, AudioDebugMenu*, float x, float y, float level)
{
	static float decibelRange = 96.3f;  // 0x00BA381C
	static float barBorder = 4.0f;  // 0x00BA3820
	static float barWidth = 400.0f;  // 0x00BA3824
	const float height = m_ftMenuScale * fYStep;
	const float width = barWidth;
	const Se_TRect<float> fill(x, y, width * level, height);
	const float border = barBorder;
	const SlSimdMath::SlVector4 corner = SlSimdMath::SlVec(x, y, 0.0f, 0.0f);
	const SlSimdMath::SlVector4 origin = SlSimdMath::SlVec(x, y, 0.0f, 0.0f);
	const Se_TRect<float> outline(origin.X() - border, corner.Y() - border, width + border * 2.0f, height + border * 2.0f);
	SeDebugRenderManager* debug = SeDebugRenderManager::ms_pSE_RTTI_SINGLETON;
	debug->Rect2D(fill, colour);
	debug = SeDebugRenderManager::ms_pSE_RTTI_SINGLETON;
	debug->RectLine2D(outline, colour);
	char text[128];
	const float range = decibelRange;
	const float decibels = (range + range) * level - range;
	sprintf_s(text, sizeof(text), "%2.3f %s", static_cast<double>(decibels), " db");
	SlColourRGBA white = SlColourStatic<SlColourRGBA>::WHITE;
	const SlSimdMath::SlVector4 position = SlSimdMath::SlVec(width * level + x, y, 0.0f, 0.0f);
	debug = SeDebugRenderManager::ms_pSE_RTTI_SINGLETON;
	debug->Text2D(position, text, white, 5, -1.0f, -1.0f);
}

// the title, then each volume's name and bar
void RenderVolumeMenu(AudioDebugMenu* menu)
{
	static float barX = 90.0f;  // 0x00BA3828
	static float rowScale = 25.0f;  // 0x00BA382C
	menu->PrintText(SlColourStatic<SlColourRGBA>::YELLOW, Audio_menu[0].m_fX + fX,
		Audio_menu[0].m_fY + fY, Audio_menu[0].m_pszName);
	for (int i = 0; i < 9; ++i)
	{
		SlColourRGBA rowColour = SlColourStatic<SlColourRGBA>::YELLOW;
		if (menu->m_line == i)
		{
			rowColour = SlColourStatic<SlColourRGBA>::RED;
		}
		const float originX = fX;
		const float y = Audio_menu[0].m_fY + fY
			+ m_ftMenuScale * rowScale * static_cast<float>(i + 1);
		menu->PrintText(rowColour, originX - barX, y, VolumeRTCPS[i]);
		DrawVolumeBar(rowColour, menu, barX + originX, y, menu->m_volumes[i]);
	}
}

void AudioDebugMenu::UpdateMenu(float elapsed)
{
	void (* const& update)(AudioDebugMenu*, float, int) = Audio_menu[m_page].m_update;
	const int action = UpdateControls();
	update(this, elapsed, action);
}
