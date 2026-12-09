#include "GameDatabase.h"
#include "GameManager.h"
#include "ModelViewerFrontEnd.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ToolSceneManager.h"
#include "GenHashTable_TextHashes.h"
#include "SeCore/Common/SePtr.h"
#include "SeRender/Common/SeWindow.h"
#include "SeRender/Common/SeWindowManager.inl"
#include "SlCore/Common/SlColourStatic.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SlInput/Common/SlInputDevices.h"
#include "SlInput/Common/SlPadChannelState.h"
#include "SlInput/Common/SlInputDevice.h"
#include "SeCore/Common/SeClockManager.h"
#include "CSizedStringGen.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeAppCmdLineArg.h"
#include "GameConfig.h"
#include "ResourceManager.h"
#include "SlInput/Common/SlGamepad.h"
#include "FrontEndManager.h"
#include "sGameFile.h"
#include "SlCore/Common/SlStringT.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"
#include "ResourceList.h"
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include "SlInput/Common/SlInput.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "RaceAppFrontEnd.h"
#include "Libraries/MemoryCard/Common/SeMemoryCardManager.h"
#include "SlInput/Common/SlGamepadTouchTilt_Platform.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "Libraries/SumoAvatar/Common/SumoAvatarManager_Attributes.h"
#include "AIProfileTypes.h"
#include "AIProfile.h"
#include "SlFile/Common/SlFile.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "SumoPlatformPlatform.h"
#include "Libraries/SeSumoTool/SumoToolEm/EmSumoToolNode.h"
#include "SoftResetManager.h"
#include "RaceNetworkManager.h"
#include "RaceNetReplay.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "VehicleAudioTweaks.h"
#include <string.h>
#include <stdio.h>

class SeMenu;

struct ModelViewerTooltip
{
	unsigned char m_shown;
	unsigned char m_pad[3];
	unsigned int m_texture;
	unsigned int m_text;
};

// one line of a menu's sub item list: the line's object in the tool's scene and its text
struct ModelViewerMenuItem
{
	unsigned int m_object; // +0x0
	unsigned int m_textObject; // +0x4
	CSizedStringGen* m_pText; // +0x8  made by OnUpdate
};

// one of the ten menus (0x28 bytes each). Guessed: the names.
struct ModelViewerMenu
{
	enum
	{
		kType_Start = 1,
		kType_Character = 2,
		kType_Environment = 3
	};

	int m_type; // +0x00  1 start, 2 character, 3 environment
	int m_selection; // +0x04  which of the manager's selections
	unsigned int m_object; // +0x08  the menu's entry (SELECTED_ON_START / _END key frames)
	unsigned int m_textObject; // +0x0C
	int m_itemCount; // +0x10
	ModelViewerMenuItem* m_pItems; // +0x14
	unsigned int m_openObject; // +0x18  played when the menu opens
	unsigned int m_openAnim; // +0x1C
	unsigned int m_listObject; // +0x20  the sub item list (ANIM_ON_START / _END)
	CSizedStringGen* m_pText; // +0x24  made by OnUpdate
};

namespace
{
	// the viewer's steps (OnUpdate); guessed names
	enum State
	{
		kState_WaitDatabase = 1,
		kState_LoadUI = 2,
		kState_WaitUI = 3,
		kState_Setup = 4,
		kState_Menu = 5,
		kState_CharacterItems = 6,
		kState_EnvironmentItems = 7
	};
}

extern const unsigned int g_ModelViewer_TooltipObjects[6][3] = {
	{ HASH_SCREEN_2_TIP_1_GROUP, HASH_SCREEN_2_BUTTON_IMG_1, HASH_SCREEN_2_TIP_TEXT_1 },
	{ HASH_SCREEN_2_TIP_2_GROUP, HASH_SCREEN_2_BUTTON_IMG_2, HASH_SCREEN_2_TIP_TEXT_2 },
	{ HASH_SCREEN_2_TIP_3_GROUP, HASH_SCREEN_2_BUTTON_IMG_3, HASH_SCREEN_2_TIP_TEXT_3 },
	{ HASH_SCREEN_2_TIP_4_GROUP, HASH_SCREEN_2_BUTTON_IMG_4, HASH_SCREEN_2_TIP_TEXT_4 },
	{ HASH_SCREEN_2_TIP_5_GROUP, HASH_SCREEN_2_BUTTON_IMG_5, HASH_SCREEN_2_TIP_TEXT_5 },
	{ HASH_SCREEN_2_TIP_6_GROUP, HASH_SCREEN_2_BUTTON_IMG_6, HASH_SCREEN_2_TIP_TEXT_6 }
}; // 0x009FBFE0

