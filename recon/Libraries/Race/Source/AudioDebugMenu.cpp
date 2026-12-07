#include "AudioDebugMenu.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeDebugRenderManager.h"
#include "Libraries/Race/Source/VehicleAudioPlaneTweaks.h"
#include "Libraries/Race/Source/VehicleAudioBoatTweaks.h"
#include "Libraries/Race/Source/VehicleAudioCarTweaks.h"
#include "SlInput/Common/SlInputDevice.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include "SlInput/Common/SlInput.h"
#include <stdio.h>
#include <xmmintrin.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "SlCore/Common/SlStringT.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "Libraries/Race/Source/Racer.h"
#include "World.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "DopplerCalcuator.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Audio_Occlusion.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

int AudioDebugMenu::m_ResponseTime = -1;                                  // 0x00BA2DFC
float g_AudioDebugMenu_LineHeight = 1.0f;                                   // 0x00BA2EBC
// the screen rows of the tables' lines, a line apart (each table counts on from its counter)
float g_AudioDebugMenu_LineScale = 18.0f;                             // 0x00BA2F10
float g_AudioDebugMenu_OriginX = 350.0f;                                        // 0x00BA2F14
float g_AudioDebugMenu_OriginY = 200.0f;                                        // 0x00BA2F18
extern const char* g_AudioDebugMenu_VolumeNames[9] = {
	"Character_Voice_Volume", "Frontend_SFX_Volume", "Global_Ambience_Volume", "Local_Ambience_Volume",
	"Music_Volume", "Surfaces_Volume", "TrackFurniture_Volume", "Vehicle_Volume",
	"Weapons_Volume"
};                           // 0x00BA2F1C
// the values the line tables below change
float g_AudioDebugMenu_ValueColumn = 100.0f;                                    // 0x00BA2F40
float g_AudioDebugMenu_DopplerOn = 1.0f;                                      // 0x00BA2F44
float g_AudioDebugMenu_SpeedOfSound = 340.0f;                                   // 0x00BA2F48
float g_AudioDebugMenu_FrameSkip = 4.0f;                                      // 0x00BA2F50
float g_AudioDebugMenu_PitchSmoothing = 0.005f;                                 // 0x00BA2F54
float g_AudioDebugMenu_OcclusionOn = 1.0f;                                    // 0x00BA2F58
int g_AudioDebugMenuPages_Line;                                              // 0x00C51F7C
int g_AudioDebugMenuLines1_Line;                                             // 0x00C51F80
int g_AudioDebugMenuLines2_Line;                                             // 0x00C51F84
int g_AudioDebugMenuLines4_Line;                                             // 0x00C51F8C
// pages 1 and 7 draw nothing (the linker folded this empty function with others)
static void AudioDebugMenu_RenderNone(AudioDebugMenu*)
{
}

struct AudioDebugMenuPage
{
	float m_fX;                                                         // +0x00
	float m_fY;                                                         // +0x04 the screen row
	int m_id;                                                           // +0x08
	const char* m_pszName;                                              // +0x0C
	unsigned int m_unknown10;
	void (*m_render)(AudioDebugMenu* menu);                           // +0x14
	void (*m_update)(AudioDebugMenu* menu, float elapsed, int action);  // +0x18
	void (*m_onSelect)(AudioDebugMenu* menu);                         // +0x1C
};
void AudioDebugMenu_OpenLinesPage(AudioDebugMenu* menu);
void AudioDebugMenu_RenderLinesPage(AudioDebugMenu* menu);
void AudioDebugMenu_RenderMainPage(AudioDebugMenu* menu);
void AudioDebugMenu_RenderVolumesPage(AudioDebugMenu* menu);
void AudioDebugMenu_UpdateLinesPage(AudioDebugMenu* menu, float, int action);
void AudioDebugMenu_UpdateMainPage(AudioDebugMenu* menu, float, int action);
void AudioDebugMenu_UpdateRequestPage(AudioDebugMenu* menu, float, int);
void AudioDebugMenu_UpdateVolumesPage(AudioDebugMenu* menu, float, int action);

