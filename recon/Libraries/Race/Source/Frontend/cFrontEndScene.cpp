// Identifiers that are not from the matched symbols
// (the g_* globals, the parameter names) are descriptive guesses.
// The state counter is the first member after the two bases.
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "cFrontEndScene.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// sound event ids indexed by the front end sound number: one table of events that start the
// sound and one of events that stop it (38 entries lie between the two addresses)
unsigned int g_FrontEndSoundPlayEvents[37] =
{
	SlAudio_Wwise::GetIDFromString("Play_FE_Error"),
	SlAudio_Wwise::GetIDFromString("Play_FE_Extra"),
	SlAudio_Wwise::GetIDFromString("Play_FE_Navigate"),
	SlAudio_Wwise::GetIDFromString("Play_FE_Pause"),
	SlAudio_Wwise::GetIDFromString("Play_FE_Select"),
	SlAudio_Wwise::GetIDFromString("Play_FE_Unpause"),
	SlAudio_Wwise::GetIDFromString("Play_Lap"),
	SlAudio_Wwise::GetIDFromString("Play_Lap_Final"),
	SlAudio_Wwise::GetIDFromString("Play_RaceFinish_Splash"),
	SlAudio_Wwise::GetIDFromString("Play_FE_Back"),
	SlAudio_Wwise::GetIDFromString("Play_FE_Tile_Large_On"),
	SlAudio_Wwise::GetIDFromString("Play_FE_Tile_Large_Off"),
	SlAudio_Wwise::GetIDFromString("Play_FE_Tile_Small"),
	SlAudio_Wwise::GetIDFromString("Play_FE_Tile_Small"),
	SlAudio_Wwise::GetIDFromString("Play_FE_Logo_Main"),
	SlAudio_Wwise::GetIDFromString("Play_FE_Logo_Spindown"),
	SlAudio_Wwise::GetIDFromString("Play_FE_NAV_Alt"),
	SlAudio_Wwise::GetIDFromString("Play_FE_NAV_ticker"),
	SlAudio_Wwise::GetIDFromString("Play_Blue_Box_Open"),
	SlAudio_Wwise::GetIDFromString("Play_Blue_Box_Close"),
	SlAudio_Wwise::GetIDFromString("Play_Large_Pane_On"),
	SlAudio_Wwise::GetIDFromString("Play_Large_Pane_Off"),
	SlAudio_Wwise::GetIDFromString("Play_Small_Pane_On"),
	SlAudio_Wwise::GetIDFromString("Play_Small_Pane_Off"),
	SlAudio_Wwise::GetIDFromString("Play_Text_Inside_Boxes_Move"),
	SlAudio_Wwise::GetIDFromString("Play_XP_Level_Award"),
	SlAudio_Wwise::GetIDFromString("Play_XP_Progress_Bar"),
	SlAudio_Wwise::GetIDFromString("Play_HUD_Track_Character_Title_On"),
	SlAudio_Wwise::GetIDFromString("Play_HUD_Coin"),
	SlAudio_Wwise::GetIDFromString("Play_WiiU_DRC_Attention"),
	SlAudio_Wwise::GetIDFromString("Play_HUD_Fruitmachine_Appear"),
	SlAudio_Wwise::GetIDFromString("Play_HUD_Fruitmachine_Win"),
	SlAudio_Wwise::GetIDFromString("Play_HUD_Fruitmachine_Lose"),
	SlAudio_Wwise::GetIDFromString("Play_HUD_Fruitmachine_Spin"),
	SlAudio_Wwise::GetIDFromString("Play_HUD_Fruitmachine_stop01"),
	SlAudio_Wwise::GetIDFromString("Play_HUD_Fruitmachine_stop02"),
	SlAudio_Wwise::GetIDFromString("Play_HUD_Fruitmachine_stop03")
};      // 0x00BD5348
unsigned int g_FrontEndSoundStopEvents[37] =
{
	SlAudio_Wwise::GetIDFromString("Stop_FE_Error"),
	SlAudio_Wwise::GetIDFromString("Stop_FE_Extra"),
	SlAudio_Wwise::GetIDFromString("Stop_FE_Navigate"),
	SlAudio_Wwise::GetIDFromString("Stop_FE_Pause"),
	SlAudio_Wwise::GetIDFromString("Stop_FE_Select"),
	SlAudio_Wwise::GetIDFromString("Stop_FE_Unpause"),
	SlAudio_Wwise::GetIDFromString("Stop_Lap"),
	SlAudio_Wwise::GetIDFromString("Stop_Lap_Final"),
	SlAudio_Wwise::GetIDFromString("Stop_RaceFinish_Splash"),
	SlAudio_Wwise::GetIDFromString("Stop_FE_Back"),
	SlAudio_Wwise::GetIDFromString("Stop_FE_Tile_Large_On"),
	SlAudio_Wwise::GetIDFromString("Stop_FE_Tile_Large_Off"),
	SlAudio_Wwise::GetIDFromString("Stop_FE_Tile_Small"),
	SlAudio_Wwise::GetIDFromString("Stop_FE_Tile_Small"),
	SlAudio_Wwise::GetIDFromString("Stop_FE_Logo_Main"),
	SlAudio_Wwise::GetIDFromString("Stop_FE_Logo_Spindown"),
	SlAudio_Wwise::GetIDFromString("Stop_FE_NAV_Alt"),
	SlAudio_Wwise::GetIDFromString("Stop_FE_NAV_ticker"),
	SlAudio_Wwise::GetIDFromString("Stop_Blue_Box_Open"),
	SlAudio_Wwise::GetIDFromString("Stop_Blue_Box_Close"),
	SlAudio_Wwise::GetIDFromString("Stop_Large_Pane_On"),
	SlAudio_Wwise::GetIDFromString("Stop_Large_Pane_Off"),
	SlAudio_Wwise::GetIDFromString("Stop_Small_Pane_On"),
	SlAudio_Wwise::GetIDFromString("Stop_Small_Pane_Off"),
	SlAudio_Wwise::GetIDFromString("Stop_Text_Inside_Boxes_Move"),
	SlAudio_Wwise::GetIDFromString("Stop_XP_Level_Award"),
	SlAudio_Wwise::GetIDFromString("Stop_XP_Progress_Bar"),
	SlAudio_Wwise::GetIDFromString("Stop_HUD_Track_Character_Title_On"),
	SlAudio_Wwise::GetIDFromString("Stop_HUD_Coin"),
	SlAudio_Wwise::GetIDFromString("Stop_WiiU_DRC_Attention"),
	SlAudio_Wwise::GetIDFromString("Stop_HUD_Fruitmachine_Appear"),
	SlAudio_Wwise::GetIDFromString("Stop_HUD_Fruitmachine_Win"),
	SlAudio_Wwise::GetIDFromString("Stop_HUD_Fruitmachine_Lose"),
	SlAudio_Wwise::GetIDFromString("Stop_HUD_Fruitmachine_Spin"),
	SlAudio_Wwise::GetIDFromString("Stop_HUD_Fruitmachine_stop01"),
	SlAudio_Wwise::GetIDFromString("Stop_HUD_Fruitmachine_stop02"),
	SlAudio_Wwise::GetIDFromString("Stop_HUD_Fruitmachine_stop03")
};      // 0x00BD53E0

void cFrontEndScene::PlaySound(int sound, OutputRouting routing)
{
	if (SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound(g_FrontEndSoundPlayEvents[sound], 0, routing);
	}
}

void cFrontEndScene::StopSound(int sound, OutputRouting routing)
{
	if (SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound(g_FrontEndSoundStopEvents[sound], 0, routing);
	}
}

void cFrontEndScene::NextState()
{
	++m_state;
}

void cFrontEndScene::PreUpdate()
{
	NextState();
}

void cFrontEndScene::Update()
{
	NextState();
}

// 0x00754DE0 (the three update steps each advance the scene state; the PC linker folded them)
void cFrontEndScene::PostUpdate()
{
	NextState();
}