ModelViewerTooltip g_ModelViewer_Tooltips[6] = {
	{ 0,{ 0, 0, 0 }, HASH_Btn_360A_tga, HASH_TOOLTIP_PLAYANIM },
	{ 0,{ 0, 0, 0 }, HASH_Btn_360_leftright_tga, HASH_TOOLTIP_CHARACTER },
	{ 0,{ 0, 0, 0 }, HASH_Btn_360_left_bumper_tga, HASH_TOOLTIP_CHARANIMS },
	{ 0,{ 0, 0, 0 }, HASH_Btn_360Y_tga, HASH_TOOLTIP_TRANSFORM },
	{ 1,{ 0, 0, 0 }, Hash("Btn_360A.tga"), Hash("TOOL_TIP_18") },
	{ 1,{ 0, 0, 0 }, Hash("Btn_360B.tga"), Hash("TOOL_TIP_19") }
};  // 0x00B65958

// the character menus' lines and the environment menu's (object, text object, text)
ModelViewerMenuItem g_ModelViewer_CharacterItems[5] = {
	{ HASH_SCREEN_1_SUB_CHAR_1, HASH_SCREEN_1_SUB_CHAR_TEXT_1, 0 },
	{ HASH_SCREEN_1_SUB_CHAR_2, HASH_SCREEN_1_SUB_CHAR_TEXT_2, 0 },
	{ HASH_SCREEN_1_SUB_CHAR_3_SELECTED, HASH_SCREEN_1_SUB_CHAR_3_TEXT, 0 },
	{ HASH_SCREEN_1_SUB_CHAR_4, HASH_SCREEN_1_SUB_CHAR_TEXT_4, 0 },
	{ HASH_SCREEN_1_SUB_CHAR_5, HASH_SCREEN_1_SUB_CHAR_TEXT_5, 0 },
};  // 0x00B65730
ModelViewerMenuItem g_ModelViewer_EnvironmentItems[5] = {
	{ HASH_SCREEN_1_SUB_ENVIRO_1, HASH_SCREEN_1_SUB_ENVIRO_TEXT_1, 0 },
	{ HASH_SCREEN_1_SUB_ENVIRO_2, HASH_SCREEN_1_SUB_ENVIRO_TEXT_2, 0 },
	{ HASH_SCREEN_1_SUB_ENVIRO_3_SELECTED, HASH_SCREEN_1_SUB_ENVIRO_3_TEXT, 0 },
	{ HASH_SCREEN_1_SUB_ENVIRO_4, HASH_SCREEN_1_SUB_ENVIRO_TEXT_4, 0 },
	{ HASH_SCREEN_1_SUB_ENVIRO_5, HASH_SCREEN_1_SUB_ENVIRO_TEXT_5, 0 },
};  // 0x00B6576C
// the ten menus: eight character slots, the environment and the start menu
ModelViewerMenu g_ModelViewer_Menus[10] = {
	{ ModelViewerMenu::kType_Character, 0, HASH_SCREEN_1_CHAR_BAR_1_GROUP, HASH_SCREEN_1_CHAR_TEXT_1, 5, g_ModelViewer_CharacterItems, HASH_SCREEN_1_SUB_MENU_POS, HASH_POS1, HASH_SCREEN_1_SUB_MENU_CHAR_GROUP, 0 },
	{ ModelViewerMenu::kType_Character, 1, HASH_SCREEN_1_CHAR_BAR_2_GROUP, HASH_SCREEN_1_CHAR_TEXT_2, 5, g_ModelViewer_CharacterItems, HASH_SCREEN_1_SUB_MENU_POS, HASH_POS2, HASH_SCREEN_1_SUB_MENU_CHAR_GROUP, 0 },
	{ ModelViewerMenu::kType_Character, 2, HASH_SCREEN_1_CHAR_BAR_3_GROUP, HASH_SCREEN_1_CHAR_TEXT_3, 5, g_ModelViewer_CharacterItems, HASH_SCREEN_1_SUB_MENU_POS, HASH_POS3, HASH_SCREEN_1_SUB_MENU_CHAR_GROUP, 0 },
	{ ModelViewerMenu::kType_Character, 3, HASH_SCREEN_1_CHAR_BAR_4_GROUP, HASH_SCREEN_1_CHAR_TEXT_4, 5, g_ModelViewer_CharacterItems, HASH_SCREEN_1_SUB_MENU_POS, HASH_POS4, HASH_SCREEN_1_SUB_MENU_CHAR_GROUP, 0 },
	{ ModelViewerMenu::kType_Character, 4, HASH_SCREEN_1_CHAR_BAR_5_GROUP, HASH_SCREEN_1_CHAR_TEXT_5, 5, g_ModelViewer_CharacterItems, HASH_SCREEN_1_SUB_MENU_POS, HASH_POS5, HASH_SCREEN_1_SUB_MENU_CHAR_GROUP, 0 },
	{ ModelViewerMenu::kType_Character, 5, HASH_SCREEN_1_CHAR_BAR_6_GROUP, HASH_SCREEN_1_CHAR_TEXT_6, 5, g_ModelViewer_CharacterItems, HASH_SCREEN_1_SUB_MENU_POS, HASH_POS6, HASH_SCREEN_1_SUB_MENU_CHAR_GROUP, 0 },
	{ ModelViewerMenu::kType_Character, 6, HASH_SCREEN_1_CHAR_BAR_7_GROUP, HASH_SCREEN_1_CHAR_TEXT_7, 5, g_ModelViewer_CharacterItems, HASH_SCREEN_1_SUB_MENU_POS, HASH_POS7, HASH_SCREEN_1_SUB_MENU_CHAR_GROUP, 0 },
	{ ModelViewerMenu::kType_Character, 7, HASH_SCREEN_1_CHAR_BAR_8_GROUP, HASH_SCREEN_1_CHAR_TEXT_8, 5, g_ModelViewer_CharacterItems, HASH_SCREEN_1_SUB_MENU_POS, HASH_POS8, HASH_SCREEN_1_SUB_MENU_CHAR_GROUP, 0 },
	{ ModelViewerMenu::kType_Environment, 0, HASH_SCREEN_1_ENVIRO_BAR_1_GROUP, HASH_SCREEN_1_ENVIRO_TEXT_1, 5, g_ModelViewer_EnvironmentItems, 0, 0, HASH_SCREEN_1_SUB_MENU_ENVIRO_GROUP, 0 },
	{ ModelViewerMenu::kType_Start, 0, HASH_SCREEN_1_START_GROUP, 0, 0, 0, 0, 0, 0, 0 },
};  // 0x00B657A8

