#include "SlInput/Common/SlGamepad.h"
#include "cVerticalMenuHelper.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cTouchMenuHelper.h"
#include "cTouchAreaList.h"
#include "cMouseMenuHelper.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include <stdarg.h>
#include <stdio.h>
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include "SlInput/Common/SlInputDevice.h"
#include <new>
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/PauseMenuOption.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// object name formats per menu size (big, small): POS_POINTER, LEFT_POINTER, RIGHT_POINTER,
// SLIDER_BACK, then the three-way toggle's object, touch area and two texts (all DUMMY_%d in
// the big menu)
extern const char* g_VerticalMenuObjectNames[2][8] = { { "VERTICAL_MENU\\POS_POINTER_%d", "VERTICAL_MENU\\LEFT_POINTER_%d", "VERTICAL_MENU\\RIGHT_POINTER_%d", "VERTICAL_MENU\\SLIDER_BACK_%d", "VERTICAL_MENU\\DUMMY_%d", "VERTICAL_MENU\\DUMMY_%d", "VERTICAL_MENU\\DUMMY_%d", "VERTICAL_MENU\\DUMMY_%d" },{ "VERTICAL_MENU_SMALL\\POS_POINTER_%d", "VERTICAL_MENU_SMALL\\LEFT_POINTER_%d", "VERTICAL_MENU_SMALL\\RIGHT_POINTER_%d", "VERTICAL_MENU_SMALL\\SLIDER_BACK_%d", "VERTICAL_MENU_SMALL\\TOGGLE_3_OPTION_%d", "VERTICAL_MENU_SMALL\\TOGGLE_POINTER_%d", "VERTICAL_MENU_SMALL\\TOGGLE_TEXT_1_%d", "VERTICAL_MENU_SMALL\\TOGGLE_TEXT_2_%d" } }; // 0x00B7C908

namespace
{
	// area ids: row | kind << 8. Guessed: the names.
	enum
	{
		kArea_Row = 0,
		kArea_Left = 1,
		kArea_Right = 2,
		kArea_Slider = 3,
		kArea_ThreeWay = 4
	};

	// Guessed: the names.
	enum
	{
		kName_PosPointer = 0,
		kName_LeftPointer = 1,
		kName_RightPointer = 2,
		kName_SliderBack = 3,
		kName_ThreeWayObject = 4,
		kName_ThreeWayArea = 5,
		kName_ThreeWayText1 = 6,
		kName_ThreeWayText2 = 7
	};
}

void cVerticalMenuHelper::SetThreeOptionText(unsigned int row, unsigned int option, unsigned int text)
{
	if (row <= 10 && option < 4 && m_types[row] == PauseMenuOptionType_Three)
	{
		m_optionTexts[row][option] = text;
	}
}

void cVerticalMenuHelper::HideRow(unsigned int row)
{
	char name[100];
	const char* const path = m_sceneName;
	++row;
	sprintf_s(name, 100, "%s\\%d", path, row);
	ToolSceneManager()->HideObject(Hash(name), true);
	sprintf_s(name, 100, "%s\\SLIDER_GROUP_%d", path, row);
	ToolSceneManager()->HideObject(Hash(name), true);
	sprintf_s(name, 100, "%s\\TOGGLE_GROUP_%d", path, row);
	ToolSceneManager()->HideObject(Hash(name), true);
}

void cVerticalMenuHelper::ShowRow(unsigned int row)
{
	char name[100];
	const char* const path = m_sceneName;
	const unsigned int n = row + 1;
	sprintf_s(name, 100, "%s\\%d", path, n);
	ToolSceneManager()->ShowObject(Hash(name), true);
	const int kind = m_types[row];
	if (kind == 1 || kind == 2)
	{
		sprintf_s(name, 100, "%s\\SLIDER_GROUP_%d", path, n);
		ToolSceneManager()->HideObject(Hash(name), true);
		sprintf_s(name, 100, "%s\\TOGGLE_GROUP_%d", path, n);
		ToolSceneManager()->ShowObject(Hash(name), true);
		sprintf_s(name, 100, "%s\\TOGGLE_3_OPTION_%d", path, n);
		ToolSceneManager()->HideObject(Hash(name), true);
		return;
	}
	if (kind == 4)
	{
		sprintf_s(name, 100, "%s\\SLIDER_GROUP_%d", path, n);
		ToolSceneManager()->ShowObject(Hash(name), true);
	}
	else
	{
		if (kind == 3)
		{
			sprintf_s(name, 100, "%s\\SLIDER_GROUP_%d", path, n);
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, 100, "%s\\TOGGLE_GROUP_%d", path, n);
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, 100, "%s\\TOGGLE_3_OPTION_%d", path, n);
			ToolSceneManager()->ShowObject(Hash(name), true);
			return;
		}
		sprintf_s(name, 100, "%s\\SLIDER_GROUP_%d", path, n);
		ToolSceneManager()->HideObject(Hash(name), true);
	}
	sprintf_s(name, 100, "%s\\TOGGLE_GROUP_%d", path, n);
	ToolSceneManager()->HideObject(Hash(name), true);
	sprintf_s(name, 100, "%s\\TOGGLE_3_OPTION_%d", path, n);
	ToolSceneManager()->HideObject(Hash(name), true);
}

unsigned int cVerticalMenuHelper::GetNextVisibleRow(unsigned int row)
{
	unsigned int at = row;
	bool found = false;
	do
	{
		++at;
		char name[100];
		sprintf_s(name, 100, "%s\\%d", m_sceneName, at + 1);
		SceneManager* const scenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
		found = scenes->IsObjectVisible(Hash(name));
	} while (!found && at < static_cast<unsigned int>(m_count) - 1);
	if (found)
	{
		return at;
	}
	return row;
}

