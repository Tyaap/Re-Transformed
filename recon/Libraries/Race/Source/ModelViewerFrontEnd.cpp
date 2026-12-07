#include "GameDatabase.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/ModelViewerFrontEnd.h"

#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ToolSceneManager.h"
#include <string.h>
#include "TextHashes.h"
#include "SeCore/Common/SePtr.h"
#include "SeRender/Common/SeWindow.h"
#include "SeRender/Common/SeWindowManager.inl"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlPadChannelState.h"
#include "SlInput/Common/SlInputDevice.h"
#include "SeCore/Common/SeClockManager.h"

#include <stdio.h>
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
#include "Libraries/Race/Source/RaceAppFrontEnd.h"
#include "Libraries/MemoryCard/Common/SeMemoryCardManager.h"
#include "SlInput/Common/SlGamepadTouchTilt_Platform.h"

#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "Libraries/SumoAvatar/Common/SumoAvatarManager_Attributes.h"
#include "AIProfileTypes.h"
#include "Libraries/Race/Source/AIProfile.h"
#include "SlFile/Common/SlFile.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "SumoPlatformPlatform.h"
#include "Libraries/SeSumoTool/SumoToolEm/EmSumoToolNode.h"
#include "SoftResetManager.h"
#include "RaceNetworkManager.h"
#include "RaceNetReplay.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SeMenu;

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

extern const unsigned int g_ModelViewer_TooltipObjects[6][3] = { { 0x665E642B, 0x33AB2970, 0xEA25F11E },{ 0x933B4F30, 0x45A7C380, 0x70229B72 },{ 0xC9EC7C8, 0x783C95DB, 0x3E12CC },{ 0xCF4E6F64, 0x86A98987, 0x41D7937F },{ 0x472F6BFB, 0x77460C89, 0x286B768E },{ 0xFDA97ABD, 0xF513BA21, 0xFC2E0403 } }; // 0x009FBFE0

struct ModelViewerTooltip
{
	unsigned char m_shown;
	unsigned char m_pad[3];
	unsigned int m_texture;
	unsigned int m_text;
};
ModelViewerTooltip g_ModelViewer_Tooltips[6] = {
	{ 0,{ 0, 0, 0 }, 0xB20EB64Au, 0xBBB9A874u },    // "Btn_360A.tga"
	{ 0,{ 0, 0, 0 }, 0xA2DF74CEu, 0x9756E2A5u },
	{ 0,{ 0, 0, 0 }, 0xFF2BC750u, 0xB117E52Eu },
	{ 0,{ 0, 0, 0 }, 0x45676FF0, 0xB971AA92u },
	{ 1,{ 0, 0, 0 }, Hash("Btn_360A.tga"), Hash("TOOL_TIP_18") },
	{ 1,{ 0, 0, 0 }, Hash("Btn_360B.tga"), Hash("TOOL_TIP_19") }
};                        // 0x00B65958

// one line of a menu's sub item list: the line's object in the tool's scene and its text
struct ModelViewerMenuItem
{
	unsigned int m_object;          // +0x0
	unsigned int m_textObject;      // +0x4
	CSizedStringGen* m_pText;     // +0x8  made by OnUpdate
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

	int m_type;                     // +0x00  1 start, 2 character, 3 environment
	int m_selection;                // +0x04  which of the manager's selections
	unsigned int m_object;          // +0x08  the menu's entry (SELECTED_ON_START / _END key frames)
	unsigned int m_textObject;      // +0x0C
	int m_itemCount;                // +0x10
	ModelViewerMenuItem* m_pItems;  // +0x14
	unsigned int m_openObject;      // +0x18  played when the menu opens
	unsigned int m_openAnim;        // +0x1C
	unsigned int m_listObject;      // +0x20  the sub item list (ANIM_ON_START / _END)
	CSizedStringGen* m_pText;     // +0x24  made by OnUpdate
};