SeManagerBase* ModelViewer_FrontEndManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A41C

void ModelViewer_FrontEndManager::OnPostManagersInitialised()
{
	ResourceManager::Open();
}

void ModelViewer_FrontEndManager::OnClose()
{
}

void ModelViewer_FrontEndManager::OnRender()
{
}

// 0x005768C0 folded into FrontEndManager::OnOpen on PC (identical code)
int ModelViewer_FrontEndManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(this, 1);
	return 1;
}

// 0x00683080 folded into FrontEndManager::OnStopTrigger on PC (identical code)
void ModelViewer_FrontEndManager::OnStopTrigger()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug);
}

// 0x00689AB0 folded into RaceApp_FrontEndManager::OnGameStart on PC (identical code)
SeOnGameResult ModelViewer_FrontEndManager::OnGameStart(unsigned int flags)
{
	return SeManagerBase::OnGameStart(flags);
}

void ModelViewer_FrontEndManager::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszIcon = "Icons/Sonic.bmp";
}

// the six tool tips (their objects: the tip, its icon and its text, 12 bytes each; settings: shown, the icon texture
// and the text). A hidden tip is hidden; a shown one brings the tool tip group to its end key
// ("SCREEN_2\TOOL_TIPS_GROUP", "ANIM_ON_END"), is shown and takes its icon and text.
void ModelViewer_FrontEndManager::SetupTooltips()
{
	for (int i = 0; i < 6; ++i)
	{
		if (g_ModelViewer_Tooltips[i].m_shown != 0)
		{
			EmSumoToolManager* const tool = EmSumoToolManager::ms_pSE_RTTI_SINGLETON;
			tool->GetSceneManager()->MoveObjectToKeyFrame(Hash("SCREEN_2\\TOOL_TIPS_GROUP"), Hash("ANIM_ON_END"), PLAYBACK_LINEAR, true);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ShowObject(g_ModelViewer_TooltipObjects[i][0], true);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->SetNewTexture(g_ModelViewer_TooltipObjects[i][1], g_ModelViewer_Tooltips[i].m_texture);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ChangeTextObjectString(g_ModelViewer_TooltipObjects[i][2], g_ModelViewer_Tooltips[i].m_text);
		}
		else
		{
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(g_ModelViewer_TooltipObjects[i][0], true);
		}
	}
}