unsigned int cVerticalMenuHelper::GetPreviousVisibleRow(unsigned int row)
{
	unsigned int at = row;
	bool found = false;
	do
	{
		--at;
		char name[100];
		sprintf_s(name, 100, "%s\\%d", m_sceneName, at + 1);
		SceneManager* const scenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
		found = scenes->IsObjectVisible(Hash(name));
	} while (!found && at < static_cast<unsigned int>(m_count) - 1);
	if (found)
	{
		return at;
	}
	return row;
}

bool cVerticalMenuHelper::HasVerticalMenuHelperAnimFinished()
{
	// one test per menu size (both groups of the small menu, or both of the normal one)
	if (m_small != 0)
	{
		return ToolSceneManager()->IsObjectAnimFinished(Hash("VERTICAL_MENU_SMALL\\MENUGROUP")) &&
			ToolSceneManager()->IsObjectAnimFinished(Hash("VERTICAL_MENU_SMALL\\MAINGROUP"));
	}
	return ToolSceneManager()->IsObjectAnimFinished(Hash("VERTICAL_MENU\\MENUGROUP")) &&
		ToolSceneManager()->IsObjectAnimFinished(Hash("VERTICAL_MENU\\MAINGROUP"));
}

// moves the highlighter to a row (one step down or up from the current one); snap jumps to the
// start of the move, instant to its end; noAnim leaves the highlighter alone; checkActive does
// nothing while the menu group is still animating. Then every row's widget is refreshed.
void cVerticalMenuHelper::SetHighlighter(unsigned int row, bool instant, bool down, bool snap, bool noAnim, bool checkActive)
{
	char start[100];
	char end[100];
	const unsigned int current = m_selected;
	if (down)
	{
		sprintf_s(start, 100, "%d_TO_%d_ANIM_START", current + 1, current + 2);
		sprintf_s(end, 100, "%d_TO_%d_ANIM_END", m_selected + 1, m_selected + 2);
	}
	else
	{
		sprintf_s(start, 100, "%d_TO_%d_ANIM_START", current + 1, current);
		sprintf_s(end, 100, "%d_TO_%d_ANIM_END", m_selected + 1, m_selected);
	}
	if (checkActive)
	{
		if (m_small != 0 ? ToolSceneManager()->IsObjectActive(Hash("VERTICAL_MENU_SMALL\\MENUGROUP")) : ToolSceneManager()->IsObjectActive(Hash("VERTICAL_MENU\\MENUGROUP")))
		{
			return;
		}
	}
	if (!noAnim)
	{
		if (snap)
		{
			if (instant)
			{
				if (m_small != 0)
				{
					SceneManager* const playScenes = ToolSceneManager();
					const unsigned int endHash = Hash(start);
					const unsigned int startHash = Hash(start);
					playScenes->PlayObjectAnimByHash(Hash("VERTICAL_MENU_SMALL\\MENUGROUP"), startHash, endHash, PLAYBACK_LINEAR, true);
				}
				else
				{
					SceneManager* const playScenes = ToolSceneManager();
					const unsigned int endHash = Hash(start);
					const unsigned int startHash = Hash(start);
					playScenes->PlayObjectAnimByHash(Hash("VERTICAL_MENU\\MENUGROUP"), startHash, endHash, PLAYBACK_LINEAR, true);
				}
			}
		}
		else if (!instant)
		{
			if (m_small != 0)
			{
				SceneManager* const playScenes2 = ToolSceneManager();
				const unsigned int endHash = Hash(end);
				const unsigned int startHash = Hash(start);
				playScenes2->PlayObjectAnimByHash(Hash("VERTICAL_MENU_SMALL\\MENUGROUP"), startHash, endHash, PLAYBACK_LINEAR, true);
			}
			else
			{
				SceneManager* const playScenes2 = ToolSceneManager();
				const unsigned int endHash = Hash(end);
				const unsigned int startHash = Hash(start);
				playScenes2->PlayObjectAnimByHash(Hash("VERTICAL_MENU\\MENUGROUP"), startHash, endHash, PLAYBACK_LINEAR, true);
			}
		}
		else
		{
			if (m_small != 0)
			{
				SceneManager* const playScenes3 = ToolSceneManager();
				const unsigned int endHash = Hash(end);
				const unsigned int startHash = Hash(end);
				playScenes3->PlayObjectAnimByHash(Hash("VERTICAL_MENU_SMALL\\MENUGROUP"), startHash, endHash, PLAYBACK_LINEAR, true);
			}
			else
			{
				SceneManager* const playScenes3 = ToolSceneManager();
				const unsigned int endHash = Hash(end);
				const unsigned int startHash = Hash(end);
				playScenes3->PlayObjectAnimByHash(Hash("VERTICAL_MENU\\MENUGROUP"), startHash, endHash, PLAYBACK_LINEAR, true);
			}
		}
	}

	for (unsigned int item = 0; item < 10; ++item)
	{
		const unsigned int index = item;
		const int type = m_types[index];
		char name[50];
		if (type == PauseMenuOptionType_Slider)
		{
			sprintf_s(name, 0x32, "%s\\SLIDER_GROUP_%d", m_sceneName, item + 1);
			SceneManager* const sceneManager = ToolSceneManager();
			const float frame = static_cast<float>(static_cast<unsigned int>(m_values[index])) / 100.0f;
			const unsigned int end = Hash("SLIDER_END");
			const unsigned int start = Hash("SLIDER_START");
			sceneManager->SetObjectKeyframeByHash(Hash(name), start, end, frame, true);
			sprintf_s(m_valueTexts[index]->m_pBuffer, 10, "%d", m_values[index]);
			sprintf_s(name, 0x32, "%s\\SILDER_TEXT_%d", m_sceneName, item + 1);
			SceneManager* const textScenes = ToolSceneManager();
			textScenes->ChangeTextObjectString(Hash(name), m_valueTexts[index]);
			char stateName[50];
			sprintf_s(stateName, 0x32, "%s\\SLIDER_STATE_%d", m_sceneName, item + 1);
			if (index == row)
			{
				SceneManager* const playScenes = ToolSceneManager();
				const unsigned int endHash = Hash("SELECT_ON");
				const unsigned int startHash = Hash("SELECT_ON");
				playScenes->PlayObjectAnimByHash(Hash(stateName), startHash, endHash, PLAYBACK_LINEAR, true);
			}
			else
			{
				SceneManager* const playScenes = ToolSceneManager();
				const unsigned int endHash = Hash("SELECT_OFF");
				const unsigned int startHash = Hash("SELECT_OFF");
				playScenes->PlayObjectAnimByHash(Hash(stateName), startHash, endHash, PLAYBACK_LINEAR, true);
			}
		}
		else if (type == PauseMenuOptionType_Toggle || type == PauseMenuOptionType_OnOff)
		{
			sprintf_s(name, 0x32, "%s\\TOGGLE_GROUP_%d", m_sceneName, item + 1);
			const char* const side = m_values[index] == 0 ? "RIGHT_TOGGLE" : "LEFT_TOGGLE";
			{
				SceneManager* const playScenes4 = ToolSceneManager();
				const unsigned int endHash = Hash(side);
				const unsigned int startHash = Hash(side);
				playScenes4->PlayObjectAnimByHash(Hash(name), startHash, endHash, PLAYBACK_LINEAR, true);
			}
		}
		else if (type == PauseMenuOptionType_Three)
		{
			sprintf_s(name, 0x32, "%s\\TOGGLE_3_OPTION_%d", m_sceneName, item + 1);
			{
				SceneManager* const playScenes5 = ToolSceneManager();
				const unsigned int endHash = Hash("TOGGLE_END");
				const unsigned int startHash = Hash("TOGGLE_END");
				playScenes5->PlayObjectAnimByHash(Hash(name), startHash, endHash, PLAYBACK_LINEAR, true);
			}
		}
	}
	if (!noAnim)
	{
		if (m_small != 0)
		{
			ToolSceneManager()->ShowObject(Hash("VERTICAL_MENU_SMALL\\HI_LIGHT"), true);
		}
		else
		{
			ToolSceneManager()->ShowObject(Hash("VERTICAL_MENU\\HI_LIGHT"), true);
		}
	}
	m_selected = row;
}