// the character menus' lines and the environment menu's (object, text object, text)
ModelViewerMenuItem g_ModelViewer_CharacterItems[5] = {
	{ 0x1AD76B96, 0x3BDF7155, 0 },
	{ 0x9421D47F, 0x0136B506, 0 },
	{ 0xA4EDF840, 0xA9BCE964, 0 },
	{ 0xB3CF89B0, 0x4ECDFD73, 0 },
	{ 0xEC3524F2, 0x10265E34, 0 },
};    // 0x00B65730
ModelViewerMenuItem g_ModelViewer_EnvironmentItems[5] = {
	{ 0x4FAB4F75, 0x92F99850, 0 },
	{ 0x2D82C116, 0xACB15F33, 0 },
	{ 0x62B7507B, 0x7DD4A036, 0 },
	{ 0x868B8ADE, 0x2ACE05C5, 0 },
	{ 0x756E3B72, 0x7D4401AB, 0 },
};    // 0x00B6576C
// the ten menus: eight character slots, the environment and the start menu
ModelViewerMenu g_ModelViewer_Menus[10] = {
	{ ModelViewerMenu::kType_Character, 0, 0xED43BE45, 0xB8F33E30, 5, g_ModelViewer_CharacterItems, 0xD921237F, HASH_POS1, 0xE9B49B27, 0 },
	{ ModelViewerMenu::kType_Character, 1, 0xD4DD6BB4, 0xE5A146A6, 5, g_ModelViewer_CharacterItems, 0xD921237F, HASH_POS2, 0xE9B49B27, 0 },
	{ ModelViewerMenu::kType_Character, 2, 0xE1EC3079, 0xC51E9ED1, 5, g_ModelViewer_CharacterItems, 0xD921237F, HASH_POS3, 0xE9B49B27, 0 },
	{ ModelViewerMenu::kType_Character, 3, 0x9F722DFC, 0x8175A468, 5, g_ModelViewer_CharacterItems, 0xD921237F, HASH_POS4, 0xE9B49B27, 0 },
	{ ModelViewerMenu::kType_Character, 4, 0x36FB8B53, 0x3F5EBA1E, 5, g_ModelViewer_CharacterItems, 0xD921237F, HASH_POS5, 0xE9B49B27, 0 },
	{ ModelViewerMenu::kType_Character, 5, 0xB251549E, 0x586E728A, 5, g_ModelViewer_CharacterItems, 0xD921237F, HASH_POS6, 0xE9B49B27, 0 },
	{ ModelViewerMenu::kType_Character, 6, 0x73F86C98, 0x4AFA2DF1, 5, g_ModelViewer_CharacterItems, 0xD921237F, HASH_POS7, 0xE9B49B27, 0 },
	{ ModelViewerMenu::kType_Character, 7, 0x194710A3, 0xA79EDC06, 5, g_ModelViewer_CharacterItems, 0xD921237F, HASH_POS8, 0xE9B49B27, 0 },
	{ ModelViewerMenu::kType_Environment, 0, 0x0E0EE7AB, 0x3974A1D7, 5, g_ModelViewer_EnvironmentItems, 0, 0, 0xF45F2EF6, 0 },
	{ ModelViewerMenu::kType_Start, 0, HASH_SCREEN_1_START_GROUP, 0, 0, 0, 0, 0, 0, 0 },
};    // 0x00B657A8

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
	SeApp::ms_pSingleton->AddCallback(static_cast<SeManagerBase*>(this), 1);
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

// The run-time class information accessors of the node classes above: GetManager returns the manager the class' SE_RTTI block points
// at, when set, GetManagerListVisible and Get/SetMetaFileSerialise read or write words of the block and GetSE_RTTI returns the block
// itself. The blocks are statics; each is declared extern below.
// The g_<Class>_RTTI names are descriptive.

void ModelViewer_FrontEndManager::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	m_SE_RTTI.m_pszIcon = "Icons/Sonic.bmp";
}

// SetupTooltips: the six tool tips (their objects: the tip, its icon and its text, 12 bytes each; settings: shown, the icon texture and
// the text). A hidden tip is hidden; a shown one brings the tool tip group to its end key ("SCREEN_2\TOOL_TIPS_GROUP", "ANIM_ON_END"),
// is shown and takes its icon and text.
void ModelViewer_FrontEndManager::SetupTooltips()
{
	for (int i = 0; i < 6; ++i)
	{
		if (g_ModelViewer_Tooltips[i].m_shown != 0)
		{
			EmSumoToolManager* const tool = EmSumoToolManager::ms_pSE_RTTI_SINGLETON;
			tool->GetSceneManager()->MoveObjectToKeyFrame(Hash("SCREEN_2\\TOOL_TIPS_GROUP"), Hash("ANIM_ON_END"), PLAYBACK_LINEAR, true);
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ShowObject(g_ModelViewer_TooltipObjects[i][0], true);
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->SetNewTexture(g_ModelViewer_TooltipObjects[i][1], g_ModelViewer_Tooltips[i].m_texture);
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ChangeTextObjectString(g_ModelViewer_TooltipObjects[i][2], g_ModelViewer_Tooltips[i].m_text);
		}
		else
		{
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(g_ModelViewer_TooltipObjects[i][0], true);
		}
	}
}