int ModelViewer_FrontEndManager::FindInList(const std::vector<SlStringT<char> >& list, const char* name)
{
	for (unsigned int i = 0; i < list.size(); ++i)
	{
		if (strcmp(list[i].GetFilename(), name) == 0)
		{
			return static_cast<int>(i);
		}
	}
	return -1;
}

void ModelViewer_FrontEndManager::UpdateMenu_CharacterSubItemList()
{
	for (int i = 0; i < g_ModelViewer_Menus[m_currentMenu].m_itemCount; ++i)
	{
		const unsigned int line = m_selections[g_ModelViewer_Menus[m_currentMenu].m_selection] - 2 + i;
		if (line < m_carList.size())
		{
			const RacerInfo* const info = GameDatabase::GetRacer(m_carList[line].GetFilename());
			if (info != 0)
			{
				sprintf(g_ModelViewer_Menus[m_currentMenu].m_pItems[i].m_pText->m_pBuffer, "%s", info->m_pDisplayName);
			}
			else
			{
				sprintf(g_ModelViewer_Menus[m_currentMenu].m_pItems[i].m_pText->m_pBuffer, "*![%s]!*", m_carList[line].GetFilename());
			}
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ShowObject(g_ModelViewer_Menus[m_currentMenu].m_pItems[i].m_object, true);
		}
		else
		{
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(g_ModelViewer_Menus[m_currentMenu].m_pItems[i].m_object, true);
		}
	}
}

void ModelViewer_FrontEndManager::UpdateMenu_EnvironmentSubItemList()
{
	for (int i = 0; i < g_ModelViewer_Menus[m_currentMenu].m_itemCount; ++i)
	{
		const unsigned int line = m_selections[8] - 2 + i;
		if (line < m_trackList.size())
		{
			const TrackInfo* const info = GameDatabase::GetTrack(m_trackList[line].GetFilename());
			if (info != 0)
			{
				sprintf(g_ModelViewer_Menus[m_currentMenu].m_pItems[i].m_pText->m_pBuffer, "%s", info->m_pDisplayName);
			}
			else
			{
				sprintf(g_ModelViewer_Menus[m_currentMenu].m_pItems[i].m_pText->m_pBuffer, "*![%s]!*", m_trackList[line].GetFilename());
			}
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ShowObject(g_ModelViewer_Menus[m_currentMenu].m_pItems[i].m_object, true);
		}
		else
		{
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(g_ModelViewer_Menus[m_currentMenu].m_pItems[i].m_object, true);
		}
	}
}

void ModelViewer_FrontEndManager::PopulateTrackList()
{
	const SlStringT<char> directory("Data/Levels");
	PopulateAFileList(&m_trackList, directory);
}

void ModelViewer_FrontEndManager::PopulateCharacterList()
{
	const SlStringT<char> directory("Data/Characters");
	PopulateAFileList(&m_characterList, directory);
}

// the model viewer front end starts switched off (node flags 1 .. 8 clear).
int ModelViewer_FrontEndManager::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug);
	return 1;
}