// a touch on a row: the first touch highlights it, a touch on the highlighted one presses it
void cVerticalMenuHelper::SetHighlighterTouch(unsigned int row)
{
	const unsigned int current = m_selected;
	m_pressed = 0;
	if (row == current)
	{
		m_pressed = 1;
		return;
	}
	bool down;
	if (row == current + 1)
	{
		down = true;
	}
	else if (row == current - 1)
	{
		down = false;
	}
	else
	{
		down = row > current;
		m_selected = down ? row - 1 : row + 1;
	}
	ITouchMenu* const listener = m_pTouchListener;
	if (listener != 0)
	{
		listener->TouchMenu_SelectionChanged(row);
	}
	IMouseMenu* const mouseListener = m_pMouseListener;
	if (mouseListener != 0)
	{
		mouseListener->MouseMenu_SelectionChanged(row);
	}
	SetHighlighter(row, false, down, false, false, m_shown == 0);
}

void cVerticalMenuHelper::MoveSlider(unsigned int row, unsigned int value)
{
	m_values[row] = static_cast<int>(value);
	char name[50];
	sprintf_s(name, 0x32, "%s\\SLIDER_GROUP_%d", m_sceneName, row + 1);
	SceneManager* const sceneManager = ToolSceneManager();
	const float frame = static_cast<float>(static_cast<unsigned int>(m_values[row])) / 100.0f;
	const unsigned int end = Hash("SLIDER_END");
	const unsigned int start = Hash("SLIDER_START");
	sceneManager->SetObjectKeyframeByHash(Hash(name), start, end, frame, true);
	sprintf_s(m_valueTexts[row]->m_pBuffer, 10, "%d", m_values[row]);
	sprintf_s(name, 0x32, "%s\\SILDER_TEXT_%d", m_sceneName, row + 1);
	SceneManager* const textScenes = ToolSceneManager();
	textScenes->ChangeTextObjectString(Hash(name), m_valueTexts[row]);
	char stateName[50];
	sprintf_s(stateName, 0x32, "%s\\SLIDER_STATE_%d", m_sceneName, row + 1);
	{
		SceneManager* const playScenes = ToolSceneManager();
		const unsigned int endHash = Hash("SELECT_ON");
		const unsigned int startHash = Hash("SELECT_ON");
		playScenes->PlayObjectAnimByHash(Hash(stateName), startHash, endHash, PLAYBACK_LINEAR, true);
	}
}

// flips a two-way toggle
void cVerticalMenuHelper::MoveToggle(unsigned int row)
{
	char name[50];
	sprintf_s(name, 0x32, "%s\\TOGGLE_GROUP_%d", m_sceneName, row + 1);
	m_values[row] = m_values[row] == 0;
	if (m_values[row] == 0)
	{
		SceneManager* const playScenes = ToolSceneManager();
		const unsigned int endHash = Hash("RIGHT_TOGGLE");
		const unsigned int startHash = Hash("RIGHT_TOGGLE");
		playScenes->PlayObjectAnimByHash(Hash(name), startHash, endHash, PLAYBACK_LINEAR, true);
	}
	else
	{
		SceneManager* const playScenes = ToolSceneManager();
		const unsigned int endHash = Hash("LEFT_TOGGLE");
		const unsigned int startHash = Hash("LEFT_TOGGLE");
		playScenes->PlayObjectAnimByHash(Hash(name), startHash, endHash, PLAYBACK_LINEAR, true);
	}
}

void cVerticalMenuHelper::MoveToggle(unsigned int row, unsigned int value)
{
	if (static_cast<unsigned int>(m_values[row]) != value)
	{
		MoveToggle(row);
	}
}