// a line of a value page: its value (none for a heading) and the limits and step it changes by
struct AudioDebugMenuLine
{
	float m_fX;                                                         // +0x00
	float m_fY;                                                         // +0x04 the screen row
	const char* m_pszName;                                              // +0x08
	void (*m_onChange)();                                               // +0x0C
	float* m_pValue;                                                    // +0x10
	float m_min;                                                        // +0x14
	float m_max;                                                        // +0x18
	float m_step;                                                       // +0x1C
};

int g_AudioDistanceMixing_DrawOn;                                      // 0x00C4E838

float g_AudioDebugMenu_Listeners[4];                                          // 0x00C51F6C
float g_AudioDebugMenu_AiControl;                                             // 0x00C51F88
float g_AudioDebugMenu_DrawEventsOn;                                          // 0x00C51F90
float g_AudioDebugMenu_DrawMixingOn;                                          // 0x00C51F94
float g_AudioDebugMenu_StartShake;                                            // 0x00C51F98
float g_AudioDebugMenu_LastStartShake;                                        // 0x00C51F9C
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

	AudioDebugMenuLine* m_pLines;                                       // +0x00
	int m_currentLine;                                                  // +0x04
	int m_lineCount;                                                    // +0x08
};

AudioDebugMenuPage g_AudioDebugMenuPages[8] = {
	{ 0.0f, g_AudioDebugMenuPages_Line * g_AudioDebugMenu_LineScale, 0, "Audio Debug Menu", 0, AudioDebugMenu_RenderMainPage, AudioDebugMenu_UpdateMainPage, 0 },
	{ 0.0f, ++g_AudioDebugMenuPages_Line * g_AudioDebugMenu_LineScale, 1, "Continue to Pause Menu", 0, AudioDebugMenu_RenderNone, AudioDebugMenu_UpdateRequestPage, 0 },
	{ 0.0f, ++g_AudioDebugMenuPages_Line * g_AudioDebugMenu_LineScale, 2, "Set Volume Controls", 0, AudioDebugMenu_RenderVolumesPage, AudioDebugMenu_UpdateVolumesPage, 0 },
	{ 0.0f, ++g_AudioDebugMenuPages_Line * g_AudioDebugMenu_LineScale, 3, "Tweaks", 0, AudioDebugMenu_RenderLinesPage, AudioDebugMenu_UpdateLinesPage, AudioDebugMenu_OpenLinesPage },
	{ 0.0f, ++g_AudioDebugMenuPages_Line * g_AudioDebugMenu_LineScale, 4, "Listener", 0, AudioDebugMenu_RenderLinesPage, AudioDebugMenu_UpdateLinesPage, AudioDebugMenu_OpenLinesPage },
	{ 0.0f, ++g_AudioDebugMenuPages_Line * g_AudioDebugMenu_LineScale, 5, "Doppler", 0, AudioDebugMenu_RenderLinesPage, AudioDebugMenu_UpdateLinesPage, AudioDebugMenu_OpenLinesPage },
	{ 0.0f, ++g_AudioDebugMenuPages_Line * g_AudioDebugMenu_LineScale, 6, "Additional", 0, AudioDebugMenu_RenderLinesPage, AudioDebugMenu_UpdateLinesPage, AudioDebugMenu_OpenLinesPage },
	{ 0.0f, ++g_AudioDebugMenuPages_Line * g_AudioDebugMenu_LineScale, 7, "Exit Menu", 0, AudioDebugMenu_RenderNone, AudioDebugMenu_UpdateRequestPage, 0 }
};  // 0x00BA2F78 (descriptive name)

AudioDebugMenuTweakData TweakData;                                            // 0x00C52060

namespace
{
	const int kMenuChannel = 10;
}