// A menu's selection moved by the first pad: the buttons (held too if repeat is set), and the stick
// at most every half second. Returns which button was pressed: 1 accept, 2, 3, 4 others, or 0.
int ModelViewer_FrontEndManager::MoveSelection(int* selection, int first, int count, char wrap, char repeat)
{
	static float stickTimer;  // 0x00BC7B24
	SlInputDevice* const device = g_pInputDevices->empty() ? 0 : g_pInputDevices->front();
	if (device != 0)
	{
		if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_DPadUp) != 0 ||
			(repeat != 0 && (device->m_pPadChannels[device->GetCleanedFocusChannelRead(10)].m_held & SlGamepadButton_DPadUp) != 0))
		{
			if (*selection > first)
			{
				--*selection;
			}
			else if (wrap != 0)
			{
				*selection = count - 1;
			}
		}
		if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_DPadDown) != 0 ||
			(repeat != 0 && (device->m_pPadChannels[device->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_DPadDown) != 0))
		{
			if (*selection < count - 1)
			{
				++*selection;
			}
			else if (wrap != 0)
			{
				*selection = 0;
			}
		}
	}
	if (stickTimer > 0.0f)
	{
		stickTimer -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	}
	else
	{
		if (device == 0)
		{
			return 0;
		}
		if (device->m_pPadChannels[device->GetCleanedFocusChannelRead(10)].m_stickY > 0.0f)
		{
			if (*selection > first)
			{
				--*selection;
			}
			else if (wrap != 0)
			{
				*selection = count - 1;
			}
			stickTimer = 0.5f;
		}
		if (device->m_pPadChannels[device->GetCleanedFocusChannelRead(10)].m_stickY < 0.0f)
		{
			if (*selection < count - 1)
			{
				++*selection;
			}
			else if (wrap != 0)
			{
				*selection = 0;
			}
			stickTimer = 0.5f;
		}
	}
	if (device != 0)
	{
		if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_A) != 0 ||
			(device->m_pPadChannels[device->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_Start) != 0)
		{
			return 1;
		}
		if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_X) != 0)
		{
			return 2;
		}
		if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_Y) != 0)
		{
			return 3;
		}
		if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_B) != 0)
		{
			return 4;
		}
	}
	return 0;
}

// the main render node clears to the model viewer's colour and the front end switches on (flags 1 .. 8).
void ModelViewer_FrontEndManager::OnTrigger()
{
	SeWindowManager::GetDefaultWindow().Get()->m_backgroundColour = SlColourStatic<SlColourfRGBA>::BLUE;
	ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug, 0);
}

// The model viewer front end's destructor: its four name lists (std::vector<SlStringT<char> >) go before the manager's.
ModelViewer_FrontEndManager::~ModelViewer_FrontEndManager()
{
}