// a three-way toggle shows the old option's text sliding out and the new one's in
void cVerticalMenuHelper::SetThreeOptionValue(unsigned int row, unsigned int value, bool instant)
{
	const int size = m_small != 0;
	const unsigned int oldText = m_optionTexts[row][m_values[row]];
	m_values[row] = static_cast<int>(value);
	const unsigned int newText = m_optionTexts[row][value];
	char text1[52];
	char text2[52];
	char object[52];
	sprintf(text1, g_VerticalMenuObjectNames[size][kName_ThreeWayText1], row + 1);
	sprintf(text2, g_VerticalMenuObjectNames[size][kName_ThreeWayText2], row + 1);
	sprintf(object, g_VerticalMenuObjectNames[size][kName_ThreeWayObject], row + 1);
	ToolSceneManager()->ChangeTextObjectString(Hash(text1), oldText, m_textScene);
	ToolSceneManager()->ChangeTextObjectString(Hash(text2), newText, m_textScene);
	if (instant)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("TOGGLE_END"), Hash("TOGGLE_END"), PLAYBACK_LINEAR, true);
	}
	else
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("TOGGLE_START"), Hash("TOGGLE_END"), PLAYBACK_LINEAR, true);
	}
}

// the next (or previous) of the four options that has a text, wrapping
void cVerticalMenuHelper::StepThreeOption(unsigned int row, bool forward, bool instant)
{
	const unsigned int current = static_cast<unsigned int>(m_values[row]);
	unsigned int option = current;
	unsigned int next;
	do
	{
		if (forward)
		{
			next = option + 1;
			if (next >= 4)
			{
				next = 0;
			}
		}
		else
		{
			next = option - 1;
			if (option == 0)
			{
				next = 3;
			}
		}
		option = next;
	} while (m_optionTexts[row][next] == 0 && next != current);
	SetThreeOptionValue(row, next, instant);
}

// off: the menu goes away (otherwise the "back" animation); backer: the pause backer too;
// releaseInput: the menu stops listening to the touch / mouse helpers
void cVerticalMenuHelper::TriggerOff(bool off, bool backer, bool releaseInput)
{
	char position[100];
	sprintf_s(position, 100, "POS_%d", m_position);
	if (m_small != 0)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("VERTICAL_MENU_SMALL\\MENUPOS_GROUP"), Hash(position), Hash(position), PLAYBACK_LINEAR, false);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("VERTICAL_MENU_SMALL\\MAINGROUP"), Hash(off ? "OFF_START" : "BACK_START"), Hash(off ? "OFF_END" : "BACK_END"), PLAYBACK_LINEAR, false);
		if (m_backer != 0 && backer)
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash("VERTICAL_MENU_SMALL\\PAUSE_MENU_BACKER"), Hash("ON"), Hash("OFF"), PLAYBACK_LINEAR, true);
		}
	}
	else
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("VERTICAL_MENU\\MENUPOS_GROUP"), Hash(position), Hash(position), PLAYBACK_LINEAR, false);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("VERTICAL_MENU\\MAINGROUP"), Hash(off ? "OFF_START" : "BACK_START"), Hash(off ? "OFF_END" : "BACK_END"), PLAYBACK_LINEAR, false);
		if (m_backer != 0 && backer)
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash("VERTICAL_MENU\\PAUSE_MENU_BACKER"), Hash("ON"), Hash("OFF"), PLAYBACK_LINEAR, true);
		}
	}
	if (m_small != 0)
	{
		ToolSceneManager()->HideObject(Hash("VERTICAL_MENU_SMALL\\HI_LIGHT"), true);
	}
	else
	{
		ToolSceneManager()->HideObject(Hash("VERTICAL_MENU\\HI_LIGHT"), true);
	}
	for (unsigned int i = 0; i < 40; ++i)
	{
		(&m_optionTexts[0][0])[i] = 0;
	}
	if (releaseInput)
	{
		m_pTouchListener = 0;
		m_pMouseListener = 0;
		m_pTouchHelper->Stop(true);
		m_pAreas->ResetAreaStates();
		m_pMouseHelper->Stop();
	}
}

void cVerticalMenuHelper::Kill()
{
	char* const name = m_sceneName;
	if (ToolSceneManager()->IsSceneCreated(Hash(name)))
	{
		ToolSceneManager()->KillScene(Hash(name));
	}
	name[0] = '\0';
}

void cVerticalMenuHelper::TouchMenu_AreaPressed(unsigned int area)
{
	const int row = area & 0xFF;
	const unsigned int kind = area >> 8;
	char name[100];
	sprintf_s(name, 100, "%s\\%d", m_sceneName, row + 1);
	if (!ToolSceneManager()->IsObjectVisible(Hash(name)))
	{
		return;
	}
	if (kind == kArea_Row)
	{
		SetHighlighterTouch(row);
	}
	else if (kind == kArea_Left || kind == kArea_Right)
	{
		const unsigned int left = kind == kArea_Left;
		if ((m_types[row] == PauseMenuOptionType_Toggle || m_types[row] == PauseMenuOptionType_OnOff) && left != static_cast<unsigned int>(m_values[row]))
		{
			if (m_pTouchListener != 0)
			{
				m_pTouchListener->TouchMenu_ValueChanged(row, left);
			}
			MoveToggle(row);
		}
	}
	else if (kind == kArea_ThreeWay && m_types[row] == PauseMenuOptionType_Three)
	{
		const unsigned int current = static_cast<unsigned int>(m_values[row]);
		unsigned int next = current;
		do
		{
			++next;
			if (next >= 4)
			{
				next = 0;
			}
		} while (m_optionTexts[row][next] == 0 && next != current);
		SetThreeOptionValue(row, next, false);
		if (m_pTouchListener != 0)
		{
			m_pTouchListener->TouchMenu_ValueChanged(row, static_cast<unsigned int>(m_values[row]));
		}
	}
}