// The line tables' rows: each line one line height below the last, counted by the table's line counter.
AudioDebugMenuLine g_AudioDebugMenuLines1[41] = {
	{ 0.0f, g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "General Tweaks", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "Car Col Thresh Soft", 0, &g_CarTwks.m_softCollision, 0.0f, 100.0f, 0.1f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "Car Col Thresh Med", 0, &g_CarTwks.m_hardCollision, 0.0f, 100.0f, 0.1f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "Boat Col Thresh Soft", 0, &g_BtTwks.m_softCollision, 0.0f, 100.0f, 0.1f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "Boat Col Thresh Med", 0, &g_BtTwks.m_hardCollision, 0.0f, 100.0f, 0.1f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "Plane Col Thresh Soft", 0, &g_PlnTwks.m_softCollision, 0.0f, 100.0f, 0.1f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "Plane Col Thresh Med", 0, &g_PlnTwks.m_mediumCollision, 0.0f, 100.0f, 0.1f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "Car Tweaks", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "k_SIDE_SKID_THRESHOLD", 0, &g_CarTwks.m_sideSkidThreshold, 0.0f, 100.0f, 1.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "k_FWD_SKID_THRESHOLD", 0, &g_CarTwks.m_fwdSkidThreshold, 0.0f, 100.0f, 1.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "k_VALUE_MULTI", 0, &g_CarTwks.m_valueMulti, 0.0f, 100.0f, 0.1f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "K_DRIFT_VOL_MULTI", 0, &g_CarTwks.m_driftVolMulti, 359.0f, 360.0f, 0.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "K_SKID_VOL_MULTI", 0, &g_CarTwks.m_skidVolMulti, 0.0f, 1.0f, 0.01f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "K_AUDIO_BOOST_MAX_SHIFT", 0, &g_CarTwks.m_audioBoostMaxShift, 0.0f, 100.0f, 1.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "K_LIMITER_WAVE_FREQ", 0, &g_CarTwks.m_limiterWaveFreq, 0.0f, 1.0f, 0.0001f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "K_LIMITER_RPM_MULTI", 0, &g_CarTwks.m_limiterRpmMulti, 0.0f, 1.0f, 0.01f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "k_DRIFT_IN_OUT_TIME", 0, &g_CarTwks.m_driftInOutTime, 0.0f, 5.0f, 0.1f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "K_FADE_TIME_MS", 0, &g_CarTwks.m_fadeTimeMs, 0.0f, 1000.0f, 5.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "Boat Tweaks", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "k_ACCOUNT_FOR_SLIP", 0, &g_BtTwks.m_accountForSlip, 0.0f, 2500.0f, 50.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "k_VALUE_MULTI", 0, &g_BtTwks.m_valueMulti, 0.0f, 100.0f, 1.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "k_BOAT_MAX_SPEED", 0, &g_BtTwks.m_topSpeed, 0.0f, 100.0f, 1.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "k_CELL_DEPTH_THRESHOLD", 0, &g_BtTwks.m_cellDepthThreshold, 0.0f, 1.0f, 0.01f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "k_BIG_SPLASH_THRES", 0, &g_BtTwks.m_bigSplashThreshold, 0.0f, 1.0f, 0.01f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "k_MED_SPLASH_THRES", 0, &g_BtTwks.m_mediumSplashThreshold, 0.0f, 1.0f, 0.01f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "k_SMAL_SPLASH_THRES", 0, &g_BtTwks.m_smallSplashThreshold, 0.0f, 1.0f, 0.01f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "k_MAX_AVRG_LOAD", 0, &g_BtTwks.m_maxAverageLoad, 0.0f, 1.0f, 0.01f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "k_AT_REST_REVS", 0, &g_BtTwks.m_atRestRevs, 0.0f, 3000.0f, 50.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "Plane Tweaks", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "k_VALUE_MULTI", 0, &g_PlnTwks.m_valueMulti, 0.0f, 100.0f, 1.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "k_MAX_PLANE_LINEAR_VEL", 0, &g_PlnTwks.m_maxPlaneLinearVel, 0.0f, 100.0f, 1.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "k_MAX_ANGULAR_VEL", 0, &g_PlnTwks.m_maxAngularVel, 0.0f, 100.0f, 0.1f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "k_MAX_ANGULAR_VEL_RANGE", 0, &g_PlnTwks.m_maxAngularVelRange, 359.0f, 360.0f, 0.0f },
	{ 0.0f, ++g_AudioDebugMenuLines1_Line * g_AudioDebugMenu_LineScale, "k_MAX_PITCH_ROLL_MUL", 0, &g_PlnTwks.m_maxPitchRollMul, 0.0f, 30000.0f, 100.0f }
};                        // 0x00BA3078
void AudioDebugMenu_ApplyListeners();
void AudioDebugMenu_ApplyRacerControl();
AudioDebugMenuLine g_AudioDebugMenuLines2[7] = {
	{ 0.0f, g_AudioDebugMenuLines2_Line * g_AudioDebugMenu_LineScale, "Listener Settings", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++g_AudioDebugMenuLines2_Line * g_AudioDebugMenu_LineScale, "", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++g_AudioDebugMenuLines2_Line * g_AudioDebugMenu_LineScale, "Listener 0", AudioDebugMenu_ApplyListeners, &g_AudioDebugMenu_Listeners[0], 0.0f, 1.0f, 1.0f },
	{ 0.0f, ++g_AudioDebugMenuLines2_Line * g_AudioDebugMenu_LineScale, "Listener 1", AudioDebugMenu_ApplyListeners, &g_AudioDebugMenu_Listeners[1], 0.0f, 1.0f, 1.0f },
	{ 0.0f, ++g_AudioDebugMenuLines2_Line * g_AudioDebugMenu_LineScale, "Listener 2", AudioDebugMenu_ApplyListeners, &g_AudioDebugMenu_Listeners[2], 0.0f, 1.0f, 1.0f },
	{ 0.0f, ++g_AudioDebugMenuLines2_Line * g_AudioDebugMenu_LineScale, "Listener 3", AudioDebugMenu_ApplyListeners, &g_AudioDebugMenu_Listeners[3], 0.0f, 1.0f, 1.0f },
	{ 0.0f, ++g_AudioDebugMenuLines2_Line * g_AudioDebugMenu_LineScale, "Toggle ai control", AudioDebugMenu_ApplyRacerControl, &g_AudioDebugMenu_AiControl, 0.0f, 1.0f, 1.0f }
};                         // 0x00BA3598
void AudioDebugMenu_ApplyDoppler();
AudioDebugMenuLine g_AudioDebugMenuLines3[6] = {
	{ 0.0f, g_AudioDebugMenuLines2_Line * g_AudioDebugMenu_LineScale, "Doppler Settings", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++g_AudioDebugMenuLines2_Line * g_AudioDebugMenu_LineScale, "", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++g_AudioDebugMenuLines2_Line * g_AudioDebugMenu_LineScale, "On / Off", AudioDebugMenu_ApplyDoppler, &g_AudioDebugMenu_DopplerOn, 0.0f, 1.0f, 1.0f },
	{ 0.0f, ++g_AudioDebugMenuLines2_Line * g_AudioDebugMenu_LineScale, "Speed of Sound", AudioDebugMenu_ApplyDoppler, &g_AudioDebugMenu_SpeedOfSound, 0.0f, 1000.0f, 1.0f },
	{ 0.0f, ++g_AudioDebugMenuLines2_Line * g_AudioDebugMenu_LineScale, "PitchSmoothing", AudioDebugMenu_ApplyDoppler, &g_AudioDebugMenu_PitchSmoothing, 0.001f, 1.0f, 0.001f },
	{ 0.0f, ++g_AudioDebugMenuLines2_Line * g_AudioDebugMenu_LineScale, "FrameSkip (optimisation)", AudioDebugMenu_ApplyDoppler, &g_AudioDebugMenu_FrameSkip, 0.0f, 16.0f, 1.0f }
};                         // 0x00BA3678
void AudioDebugMenu_ApplyAdditional();
AudioDebugMenuLine g_AudioDebugMenuLines4[7] = {
	{ 0.0f, g_AudioDebugMenuLines4_Line * g_AudioDebugMenu_LineScale, "Additional Settings", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++g_AudioDebugMenuLines4_Line * g_AudioDebugMenu_LineScale, "", 0, 0, 0.0f, 0.0f, 0.0f },
	{ 0.0f, ++g_AudioDebugMenuLines4_Line * g_AudioDebugMenu_LineScale, "Draw Events to Screen On / Off", AudioDebugMenu_ApplyAdditional, &g_AudioDebugMenu_DrawEventsOn, 0.0f, 1.0f, 1.0f },
	{ 0.0f, ++g_AudioDebugMenuLines4_Line * g_AudioDebugMenu_LineScale, "Occlusion On / Off", AudioDebugMenu_ApplyAdditional, &g_AudioDebugMenu_OcclusionOn, 0.0f, 1.0f, 1.0f },
	{ 0.0f, ++g_AudioDebugMenuLines4_Line * g_AudioDebugMenu_LineScale, "Draw distance mixing On / Off", AudioDebugMenu_ApplyAdditional, &g_AudioDebugMenu_DrawMixingOn, 0.0f, 1.0f, 1.0f },
	{ 0.0f, ++g_AudioDebugMenuLines4_Line * g_AudioDebugMenu_LineScale, "Start Shake", AudioDebugMenu_ApplyAdditional, &g_AudioDebugMenu_StartShake, 0.0f, 1.0f, 1.0f },
	{ 0.0f, ++g_AudioDebugMenuLines4_Line * g_AudioDebugMenu_LineScale, "Occlusion Strength", AudioDebugMenu_ApplyAdditional, &g_AudioOcclusion_ObstructionScale, 0.0f, 0.4f, 0.001f }
};                         // 0x00BA3738