// the viewer's steps. 1: once the files and the game database are loaded, the lists
// are filled and the front end shows (only outside tool mode); 2: the animation viewer's resources
// are loaded and the main render node switched on; 3: once loaded, both screens are made, every
// menu and sub item line gets its text (the character / environment chosen, "- None -" for none)
// and the menus fade in; 4: once the character group has finished, the first menu is selected and
// the "ApprovalsViewer" event's racer / track groups kept; 5: moving between the menus, and
// confirming: the start menu races the event with the chosen characters on the chosen track, a
// character or environment menu opens its list (6 / 7, button 4 on a character menu clears it);
// 6 / 7: moving through the open list until it is confirmed (back to 5).
void ModelViewer_FrontEndManager::OnUpdate()
{
	switch (m_state)
	{
	case kState_WaitDatabase:
		if (SlFile_IsReady() && GameDatabase::m_CurrentState == GameDatabase::kLoadState_Loaded)
		{
			OnInitialiseCompleted();
			if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
			{
				ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug);
			}
			else
			{
				ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug, 0);
			}
			m_state = kState_LoadUI;
		}
		break;
	case kState_LoadUI:
	{
		m_currentMenu = 0;
		g_pResourceManager->LoadResource(SlStringT<char>("UI\\ViewerModel\\AnimViewer"), ::eResourceType_SumoTool, false);
		const SePtr<SeWindowNode> node = SeWindowManager::GetDefaultWindow();
		SeNodeBase* const render = node.Get();
		render->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
		m_state = kState_WaitUI;
		break;
	}
	case kState_WaitUI:
		if (g_pResourceManager->IsLoading(SlStringT<char>("UI\\ViewerModel\\AnimViewer")) == 0)
		{
			m_state = kState_Setup;
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->CreateScene(Hash("SCREEN_1"), true, 0);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->CreateScene(Hash("SCREEN_2"), true, 0);
			for (int m = 0; m < 10; ++m)
			{
				ModelViewerMenu* const menu = &g_ModelViewer_Menus[m];
				if (menu->m_pText == 0 && menu->m_textObject != 0)
				{
					menu->m_pText = new CSizedStringGen(64);
					EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ChangeTextObjectString(menu->m_textObject, menu->m_pText);
					switch (menu->m_type)
					{
					case ModelViewerMenu::kType_Environment:
					{
						const TrackInfo* const track = GameDatabase::GetTrack(m_trackList[m_selections[8]].GetFilename());
						if (track != 0)
						{
							sprintf(menu->m_pText->m_pBuffer, "%s", track->m_pDisplayName);
						}
						else
						{
							sprintf(menu->m_pText->m_pBuffer, "*![%s]!*", m_trackList[m_selections[8]].GetFilename());
						}
						break;
					}
					case ModelViewerMenu::kType_Character:
						sprintf(menu->m_pText->m_pBuffer, "- None -");
						if (m_selections[menu->m_selection] != -1)
						{
							const RacerInfo* const racer = GameDatabase::GetRacer(m_carList[m_selections[menu->m_selection]].GetFilename());
							if (racer != 0)
							{
								sprintf(menu->m_pText->m_pBuffer, "%s", racer->m_pDisplayName);
							}
							else
							{
								sprintf(menu->m_pText->m_pBuffer, "*![%s]!*", m_carList[m_selections[menu->m_selection]].GetFilename());
							}
						}
						break;
					}
					if (menu->m_pItems != 0)
					{
						for (int i = 0; i < menu->m_itemCount; ++i)
						{
							ModelViewerMenuItem& item = menu->m_pItems[i];
							if (item.m_pText == 0 && item.m_textObject != 0)
							{
								item.m_pText = new CSizedStringGen(64);
								EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ChangeTextObjectString(item.m_textObject, item.m_pText);
							}
						}
					}
				}
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(menu->m_object, Hash("SELECTED_ON_START"),
					Hash("SELECTED_ON_START"), PLAYBACK_LINEAR, true);
			}
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hash("SCREEN_1\\SELECT_CHARACTER_FADE"),
				Hash("FADE_START"), Hash("FADE_START"), PLAYBACK_LINEAR, false);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hash("SCREEN_1\\SELECT_ENVIRO_FADE"),
				Hash("FADE_START"), Hash("FADE_START"), PLAYBACK_LINEAR, false);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hash("SCREEN_1\\SELECT_CHARACTER_GROUP"),
				Hash("ANIM_ON_START"), Hash("ANIM_ON_END"), PLAYBACK_LINEAR, true);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hash("SCREEN_1\\SELECT_ENVIRO_GROUP"),
				Hash("ANIM_ON_START"), Hash("ANIM_ON_END"), PLAYBACK_LINEAR, true);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hash("SCREEN_1\\START_GROUP"),
				Hash("ANIM_ON_START"), Hash("ANIM_ON_END"), PLAYBACK_LINEAR, true);
		}
		break;
	case kState_Setup:
	{
		if (EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsSceneCreated(Hash("SCREEN_1")) != 0 &&
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsObjectAnimFinished(Hash("SCREEN_1\\SELECT_CHARACTER_GROUP")) == 0)
		{
			break;
		}
		for (int m = 0; m < 10; ++m)
		{
			ModelViewerMenu* const menu = &g_ModelViewer_Menus[m];
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(menu->m_object, Hash("SELECTED_ON_START"),
				Hash("SELECTED_ON_START"), PLAYBACK_LINEAR, true);
		}
		m_currentMenu = 0;
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->MoveObjectToKeyFrame(g_ModelViewer_Menus[m_currentMenu].m_object,
			Hash("SELECTED_ON_END"), PLAYBACK_LINEAR, true);
		SlStringT<char> eventName;
		eventName = "ApprovalsViewer";
		const EventInfo* const event = GameDatabase::GetEvent(eventName);
		if (event != 0)
		{
			m_pRacerGroup = GameDatabase_GetGroupData(event->m_humanRacer1);
			m_pTrackGroup = GameDatabase_GetGroupData(event->m_tracks[0]);
		}
		SetupTooltips();
		m_state = kState_Menu;
		break;
	}
	case kState_CharacterItems:
		if (EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsSceneCreated(Hash("SCREEN_1")) != 0 &&
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsObjectAnimFinished(g_ModelViewer_Menus[m_currentMenu].m_listObject) == 0)
		{
			break;
		}
		m_editingMenu = m_currentMenu;
		if (MoveSelection(&m_selections[m_currentMenu], 0, static_cast<int>(m_carList.size()), 1, 0) != 0)
		{
			if (m_selections[m_editingMenu] != -1 && m_selections[g_ModelViewer_Menus[m_currentMenu].m_selection] >= 0)
			{
				const RacerInfo* const racer = GameDatabase::GetRacer(m_carList[m_selections[g_ModelViewer_Menus[m_currentMenu].m_selection]].GetFilename());
				if (racer != 0)
				{
					sprintf(g_ModelViewer_Menus[m_currentMenu].m_pText->m_pBuffer, "%s", racer->m_pDisplayName);
				}
				else
				{
					sprintf(g_ModelViewer_Menus[m_currentMenu].m_pText->m_pBuffer, "*![%s]!*",
						m_carList[m_selections[g_ModelViewer_Menus[m_currentMenu].m_selection]].GetFilename());
				}
			}
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_ModelViewer_Menus[m_currentMenu].m_listObject, Hash("ANIM_ON_END"), Hash("ANIM_ON_START"), PLAYBACK_LINEAR, true);
			m_state = kState_Menu;
		}
		UpdateMenu_CharacterSubItemList();
		break;
	case kState_EnvironmentItems:
		if (EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsSceneCreated(Hash("SCREEN_1")) != 0 &&
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsObjectAnimFinished(g_ModelViewer_Menus[m_currentMenu].m_listObject) == 0)
		{
			break;
		}
		if (MoveSelection(&m_selections[8], 0, static_cast<int>(m_trackList.size()), 1, 0) != 0)
		{
			if (m_selections[8] != -1)
			{
				const TrackInfo* const track = GameDatabase::GetTrack(m_trackList[m_selections[8]].GetFilename());
				if (track != 0)
				{
					sprintf(g_ModelViewer_Menus[m_currentMenu].m_pText->m_pBuffer, "%s", track->m_pDisplayName);
				}
				else
				{
					sprintf(g_ModelViewer_Menus[m_currentMenu].m_pText->m_pBuffer, "*![%s]!*", m_trackList[m_selections[8]].GetFilename());
				}
			}
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_ModelViewer_Menus[m_currentMenu].m_listObject, Hash("ANIM_ON_END"), Hash("ANIM_ON_START"), PLAYBACK_LINEAR, true);
			m_state = kState_Menu;
		}
		UpdateMenu_EnvironmentSubItemList();
		break;
	case kState_Menu:
	{
		if (EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsSceneCreated(Hash("SCREEN_1")) != 0 &&
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsObjectAnimFinished(g_ModelViewer_Menus[m_currentMenu].m_listObject) == 0)
		{
			break;
		}
		const int previous = m_currentMenu;
		const int pressed = MoveSelection(&m_currentMenu, 0, 10, 1, 0);
		if (pressed != 0)
		{
			const ModelViewerMenu& menu = g_ModelViewer_Menus[m_currentMenu];
			switch (menu.m_type)
			{
			case ModelViewerMenu::kType_Environment:
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(menu.m_openObject, menu.m_openAnim, menu.m_openAnim, PLAYBACK_LINEAR, false);
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_ModelViewer_Menus[m_currentMenu].m_listObject, Hash("ANIM_ON_START"), Hash("ANIM_ON_END"), PLAYBACK_LINEAR, true);
				UpdateMenu_EnvironmentSubItemList();
				m_state = kState_EnvironmentItems;
				break;
			case ModelViewerMenu::kType_Character:
				if (pressed == 4)
				{
					m_selections[m_currentMenu] = -1;
					sprintf(g_ModelViewer_Menus[m_currentMenu].m_pText->m_pBuffer, "- None -");
					UpdateMenu_CharacterSubItemList();
				}
				else
				{
					EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(menu.m_openObject, menu.m_openAnim, menu.m_openAnim, PLAYBACK_LINEAR, false);
					EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(g_ModelViewer_Menus[m_currentMenu].m_listObject, Hash("ANIM_ON_START"), Hash("ANIM_ON_END"), PLAYBACK_LINEAR, true);
					if (m_selections[m_currentMenu] < 0)
					{
						m_selections[m_currentMenu] = m_selectedCar;
					}
					UpdateMenu_CharacterSubItemList();
					m_state = kState_CharacterItems;
				}
				break;
			case ModelViewerMenu::kType_Start:
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->KillScene(Hash("SCREEN_2"));
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->KillScene(Hash("SCREEN_1"));
				GameManager* const game = GameManager::ms_pSE_RTTI_SINGLETON;
				if (game != 0)
				{
					const SlStringT<char> eventName("ApprovalsViewer");
					g_GameConfig.Reset();
					g_GameConfig.SetEventInfo(eventName);
					for (int i = 0; i < 8; ++i)
					{
						if (m_selections[i] >= 0)
						{
							g_GameConfig.AddCar(SlStringT<char>(m_carList[m_selections[i]].GetFilename()), EControlType_AI, 0);
						}
					}
					g_GameConfig.AddTrack(SlStringT<char>(m_trackList[m_selections[8]].GetFilename()), false);
					game->OnTrigger();
					OnStopTrigger();
				}
				break;
			}
		}
		if (previous != m_currentMenu)
		{
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->MoveObjectToKeyFrame(g_ModelViewer_Menus[previous].m_object,
				Hash("SELECTED_ON_START"), PLAYBACK_LINEAR, true);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->MoveObjectToKeyFrame(g_ModelViewer_Menus[m_currentMenu].m_object,
				Hash("SELECTED_ON_END"), PLAYBACK_LINEAR, true);
		}
		break;
	}
	}
}