int ModelViewer_FrontEndManager::FindInList(const ::std::vector<SlStringT<char> >& list, const char* name)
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
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ShowObject(g_ModelViewer_Menus[m_currentMenu].m_pItems[i].m_object, true);
		}
		else
		{
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideObject(g_ModelViewer_Menus[m_currentMenu].m_pItems[i].m_object, true);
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
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ShowObject(g_ModelViewer_Menus[m_currentMenu].m_pItems[i].m_object, true);
		}
		else
		{
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideObject(g_ModelViewer_Menus[m_currentMenu].m_pItems[i].m_object, true);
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

// OnCreate: the model viewer front end starts switched off (node flags 1 .. 8 clear).

int ModelViewer_FrontEndManager::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug);
	return 1;
}

// A menu's selection moved by the first pad: the buttons (held too if repeat is set), and the stick
// at most every half second. Returns which button was pressed: 1 accept, 2, 3, 4 others, or 0.

int ModelViewer_FrontEndManager::MoveSelection(int* selection, int first, int count, char wrap, char repeat)
{
	static float stickTimer;    // 0x00BC7B24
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

// OnTrigger: the main render node clears to the model viewer's colour and the front end switches on (flags 1 .. 8).

void ModelViewer_FrontEndManager::OnTrigger()
{
	SeWindowManager::GetDefaultWindow().Get()->m_backgroundColour = SlColourStatic<SlColourfRGBA>::BLUE;
	ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug, 0);
}

// The model viewer front end's destructor: its four name lists (std::vector<SlStringT<char> >) go before the manager's.
ModelViewer_FrontEndManager::~ModelViewer_FrontEndManager()
{
}