void AudioDebugMenu::RenderMenu()
{
	const unsigned int page = m_page;
	g_AudioDebugMenuPages[page].m_render(this);
}

void AudioDebugMenu::Reset()
{
	m_pad = 0;
	m_page = kPage_Main;
	m_selectedPage = kPage_PauseMenu;
	m_request = kRequest_None;
	m_line = 0;
}

// nothing to free (out of line; the PC linker folded the empty body into 0x0075B850)
AudioDebugMenu::~AudioDebugMenu()
{
}

// the main page: choosing a page opens it, the cursor wraps over the pages after the title
void AudioDebugMenu_UpdateMainPage(AudioDebugMenu* menu, float, int action)
{
	switch (action)
	{
	case AudioDebugMenu::kAction_Select:
		if (menu->m_page != menu->m_selectedPage)
		{
			menu->m_page = menu->m_selectedPage;
			if (g_AudioDebugMenuPages[menu->m_selectedPage].m_onSelect != 0)
			{
				g_AudioDebugMenuPages[menu->m_selectedPage].m_onSelect(menu);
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
void AudioDebugMenu_UpdateRequestPage(AudioDebugMenu* menu, float, int)
{
	switch (g_AudioDebugMenuPages[menu->m_page].m_id)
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
void AudioDebugMenu_ApplyListeners()
{
	unsigned int mask = g_AudioDebugMenu_Listeners[0] != 0.0f;
	if (g_AudioDebugMenu_Listeners[1] != 0.0f)
	{
		mask |= 2;
	}
	if (g_AudioDebugMenu_Listeners[2] != 0.0f)
	{
		mask |= 4;
	}
	if (g_AudioDebugMenu_Listeners[3] != 0.0f)
	{
		mask |= 8;
	}
	RaceHandler::m_pWorld->m_pAudioManager->m_activeListeners = mask;
	SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->SetActiveListeners(mask);
}

void AudioDebugMenu_ReadListeners()
{
	const unsigned int mask = RaceHandler::m_pWorld->m_pAudioManager->m_activeListeners;
	g_AudioDebugMenu_Listeners[0] = (mask & 1) != 0 ? 1.0f : 0.0f;
	g_AudioDebugMenu_Listeners[1] = (mask & 2) != 0 ? 1.0f : 0.0f;
	g_AudioDebugMenu_Listeners[2] = (mask & 4) != 0 ? 1.0f : 0.0f;
	g_AudioDebugMenu_Listeners[3] = (mask & 8) != 0 ? 1.0f : 0.0f;
}

// "Toggle ai control": the first four racers
void AudioDebugMenu_ApplyRacerControl()
{
	for (int i = 0; i < 4; ++i)
	{
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace)
		{
			Racer* const racer = RaceHandler::m_ppCar[i];
			if (racer != 0)
			{
				if (g_AudioDebugMenu_AiControl != 0.0f)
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

void AudioDebugMenu_ApplyDoppler()
{
	DopplerCalcuator* const doppler = RaceHandler::m_pWorld->m_pAudioManager->m_pDoppler;
	if (doppler != 0)
	{
		doppler->SetActive(static_cast<unsigned int>(g_AudioDebugMenu_DopplerOn));
		doppler->SetSpeedOfSound(g_AudioDebugMenu_SpeedOfSound);
		doppler->SetSmoothing(g_AudioDebugMenu_PitchSmoothing);
		doppler->SetFrameSkip(static_cast<int>(g_AudioDebugMenu_FrameSkip));
	}
}

void AudioDebugMenu_ReadDoppler()
{
	DopplerCalcuator* const doppler = RaceHandler::m_pWorld->m_pAudioManager->m_pDoppler;
	if (doppler != 0)
	{
		g_AudioDebugMenu_SpeedOfSound = doppler->m_speedOfSound;
		g_AudioDebugMenu_DopplerOn = static_cast<float>(doppler->GetActive());
		g_AudioDebugMenu_FrameSkip = static_cast<float>(doppler->m_frameSkip);
		g_AudioDebugMenu_PitchSmoothing = doppler->m_smoothing;
	}
}

// the Additional page's switches; "Start Shake" fires when its value changes
void AudioDebugMenu_ApplyAdditional()
{
	RaceHandler::m_pWorld->m_pAudioManager->m_debugEventsOn = static_cast<unsigned int>(g_AudioDebugMenu_DrawEventsOn);
	RaceHandler::m_pWorld->m_pAudioManager->m_occlusionOn = static_cast<unsigned int>(g_AudioDebugMenu_OcclusionOn);
	g_AudioDistanceMixing_DrawOn = static_cast<unsigned int>(g_AudioDebugMenu_DrawMixingOn);
	if (g_AudioDebugMenu_LastStartShake != g_AudioDebugMenu_StartShake)
	{
		RaceHandler::StartShake();
		g_AudioDebugMenu_LastStartShake = g_AudioDebugMenu_StartShake;
	}
}

// a page of lines opens with the current values read back and its first line chosen
void AudioDebugMenu_OpenLinesPage(AudioDebugMenu* menu)
{
	const int id = g_AudioDebugMenuPages[menu->m_page].m_id;
	if (id == 4)
	{
		AudioDebugMenu_ReadListeners();
		TweakData.m_pLines = g_AudioDebugMenuLines2;
	}
	else
	{
		if (id == 3)
		{
			TweakData.m_pLines = g_AudioDebugMenuLines1;
			TweakData.m_lineCount = 41;
			TweakData.m_currentLine = 0;
			return;
		}
		if (id == 5)
		{
			AudioDebugMenu_ReadDoppler();
			TweakData.m_pLines = g_AudioDebugMenuLines3;
			TweakData.m_lineCount = 6;
			TweakData.m_currentLine = 0;
			return;
		}
		if (id != 6)
		{
			return;
		}
		g_AudioDebugMenu_DrawEventsOn = static_cast<float>(RaceHandler::m_pWorld->m_pAudioManager->m_debugEventsOn);
		TweakData.m_pLines = g_AudioDebugMenuLines4;
	}
	TweakData.m_lineCount = 7;
	TweakData.m_currentLine = 0;
}

// back to the main page, a step down or up on the chosen line's value, or another line
void AudioDebugMenu_UpdateLinesPage(AudioDebugMenu* menu, float, int action)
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
void AudioDebugMenu_RenderMainPage(AudioDebugMenu* menu)
{
	menu->PrintText(SlColourStatic<SlColourRGBA>::YELLOW, g_AudioDebugMenuPages[0].m_fX + g_AudioDebugMenu_OriginX, g_AudioDebugMenuPages[0].m_fY + g_AudioDebugMenu_OriginY, g_AudioDebugMenuPages[0].m_pszName);
	for (int i = 1; i < 8; ++i)
	{
		if (menu->m_selectedPage == static_cast<unsigned int>(i))
		{
			menu->PrintText(SlColourStatic<SlColourRGBA>::RED, g_AudioDebugMenuPages[i].m_fX + g_AudioDebugMenu_OriginX, g_AudioDebugMenuPages[i].m_fY * g_AudioDebugMenu_LineHeight + g_AudioDebugMenu_OriginY, g_AudioDebugMenuPages[i].m_pszName);
		}
		else
		{
			menu->PrintText(SlColourStatic<SlColourRGBA>::YELLOW, g_AudioDebugMenuPages[i].m_fX + g_AudioDebugMenu_OriginX, g_AudioDebugMenuPages[i].m_fY * g_AudioDebugMenu_LineHeight + g_AudioDebugMenu_OriginY, g_AudioDebugMenuPages[i].m_pszName);
		}
	}
}

// a line's name; with a value, the name is moved over to the column and the value goes first
void AudioDebugMenu_RenderLine(AudioDebugMenu* menu, int index, SlColourRGBA colour)
{
	if (TweakData.m_pLines[index].m_pValue != 0)
	{
		menu->PrintText(colour, g_AudioDebugMenu_OriginX + g_AudioDebugMenu_ValueColumn + TweakData.m_pLines[index].m_fX, TweakData.m_pLines[index].m_fY * g_AudioDebugMenu_LineHeight + g_AudioDebugMenu_OriginY, TweakData.m_pLines[index].m_pszName);
		char buffer[0x80];
		sprintf_s(buffer, 0x80, "%2.3f", static_cast<double>(*TweakData.m_pLines[index].m_pValue));
		menu->PrintText(colour, TweakData.m_pLines[index].m_fX + g_AudioDebugMenu_OriginX, TweakData.m_pLines[index].m_fY * g_AudioDebugMenu_LineHeight + g_AudioDebugMenu_OriginY, buffer);
	}
	else
	{
		menu->PrintText(colour, TweakData.m_pLines[index].m_fX + g_AudioDebugMenu_OriginX, TweakData.m_pLines[index].m_fY * g_AudioDebugMenu_LineHeight + g_AudioDebugMenu_OriginY, TweakData.m_pLines[index].m_pszName);
	}
}

void AudioDebugMenu_RenderLinesPage(AudioDebugMenu* menu)
{
	for (int i = 0; i < TweakData.m_lineCount; ++i)
	{
		if (TweakData.m_currentLine == i)
		{
			AudioDebugMenu_RenderLine(menu, i, SlColourStatic<SlColourRGBA>::RED);
		}
		else
		{
			AudioDebugMenu_RenderLine(menu, i, SlColourStatic<SlColourRGBA>::YELLOW);
		}
	}
}

int AudioDebugMenu::UpdateControls()
{
	static int time = 0;                                                   // 0x00C5206C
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
		if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_pressed & SlGamepadButton_DPadLeft) != 0 || (device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_held & SlGamepadButton_DPadLeft) != 0)
		{
			action = kAction_Decrease;
		}
		else if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_pressed & SlGamepadButton_DPadRight) != 0 || (device->m_pPadChannels[device->GetCleanedFocusChannelRead(kMenuChannel)].m_held & SlGamepadButton_DPadRight) != 0)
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
// The volume page's tuning values are function statics: the original's 0x00BA3818..0x00BA382C sit after the
// file's dynamically initialised tables (0x00BA3738), where VC10 puts a function's static data, in the order of
// the three volume functions. Guessed: the names.
void AudioDebugMenu_UpdateVolumesPage(AudioDebugMenu* menu, float, int action)
{
	static float volumeStep = 0.005f;                                          // 0x00BA3818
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
		const SlStringT<char> name(g_AudioDebugMenu_VolumeNames[i]);
		SlAudio_Wwise::SetRTPCValue(name.AsChar(), menu->m_volumes[i] * 100.0f, 0xFFFFFFFF);
	}
}

void DrawVolumeBar(SlColourRGBA colour, AudioDebugMenu*, float x, float y, float level)
{
	static float decibelRange = 96.3f;                                         // 0x00BA381C
	static float barBorder = 4.0f;                                             // 0x00BA3820
	static float barWidth = 400.0f;                                            // 0x00BA3824
	const float height = g_AudioDebugMenu_LineHeight * g_AudioDebugMenu_LineScale;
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
	char text[0x80];
	const float range = decibelRange;
	const float decibels = (range + range) * level - range;
	sprintf_s(text, 0x80, "%2.3f %s", static_cast<double>(decibels), " db");
	SlColourRGBA white = SlColourStatic<SlColourRGBA>::WHITE;
	const SlSimdMath::SlVector4 position = SlSimdMath::SlVec(width * level + x, y, 0.0f, 0.0f);
	debug = SeDebugRenderManager::ms_pSE_RTTI_SINGLETON;
	debug->Text2D(position, text, white, 5, -1.0f, -1.0f);
}

// the title, then each volume's name and bar
void AudioDebugMenu_RenderVolumesPage(AudioDebugMenu* menu)
{
	static float barX = 90.0f;                                                 // 0x00BA3828
	static float rowScale = 25.0f;                                             // 0x00BA382C
	menu->PrintText(SlColourStatic<SlColourRGBA>::YELLOW, g_AudioDebugMenuPages[0].m_fX + g_AudioDebugMenu_OriginX, g_AudioDebugMenuPages[0].m_fY + g_AudioDebugMenu_OriginY, g_AudioDebugMenuPages[0].m_pszName);
	for (int i = 0; i < 9; ++i)
	{
		SlColourRGBA rowColour = SlColourStatic<SlColourRGBA>::YELLOW;
		if (menu->m_line == i)
		{
			rowColour = SlColourStatic<SlColourRGBA>::RED;
		}
		const float originX = g_AudioDebugMenu_OriginX;
		const float y = g_AudioDebugMenuPages[0].m_fY + g_AudioDebugMenu_OriginY
			+ g_AudioDebugMenu_LineHeight * rowScale * static_cast<float>(i + 1);
		menu->PrintText(rowColour, originX - barX, y, g_AudioDebugMenu_VolumeNames[i]);
		DrawVolumeBar(rowColour, menu, barX + originX, y, menu->m_volumes[i]);
	}
}

void AudioDebugMenu::UpdateMenu(float elapsed)
{
	void (* const& update)(AudioDebugMenu*, float, int) = g_AudioDebugMenuPages[m_page].m_update;
	const int action = UpdateControls();
	update(this, elapsed, action);
}