ModelViewer_FrontEndManager::ModelViewer_FrontEndManager()
{
	m_currentMenu = 0;
	m_unknownD8 = 0;
	m_selections[8] = 0;
	m_editingMenu = 0;
	m_unknown108 = 0xFFFFFFFF;
	m_state = kState_WaitDatabase;
	m_unknownDC = 1;
	m_pTrackGroup = 0;
	m_pRacerGroup = 0;
	m_iPriority = 0xFFFFFF;
	m_selections[0] = 0;
}

SE_RTTI* ModelViewer_FrontEndManager::GetSE_RTTI() const
{
	return &ModelViewer_FrontEndManager::m_SE_RTTI;
}

SE_RTTI* ModelViewer_FrontEndManager::GetSE_RTTIPtr() const
{
	return &ModelViewer_FrontEndManager::m_SE_RTTI;
}

SeManagerBase* ModelViewer_FrontEndManager::GetManager() const
{
	SeManagerBase* const* const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int ModelViewer_FrontEndManager::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int ModelViewer_FrontEndManager::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void ModelViewer_FrontEndManager::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// The car list is the character directories; when the car list is filtered, only racers ready for approval are kept.
void ModelViewer_FrontEndManager::PopulateCarList()
{
	std::vector<SlStringT<char> > files;
	PopulateAFileList(&files, SlStringT<char>("Data/Characters"));
	if (GameManager::ms_pSE_RTTI_SINGLETON->m_carListFiltered != 0)
	{
		for (unsigned int i = 0; i < files.size(); ++i)
		{
			const RacerInfo* const racer = GameDatabase::GetRacer(files[i].GetFilename());
			if (racer != 0 && racer->m_readyForApproval != 0)
			{
				m_carList.push_back(files[i]);
			}
		}
	}
	else
	{
		for (unsigned int i = 0; i < files.size(); ++i)
		{
			m_carList.push_back(files[i]);
		}
	}
}

// The lists filled, the animation viewer's track and Tails (or the car on the command line) chosen, and
// nothing else selected yet.
void ModelViewer_FrontEndManager::OnInitialiseCompleted()
{
	PopulateCarList();
	PopulateTrackList();
	PopulateCharacterList();
	int found = FindInList(m_trackList, "animationviewer");
	m_selections[8] = found;
	if (found == -1)
	{
		m_selections[8] = 0;
	}
	m_selectedCar = FindInList(m_carList, "tails");
	const SeAppCmdLineArg* const arg = SeApp::ms_pSingleton->FindCommandLineArg("Car");
	if (arg != 0)
	{
		found = FindInList(m_carList, arg->GetValue(0).AsChar());
		if (found != -1)
		{
			m_selectedCar = found;
		}
	}
	m_selections[1] = -1;
	m_selections[2] = -1;
	m_selections[3] = -1;
	m_selections[4] = -1;
	m_selections[5] = -1;
	m_selections[6] = -1;
	m_selections[7] = -1;
	m_selections[0] = m_selectedCar;
}