void cVerticalMenuHelper::TouchMenu_AreaReleased(unsigned int area)
{
	const int row = area & 0xFF;
	char name[100];
	sprintf_s(name, 100, "%s\\%d", m_sceneName, row + 1);
	if (ToolSceneManager()->IsObjectVisible(Hash(name)) && (area >> 8) == kArea_Row && row == m_selected && m_types[row] == PauseMenuOptionType_Action &&
		m_pTouchListener != 0 && static_cast<char>(m_pressed) != static_cast<char>(area >> 8))
	{
		m_pressed = static_cast<char>(area >> 8);
		m_pTouchListener->TouchMenu_Progress();
	}
}

void cVerticalMenuHelper::TouchMenu_ValueChanged(unsigned int area, unsigned int value)
{
	const int row = area & 0xFF;
	const unsigned int kind = area >> 8;
	char name[100];
	sprintf_s(name, 100, "%s\\%d", m_sceneName, row + 1);
	if (ToolSceneManager()->IsObjectVisible(Hash(name)) && kind == kArea_Slider && m_types[row] == PauseMenuOptionType_Slider &&
		value != static_cast<unsigned int>(m_values[row]))
	{
		if (m_pTouchListener != 0)
		{
			m_pTouchListener->TouchMenu_ValueChanged(row, value);
		}
		MoveSlider(row, value);
	}
}

unsigned int cVerticalMenuHelper::UpdateTouchpad()
{
	m_pTouchHelper->Update(false);
	m_pMouseHelper->Update(0);
	return m_selected;
}

void cVerticalMenuHelper::MouseMenu_AreaRollOver(unsigned int area)
{
	const int row = area & 0xFF;
	const unsigned int kind = area >> 8;
	char name[100];
	sprintf_s(name, 100, "%s\\%d", m_sceneName, row + 1);
	SceneManager* const visibleScenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
	if (visibleScenes->IsObjectVisible(Hash(name)) && kind == kArea_Row)
	{
		SetHighlighterTouch(row);
	}
}

// The mouse menu part. The area ids are row | kind << 8. MouseMenu_AreaClicked (a click): on the
// selected, visible row an option row tells the mouse listener, a toggle clicked on its other side flips
// (the listener first) and a three-way row steps to its next option with a text;
// MouseMenu_AreaRollOver (the pointer over a row) highlights a visible row; MouseMenu_ValueChanged marks
// the press and passes the value change on.
void cVerticalMenuHelper::MouseMenu_AreaClicked(unsigned int area)
{
	const int row = area & 0xFF;
	const unsigned int kind = area >> 8;
	char name[100];
	sprintf_s(name, 100, "%s\\%d", m_sceneName, row + 1);
	SceneManager* const visibleScenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
	if (!visibleScenes->IsObjectVisible(Hash(name)) || m_selected != row)
	{
		return;
	}
	IMouseMenu* const listener = m_pMouseListener;
	if (kind == kArea_Row)
	{
		if (m_types[row] == PauseMenuOptionType_Action && listener != 0)
		{
			listener->MouseMenu_Progress();
		}
	}
	else if (kind == kArea_Left || kind == kArea_Right)
	{
		const int type = m_types[row];
		if ((type == PauseMenuOptionType_Toggle || type == PauseMenuOptionType_OnOff) && static_cast<unsigned int>(kind == kArea_Left) != static_cast<unsigned int>(m_values[row]))
		{
			if (listener != 0)
			{
				listener->MouseMenu_ValueChanged(row, kind == kArea_Left);
			}
			MoveToggle(row);
		}
	}
	else if (kind == kArea_ThreeWay && m_types[row] == PauseMenuOptionType_Three)
	{
		const unsigned int current = static_cast<unsigned int>(m_values[row]);
		unsigned int next = current;
		do
		{
			++next;
			if (next >= 4)
			{
				next = 0;
			}
		} while (m_optionTexts[row][next] == 0 && next != current);
		SetThreeOptionValue(row, next, false);
		if (m_pMouseListener != 0)
		{
			m_pMouseListener->MouseMenu_ValueChanged(row, static_cast<unsigned int>(m_values[row]));
		}
	}
}

cVerticalMenuHelper::cVerticalMenuHelper()
{
	m_selected = 0;
	m_count = 0;
	m_pTouchListener = 0;
	m_pMouseListener = 0;
	m_small = 0;
	m_pressed = 0;
	m_shown = 1;
	m_sceneName[0] = 0;
	for (int i = 0; i < 10; ++i)
	{
		m_valueTexts[i] = new CSizedStringGen(10);
		m_labelTexts[i] = new CSizedStringGen(0x32);
		m_optionTexts[i][0] = 0;
		m_optionTexts[i][1] = 0;
		m_optionTexts[i][2] = 0;
		m_optionTexts[i][3] = 0;
	}
}

cVerticalMenuHelper::~cVerticalMenuHelper()
{
	for (int i = 0; i < 10; ++i)
	{
		if (m_labelTexts[i] != 0)
		{
			delete m_labelTexts[i];
		}
		if (m_valueTexts[i] != 0)
		{
			delete m_valueTexts[i];
		}
	}
}

void cVerticalMenuHelper::MouseMenu_ValueChanged(unsigned int area, unsigned int value)
{
	m_pressed = 1;
	TouchMenu_ValueChanged(area, value);
}