// OnUpdate: the viewer's steps. 1: once the files and the game database are loaded, the lists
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
		const SePtr<SeWindowNode > node = SeWindowManager::GetDefaultWindow();
		SeNodeBase* const render = node.Get();
		render->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
		m_state = kState_WaitUI;
		break;
	}
	case kState_WaitUI:
		if (g_pResourceManager->IsLoading(SlStringT<char>("UI\\ViewerModel\\AnimViewer")) == 0)
		{
			m_state = kState_Setup;
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->CreateScene(Hash("SCREEN_1"), true, 0);
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->CreateScene(Hash("SCREEN_2"), true, 0);
			for (int m = 0; m < 10; ++m)
			{
				ModelViewerMenu* const menu = &g_ModelViewer_Menus[m];
				if (menu->m_pText == 0 && menu->m_textObject != 0)
				{
					menu->m_pText = new CSizedStringGen(0x40);
					static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ChangeTextObjectString(menu->m_textObject, menu->m_pText);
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
								item.m_pText = new CSizedStringGen(0x40);
								static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ChangeTextObjectString(item.m_textObject, item.m_pText);
							}
						}
					}
				}
				static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(menu->m_object, Hash("SELECTED_ON_START"), Hash("SELECTED_ON_START"), PLAYBACK_LINEAR, true);
			}
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(Hash("SCREEN_1\\SELECT_CHARACTER_FADE"), Hash("FADE_START"), Hash("FADE_START"), PLAYBACK_LINEAR, false);
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(Hash("SCREEN_1\\SELECT_ENVIRO_FADE"), Hash("FADE_START"), Hash("FADE_START"), PLAYBACK_LINEAR, false);
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(Hash("SCREEN_1\\SELECT_CHARACTER_GROUP"), Hash("ANIM_ON_START"), Hash("ANIM_ON_END"), PLAYBACK_LINEAR, true);
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(Hash("SCREEN_1\\SELECT_ENVIRO_GROUP"), Hash("ANIM_ON_START"), Hash("ANIM_ON_END"), PLAYBACK_LINEAR, true);
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(Hash("SCREEN_1\\START_GROUP"), Hash("ANIM_ON_START"), Hash("ANIM_ON_END"), PLAYBACK_LINEAR, true);
		}
		break;
	case kState_Setup:
	{
		if (static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsSceneCreated(Hash("SCREEN_1")) != 0 &&
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsObjectAnimFinished(Hash("SCREEN_1\\SELECT_CHARACTER_GROUP")) == 0)
		{
			break;
		}
		for (int m = 0; m < 10; ++m)
		{
			ModelViewerMenu* const menu = &g_ModelViewer_Menus[m];
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(menu->m_object, Hash("SELECTED_ON_START"), Hash("SELECTED_ON_START"), PLAYBACK_LINEAR, true);
		}
		m_currentMenu = 0;
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->MoveObjectToKeyFrame(g_ModelViewer_Menus[m_currentMenu].m_object, Hash("SELECTED_ON_END"), PLAYBACK_LINEAR, true);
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
		if (static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsSceneCreated(Hash("SCREEN_1")) != 0 &&
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsObjectAnimFinished(g_ModelViewer_Menus[m_currentMenu].m_listObject) == 0)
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
					sprintf(g_ModelViewer_Menus[m_currentMenu].m_pText->m_pBuffer, "*![%s]!*", m_carList[m_selections[g_ModelViewer_Menus[m_currentMenu].m_selection]].GetFilename());
				}
			}
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(g_ModelViewer_Menus[m_currentMenu].m_listObject, Hash("ANIM_ON_END"), Hash("ANIM_ON_START"), PLAYBACK_LINEAR, true);
			m_state = kState_Menu;
		}
		UpdateMenu_CharacterSubItemList();
		break;
	case kState_EnvironmentItems:
		if (static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsSceneCreated(Hash("SCREEN_1")) != 0 &&
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsObjectAnimFinished(g_ModelViewer_Menus[m_currentMenu].m_listObject) == 0)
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
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(g_ModelViewer_Menus[m_currentMenu].m_listObject, Hash("ANIM_ON_END"), Hash("ANIM_ON_START"), PLAYBACK_LINEAR, true);
			m_state = kState_Menu;
		}
		UpdateMenu_EnvironmentSubItemList();
		break;
	case kState_Menu:
	{
		if (static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsSceneCreated(Hash("SCREEN_1")) != 0 &&
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsObjectAnimFinished(g_ModelViewer_Menus[m_currentMenu].m_listObject) == 0)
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
				static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(menu.m_openObject, menu.m_openAnim, menu.m_openAnim, PLAYBACK_LINEAR, false);
				static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(g_ModelViewer_Menus[m_currentMenu].m_listObject, Hash("ANIM_ON_START"), Hash("ANIM_ON_END"), PLAYBACK_LINEAR, true);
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
					static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(menu.m_openObject, menu.m_openAnim, menu.m_openAnim, PLAYBACK_LINEAR, false);
					static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(g_ModelViewer_Menus[m_currentMenu].m_listObject, Hash("ANIM_ON_START"), Hash("ANIM_ON_END"), PLAYBACK_LINEAR, true);
					if (m_selections[m_currentMenu] < 0)
					{
						m_selections[m_currentMenu] = m_selectedCar;
					}
					UpdateMenu_CharacterSubItemList();
					m_state = kState_CharacterItems;
				}
				break;
			case ModelViewerMenu::kType_Start:
				static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->KillScene(Hash("SCREEN_2"));
				static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->KillScene(Hash("SCREEN_1"));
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
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->MoveObjectToKeyFrame(g_ModelViewer_Menus[previous].m_object, Hash("SELECTED_ON_START"), PLAYBACK_LINEAR, true);
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->MoveObjectToKeyFrame(g_ModelViewer_Menus[m_currentMenu].m_object, Hash("SELECTED_ON_END"), PLAYBACK_LINEAR, true);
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

// The car list is the character directories; a filtered list keeps only racers with flag 0x100.
void ModelViewer_FrontEndManager::PopulateCarList()
{
	::std::vector<SlStringT<char> > files;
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