// menu: the cVerticalMenuHelper (a variadic member, so 'this' is the first argument); then the
// highlighted row and per row four words: text is a string (1) or a text hash, the text, the row
// type and its value
void cVerticalMenuHelper::SetDetails(::cVerticalMenuHelper* menu, unsigned int viewport, bool small, unsigned int backer, unsigned int position,
	int textScene, int count, ...)
{
	bool killed = false;
	if (menu->m_small != static_cast<unsigned char>(small) && menu->m_sceneName[0] != '\0')
	{
		menu->Kill();
		killed = true;
	}
	menu->m_backer = static_cast<unsigned char>(backer);
	menu->m_small = small;
	menu->m_position = static_cast<int>(position);
	menu->m_textScene = static_cast<unsigned int>(textScene);
	char* const name = menu->m_sceneName;
	if (small)
	{
		sprintf_s(name, 0x28, "VERTICAL_MENU_SMALL");
	}
	else
	{
		sprintf_s(name, 0x28, "VERTICAL_MENU");
	}
	if (!ToolSceneManager()->IsSceneCreated(Hash(name)))
	{
		ToolSceneManager()->CreateScene(Hash(name), true, viewport);
	}
	if (static_cast<char>(backer) != 0 && killed)
	{
		const unsigned int backerHash = (small ? Hash("VERTICAL_MENU_SMALL\\PAUSE_MENU_BACKER") : Hash("VERTICAL_MENU\\PAUSE_MENU_BACKER"));
		SceneManager* const keyScenes = ToolSceneManager();
		keyScenes->SetToKeyframe(backerHash, Hash("ON"), true);
	}

	va_list args;
	va_start(args, count);
	menu->m_selected = va_arg(args, unsigned int);
	menu->m_count = count;
	char object[100];
	for (int item = 1; item <= count; ++item)
	{
		const unsigned int row = static_cast<unsigned int>(item - 1);
		const int isString = va_arg(args, int);
		const unsigned int text = va_arg(args, unsigned int);
		const int type = va_arg(args, int);
		const int value = va_arg(args, int);
		menu->m_types[row] = type;
		menu->m_values[row] = value;

		sprintf_s(object, 100, "%s\\TEXT_%d", name, item);
		if (isString == 1)
		{
			sprintf_s(menu->m_labelTexts[row]->m_pBuffer, 0x32, "%s", reinterpret_cast<const char*>(text));
			ToolSceneManager()->ChangeTextObjectString(Hash(object), menu->m_labelTexts[row]);
		}
		else
		{
			ToolSceneManager()->ChangeTextObjectString(Hash(object), text, static_cast<unsigned int>(textScene));
		}
		sprintf_s(object, 100, "%s\\%d", name, item);
		ToolSceneManager()->ShowObject(Hash(object), true);

		if (type == PauseMenuOptionType_Toggle || type == PauseMenuOptionType_OnOff)
		{
			sprintf_s(object, 100, "%s\\SLIDER_GROUP_%d", name, item);
			ToolSceneManager()->HideObject(Hash(object), true);
			sprintf_s(object, 100, "%s\\TOGGLE_3_OPTION_%d", name, item);
			ToolSceneManager()->HideObject(Hash(object), true);
			sprintf_s(object, 100, "%s\\TOGGLE_GROUP_%d", name, item);
			ToolSceneManager()->ShowObject(Hash(object), true);
			if (type == PauseMenuOptionType_OnOff)
			{
				sprintf_s(object, 100, "%s\\LEFT_TEXT_%d", name, item);
				ToolSceneManager()->ChangeTextObjectString(Hash(object), Hash("A"), static_cast<unsigned int>(textScene));
				sprintf_s(object, 100, "%s\\RIGHT_TEXT_%d", name, item);
				ToolSceneManager()->ChangeTextObjectString(Hash(object), Hash("B"), static_cast<unsigned int>(textScene));
			}
		}
		else
		{
			if (type == PauseMenuOptionType_Slider)
			{
				sprintf_s(object, 100, "%s\\SLIDER_GROUP_%d", name, item);
				ToolSceneManager()->ShowObject(Hash(object), true);
			}
			else
			{
				if (type == PauseMenuOptionType_Three)
				{
					sprintf_s(object, 100, "%s\\SLIDER_GROUP_%d", name, item);
					ToolSceneManager()->HideObject(Hash(object), true);
					sprintf_s(object, 100, "%s\\TOGGLE_GROUP_%d", name, item);
					ToolSceneManager()->HideObject(Hash(object), true);
					sprintf_s(object, 100, "%s\\TOGGLE_3_OPTION_%d", name, item);
					ToolSceneManager()->ShowObject(Hash(object), true);
					menu->SetThreeOptionValue(row, static_cast<unsigned int>(value), true);
					continue;
				}
				sprintf_s(object, 100, "%s\\SLIDER_GROUP_%d", name, item);
				ToolSceneManager()->HideObject(Hash(object), true);
			}
			sprintf_s(object, 100, "%s\\TOGGLE_GROUP_%d", name, item);
			ToolSceneManager()->HideObject(Hash(object), true);
			sprintf_s(object, 100, "%s\\TOGGLE_3_OPTION_%d", name, item);
			ToolSceneManager()->HideObject(Hash(object), true);
		}
	}
	va_end(args);
	for (unsigned int row = static_cast<unsigned int>(count); row < 10; ++row)
	{
		sprintf_s(object, 100, "%s\\%d", name, row + 1);
		ToolSceneManager()->HideObject(Hash(object), true);
	}

	// input through the front end's helpers
	menu->m_pTouchHelper = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr;
	::cTouchAreaList* const areas = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList;
	menu->m_pAreas = areas;
	menu->m_pMouseHelper = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper;
	areas->Clear();
	menu->m_pAreas->AddAreas(const_cast<char*>(g_VerticalMenuObjectNames[menu->m_small != 0 ? 1 : 0][kName_PosPointer]), 0, 1, ::cTouchMenuArea::AreaType_Touch, count,
		TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	menu->m_pMouseHelper->m_pAreas = menu->m_pAreas;
	menu->m_pMouseHelper->m_pListener = menu;
	menu->m_pTouchHelper->m_pAreas = menu->m_pAreas;
	menu->m_pTouchHelper->m_pTracker = &menu->m_tracker;
	menu->m_pTouchHelper->m_pListener = menu;
	for (unsigned int row = 0; static_cast<int>(row) < count; ++row)
	{
		const int type = menu->m_types[row];
		if (type == PauseMenuOptionType_Toggle || type == PauseMenuOptionType_OnOff)
		{
			sprintf_s(object, 100, g_VerticalMenuObjectNames[menu->m_small != 0 ? 1 : 0][kName_LeftPointer], row + 1);
			menu->m_pAreas->AddArea(Hash(object), row | kArea_Left << 8, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			sprintf_s(object, 100, g_VerticalMenuObjectNames[menu->m_small != 0 ? 1 : 0][kName_RightPointer], row + 1);
			menu->m_pAreas->AddArea(Hash(object), row | kArea_Right << 8, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		}
		else if (type == PauseMenuOptionType_Slider)
		{
			sprintf_s(object, 100, g_VerticalMenuObjectNames[menu->m_small != 0 ? 1 : 0][kName_SliderBack], row + 1);
			menu->m_pAreas->AddArea(Hash(object), row | kArea_Slider << 8, ::cTouchMenuArea::AreaType_Slider, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		}
		else if (type == PauseMenuOptionType_Three)
		{
			sprintf_s(object, 100, g_VerticalMenuObjectNames[menu->m_small != 0 ? 1 : 0][kName_ThreeWayArea], row + 1);
			menu->m_pAreas->AddArea(Hash(object), row | kArea_ThreeWay << 8, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		}
	}
}

// adds one row after the menu is set up (with its touch areas when the menu has its helpers)
void cVerticalMenuHelper::SetOption(unsigned int row, unsigned int text, unsigned int type, unsigned int value)
{
	char object[100];
	sprintf_s(object, 100, "%s\\TEXT_%d", m_sceneName, row + 1);
	ToolSceneManager()->ChangeTextObjectString(Hash(object), text, m_textScene);
	m_types[row] = static_cast<int>(type);
	m_values[row] = static_cast<int>(value);
	sprintf_s(object, 100, "%s\\%d", m_sceneName, row + 1);
	ToolSceneManager()->ShowObject(Hash(object), true);
	sprintf_s(object, 100, g_VerticalMenuObjectNames[m_small != 0 ? 1 : 0][kName_PosPointer], row + 1);
	m_pAreas->AddArea(Hash(object), row, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	if (type == PauseMenuOptionType_Toggle || type == PauseMenuOptionType_OnOff)
	{
		sprintf_s(object, 100, "%s\\SLIDER_GROUP_%d", m_sceneName, row + 1);
		ToolSceneManager()->HideObject(Hash(object), true);
		sprintf_s(object, 100, "%s\\TOGGLE_GROUP_%d", m_sceneName, row + 1);
		ToolSceneManager()->ShowObject(Hash(object), true);
		sprintf_s(object, 100, "%s\\TOGGLE_3_OPTION_%d", m_sceneName, row + 1);
		ToolSceneManager()->HideObject(Hash(object), true);
		if (type == PauseMenuOptionType_OnOff)
		{
			sprintf_s(object, 100, "%s\\LEFT_TEXT_%d", m_sceneName, row + 1);
			ToolSceneManager()->ChangeTextObjectString(Hash(object), Hash("A"), m_textScene);
			sprintf_s(object, 100, "%s\\RIGHT_TEXT_%d", m_sceneName, row + 1);
			ToolSceneManager()->ChangeTextObjectString(Hash(object), Hash("B"), m_textScene);
		}
		if (m_pAreas != 0)
		{
			sprintf_s(object, 100, g_VerticalMenuObjectNames[m_small != 0 ? 1 : 0][kName_LeftPointer], row + 1);
			m_pAreas->AddArea(Hash(object), row | kArea_Left << 8, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			sprintf_s(object, 100, g_VerticalMenuObjectNames[m_small != 0 ? 1 : 0][kName_RightPointer], row + 1);
			m_pAreas->AddArea(Hash(object), row | kArea_Right << 8, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		}
	}
	else if (type == PauseMenuOptionType_Slider)
	{
		sprintf_s(object, 100, "%s\\SLIDER_GROUP_%d", m_sceneName, row + 1);
		ToolSceneManager()->ShowObject(Hash(object), true);
		sprintf_s(object, 100, "%s\\TOGGLE_GROUP_%d", m_sceneName, row + 1);
		ToolSceneManager()->HideObject(Hash(object), true);
		sprintf_s(object, 100, "%s\\TOGGLE_3_OPTION_%d", m_sceneName, row + 1);
		ToolSceneManager()->HideObject(Hash(object), true);
		if (m_pAreas != 0)
		{
			sprintf_s(object, 100, g_VerticalMenuObjectNames[m_small != 0 ? 1 : 0][kName_SliderBack], row + 1);
			m_pAreas->AddArea(Hash(object), row | kArea_Slider << 8, ::cTouchMenuArea::AreaType_Slider, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		}
	}
	else if (type == PauseMenuOptionType_Three)
	{
		sprintf_s(object, 100, "%s\\SLIDER_GROUP_%d", m_sceneName, row + 1);
		ToolSceneManager()->HideObject(Hash(object), true);
		sprintf_s(object, 100, "%s\\TOGGLE_GROUP_%d", m_sceneName, row + 1);
		ToolSceneManager()->HideObject(Hash(object), true);
		sprintf_s(object, 100, "%s\\TOGGLE_3_OPTION_%d", m_sceneName, row + 1);
		ToolSceneManager()->ShowObject(Hash(object), true);
		SetThreeOptionValue(row, static_cast<unsigned int>(m_values[row]), true);
		// (this test reads the touch helper word, not the area list)
		if (m_pTouchHelper != 0)
		{
			sprintf_s(object, 100, g_VerticalMenuObjectNames[m_small != 0 ? 1 : 0][kName_ThreeWayArea], row + 1);
			m_pAreas->AddArea(Hash(object), row | kArea_ThreeWay << 8, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		}
	}
	else
	{
		sprintf_s(object, 100, "%s\\SLIDER_GROUP_%d", m_sceneName, row + 1);
		ToolSceneManager()->HideObject(Hash(object), true);
		sprintf_s(object, 100, "%s\\TOGGLE_GROUP_%d", m_sceneName, row + 1);
		ToolSceneManager()->HideObject(Hash(object), true);
		sprintf_s(object, 100, "%s\\TOGGLE_3_OPTION_%d", m_sceneName, row + 1);
		ToolSceneManager()->HideObject(Hash(object), true);
	}
	++m_count;
}

// the (up to four) option texts of a three-way toggle row; the current option is shown at once.
// A variadic member: the arguments are (menu, row, count, texts...); the declaration names the
// first two, the count is the first variadic word.
void cVerticalMenuHelper::SetThreeOptionTexts(::cVerticalMenuHelper* menu, int rowArgument, ...)
{
	const unsigned int row = static_cast<unsigned int>(rowArgument);
	if (row > 0xA || menu->m_types[row] != PauseMenuOptionType_Three)
	{
		return;
	}
	va_list args;
	va_start(args, rowArgument);
	const int count = va_arg(args, int);
	for (int i = 0; i < count; ++i)
	{
		menu->m_optionTexts[row][i] = va_arg(args, unsigned int);
	}
	va_end(args);
	const int size = menu->m_small != 0;
	const unsigned int oldText = menu->m_optionTexts[row][menu->m_values[row]];
	const unsigned int newText = menu->m_optionTexts[row][menu->m_values[row]];
	char text1[52];
	char text2[52];
	char object[52];
	sprintf(text1, g_VerticalMenuObjectNames[size][kName_ThreeWayText1], row + 1);
	sprintf(text2, g_VerticalMenuObjectNames[size][kName_ThreeWayText2], row + 1);
	sprintf(object, g_VerticalMenuObjectNames[size][kName_ThreeWayObject], row + 1);
	ToolSceneManager()->ChangeTextObjectString(Hash(text1), oldText, menu->m_textScene);
	ToolSceneManager()->ChangeTextObjectString(Hash(text2), newText, menu->m_textScene);
	ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("TOGGLE_END"), Hash("TOGGLE_END"), PLAYBACK_LINEAR, true);
}

// back: the menu comes back (from OFF), otherwise it slides in; backer: the pause backer too
void cVerticalMenuHelper::TriggerOn(bool back, bool backer)
{
	char position[100];
	sprintf_s(position, 100, "POS_%d", m_position);
	m_shown = 1;
	if (m_small != 0)
	{
		{
			SceneManager* const playScenes = ToolSceneManager();
			const unsigned int to = Hash(position);
			const unsigned int from = Hash(position);
			playScenes->PlayObjectAnimByHash(Hash("VERTICAL_MENU_SMALL\\MENUPOS_GROUP"), from, to, PLAYBACK_LINEAR, false);
		}
		{
			SceneManager* const playScenes = ToolSceneManager();
			const unsigned int end = (back ? Hash("ON") : Hash("OFF_START"));
			const unsigned int start = (back ? Hash("OFF") : Hash("OFF_END"));
			playScenes->PlayObjectAnimByHash(Hash("VERTICAL_MENU_SMALL\\MAINGROUP"), start, end, PLAYBACK_LINEAR, true);
		}
		if (m_backer != 0 && backer)
		{
			SceneManager* const playScenes = ToolSceneManager();
			const unsigned int endHash = Hash("ON");
			const unsigned int startHash = Hash("OFF");
			playScenes->PlayObjectAnimByHash(Hash("VERTICAL_MENU_SMALL\\PAUSE_MENU_BACKER"), startHash, endHash, PLAYBACK_LINEAR, true);
		}
	}
	else
	{
		{
			SceneManager* const playScenes = ToolSceneManager();
			const unsigned int to = Hash(position);
			const unsigned int from = Hash(position);
			playScenes->PlayObjectAnimByHash(Hash("VERTICAL_MENU\\MENUPOS_GROUP"), from, to, PLAYBACK_LINEAR, false);
		}
		{
			SceneManager* const playScenes = ToolSceneManager();
			const unsigned int end = (back ? Hash("ON") : Hash("OFF_START"));
			const unsigned int start = (back ? Hash("OFF") : Hash("OFF_END"));
			playScenes->PlayObjectAnimByHash(Hash("VERTICAL_MENU\\MAINGROUP"), start, end, PLAYBACK_LINEAR, true);
		}
		if (m_backer != 0 && backer)
		{
			SceneManager* const playScenes = ToolSceneManager();
			const unsigned int endHash = Hash("ON");
			const unsigned int startHash = Hash("OFF");
			playScenes->PlayObjectAnimByHash(Hash("VERTICAL_MENU\\PAUSE_MENU_BACKER"), startHash, endHash, PLAYBACK_LINEAR, true);
		}
	}
	SetHighlighter(m_selected, true, m_selected < 9, true, true, false);
	if (m_small != 0)
	{
		ToolSceneManager()->HideObject(Hash("VERTICAL_MENU_SMALL\\HI_LIGHT"), true);
	}
	else
	{
		ToolSceneManager()->HideObject(Hash("VERTICAL_MENU\\HI_LIGHT"), true);
	}
	// the first connected pad drives the menu
	if (static_cast<unsigned int>(g_pInputDevices->size()) > 0)      // the vector's size()
	{
		SlInputDevice* const device = (*g_pInputDevices)[0];
		if (device != 0 && static_cast<SlGamepad*>(device)->m_touchConnected != 0 && static_cast<SlGamepad*>(device)->m_pTouchPads[0] != 0)
		{
			m_pTouchHelper->m_pPad = static_cast<SlGamepad*>(device)->m_pTouchPads[0];
		}
	}
	m_pTouchHelper->Start();
}
