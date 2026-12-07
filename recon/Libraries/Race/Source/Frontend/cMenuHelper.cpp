#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SlInput/Common/SlGamepad.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cMenuHelper.h"
#include "cMouseMenuHelper.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "SlInput/Common/SlInputDevice.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <new>
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// menu: the cMenuHelper; then the highlighted option and per option five words: notification
// on, notification count, icon on, icon texture, title text
void cMenuHelper::SetDetails(::cMenuHelper* menu, int count, ...)
{
	if (!ToolSceneManager()->IsSceneCreated(Hash("MENUSCENE")))
	{
		ToolSceneManager()->CreateScene(Hash("MENUSCENE"), true, 0);
	}
	va_list args;
	va_start(args, count);
	menu->m_count = static_cast<unsigned int>(count);
	menu->m_selected = va_arg(args, unsigned int);

	char name[100];
	char lines[100];
	char circle[50];
	for (int option = 1; option <= count; ++option)
	{
		const int hasNotification = va_arg(args, int);
		const int notifications = va_arg(args, int);
		const int hasIcon = va_arg(args, int);
		const unsigned int icon = va_arg(args, unsigned int);
		const unsigned int title = va_arg(args, unsigned int);

		sprintf_s(name, 100, "MENUSCENE\\%d_POP_UP_GROUP", option);
		if (hasNotification == 0)
		{
			ToolSceneManager()->HideObject(Hash(name), true);
		}
		else
		{
			sprintf_s(circle, 0x32, "MENUSCENE\\%d_POP_CIRCLE", option);
			unsigned int texture = 0;
			switch (notifications)
			{
			case 0:
				ToolSceneManager()->HideObject(Hash(name), true);
				break;
			case 1:
				texture = Hash("Notification_ExclamationMark.tga");
				break;
			case 2:
				texture = Hash("Notification_2.tga");
				break;
			case 3:
				texture = Hash("Notification_3.tga");
				break;
			case 4:
				texture = Hash("Notification_4.tga");
				break;
			case 5:
				texture = Hash("Notification_5.tga");
				break;
			case 6:
				texture = Hash("Notification_6.tga");
				break;
			case 7:
				texture = Hash("Notification_7.tga");
				break;
			case 8:
				texture = Hash("Notification_8.tga");
				break;
			case 9:
				texture = Hash("Notification_9.tga");
				break;
			default:
				texture = Hash("Notification_9Plus.tga");
				break;
			}
			ToolSceneManager()->SetNewTexture(Hash(circle), texture);
			if (notifications > 0)
			{
				ToolSceneManager()->ShowObject(Hash(name), true);
			}
		}

		sprintf_s(name, 100, "MENUSCENE\\%d_ICON", option);
		if (hasIcon == 0)
		{
			ToolSceneManager()->HideObject(Hash(name), true);
		}
		else
		{
			ToolSceneManager()->SetNewTexture(Hash(name), icon);
			ToolSceneManager()->ShowObject(Hash(name), true);
		}

		// titles with spaces go on two lines (each space becomes a line break)
		SceneManager* const scenes = ToolSceneManager();
		sprintf_s(name, 100, "%s", scenes->GetTextString(Hash("MENUSCENE"), title));
		const unsigned int length = static_cast<unsigned int>(strlen(name));
		bool oneLine = true;
		if (length != 0)
		{
			int out = 0;
			for (unsigned int i = 0; i < length; ++i)
			{
				if (name[i] == ' ')
				{
					oneLine = false;
					lines[out] = '\n';
					lines[out + 1] = '\r';
					out += 2;
				}
				else
				{
					lines[out] = name[i];
					++out;
				}
			}
			if (!oneLine)
			{
				lines[out] = '\0';
			}
		}
		if (oneLine)
		{
			sprintf_s(name, 100, "MENUSCENE\\%d_TITLE_2_LINE", option);
			ToolSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, 100, "MENUSCENE\\%d_TITLE_1_LINE", option);
			ToolSceneManager()->ChangeTextObjectString(Hash(name), title);
			ToolSceneManager()->ShowObject(Hash(name), true);
		}
		else
		{
			CSizedStringGen* const text = menu->m_titleTexts[option - 1];
			sprintf_s(text->m_pBuffer, 0x100, "%s", lines);
			sprintf_s(name, 100, "MENUSCENE\\%d_TITLE_2_LINE", option);
			ToolSceneManager()->ChangeTextObjectString(Hash(name), text);
			ToolSceneManager()->ShowObject(Hash(name), true);
			sprintf_s(name, 100, "MENUSCENE\\%d_TITLE_1_LINE", option);
			ToolSceneManager()->HideObject(Hash(name), true);
		}
	}
	va_end(args);

	for (unsigned int option = static_cast<unsigned int>(count); option < 4; ++option)
	{
		sprintf_s(lines, 100, "MENUSCENE\\OPTION_%d_GROUP", option + 1);
		ToolSceneManager()->HideObject(Hash(lines), true);
	}

	// input through the front end's helpers
	menu->m_pTouchHelper = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr;
	menu->m_pMouseHelper = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper;
	::cTouchAreaList* const areas = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList;
	menu->m_pAreas = areas;
	areas->Clear();
	menu->m_pAreas->AddAreas(const_cast<char*>("MENUSCENE\\%d_PANEL"), 0, 1, ::cTouchMenuArea::AreaType_Touch, count, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	menu->m_pMouseHelper->m_pAreas = menu->m_pAreas;
	menu->m_pMouseHelper->m_pListener = menu;
	menu->m_pTouchHelper->m_pAreas = menu->m_pAreas;
	menu->m_pTouchHelper->m_pTracker = &menu->m_tracker;
	menu->m_pTouchHelper->m_pListener = menu;
}

void cMenuHelper::HideExtraButtonText()
{
	ToolSceneManager()->HideObject(Hash("MENUSCENE\\BUTTON_GROUP"), true);
}

bool cMenuHelper::HasMenuHelperAnimFinished()
{
	return ToolSceneManager()->IsObjectAnimFinished(Hash("MENUSCENE\\MENU")) != 0;
}

// moves the highlighter to an option: down (one step from the current one) or up; snap jumps to
// the start of the move, otherwise it plays (unless instant)
void cMenuHelper::SetHighlighter(unsigned int option, bool instant, bool down, bool snap)
{
	if (option >= m_count)
	{
		return;
	}
	char start[100];
	char end[100];
	const unsigned int current = m_selected;
	if (down && current == 3 && snap)
	{
		sprintf_s(start, 100, "POS_%d_TO_%d_START", 4, 3);
	}
	else if (down)
	{
		sprintf_s(start, 100, "POS_%d_TO_%d_START", current + 1, current + 2);
		sprintf_s(end, 100, "POS_%d_TO_%d_END", m_selected + 1, m_selected + 2);
	}
	else
	{
		sprintf_s(start, 100, "POS_%d_TO_%d_START", current + 1, current);
		sprintf_s(end, 100, "POS_%d_TO_%d_END", m_selected + 1, m_selected);
	}
	if (snap)
	{
		if (instant)
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash("MENUSCENE\\OPTIONGROUP"), Hash(start), Hash(start), PLAYBACK_LINEAR, true);
		}
	}
	else if (!instant)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("MENUSCENE\\OPTIONGROUP"), Hash(start), Hash(end), PLAYBACK_LINEAR, true);
	}
	else
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("MENUSCENE\\OPTIONGROUP"), Hash(end), Hash(end), PLAYBACK_LINEAR, true);
	}
	m_selected = option;
}

// a touch on an option: the first touch highlights it, a touch on the highlighted one presses it
void cMenuHelper::SetHighlighterTouch(unsigned int option)
{
	if (option >= m_count)
	{
		return;
	}
	unsigned int current = m_selected;
	m_pressed = 0;
	if (option == current)
	{
		m_pressed = 1;
		return;
	}
	bool down;
	if (option == current + 1)
	{
		down = true;
	}
	else if (option == current - 1)
	{
		down = false;
	}
	else
	{
		// a jump: start from the neighbour of the target
		down = option > current;
		m_selected = down ? option - 1 : option + 1;
	}
	ITouchMenu* const listener = m_pTouchListener;
	if (listener != 0)
	{
		listener->TouchMenu_SelectionChanged(option);
	}
	SetHighlighter(option, false, down, false);
}

void cMenuHelper::TriggerOff(bool back)
{
	{
		auto* const scenes = ToolSceneManager();
		scenes->PlayObjectAnimByHash(Hash("MENUSCENE\\MENU"), back ? Hash("BACK_START") : Hash("ANIM_OFF_START"),
			back ? Hash("BACK_END") : Hash("ANIM_OFF_END"), PLAYBACK_LINEAR, true);
	}
	const unsigned int current = m_selected;
	if (current < m_count)
	{
		char start[100];
		char end[100];
		if (current == 3)
		{
			sprintf_s(start, 100, "POS_%d_TO_%d_START", 4, 3);
		}
		else
		{
			sprintf_s(start, 100, "POS_%d_TO_%d_START", current + 1, current + 2);
			sprintf_s(end, 100, "POS_%d_TO_%d_END", m_selected + 1, m_selected + 2);
		}
		ToolSceneManager()->PlayObjectAnimByHash(Hash("MENUSCENE\\OPTIONGROUP"), Hash(start), Hash(start), PLAYBACK_LINEAR, true);
		m_selected = current;
	}
	m_pMouseListener = 0;
	m_pTouchListener = 0;
	m_pTouchHelper->Stop(true);
	m_pAreas->ResetAreaStates();
	m_pMouseHelper->Stop();
}

void cMenuHelper::Kill()
{
	ToolSceneManager()->KillScene(Hash("MENUSCENE"));
}

// 0x0074D7B0: forwards to SetHighlighterTouch (0x0074D590)
void cMenuHelper::TouchMenu_AreaPressed(unsigned int area)
{
	SetHighlighterTouch(area);
}

void cMenuHelper::TouchMenu_AreaReleased(unsigned int area)
{
	ITouchMenu* const listener = m_pTouchListener;
	if (area == m_selected && listener != 0 && m_pressed != 0)
	{
		m_pressed = 0;
		listener->TouchMenu_Progress();
	}
}

void cMenuHelper::MouseMenu_AreaRollOver(unsigned int index)
{
	SetHighlighterTouch(index);
}

// MouseMenu_AreaHover: a click (1) on an item once the option group animation has finished highlights the
// item; MouseMenu_AreaRollOver highlights the item.
void cMenuHelper::MouseMenu_AreaHover(unsigned int index, unsigned int action)
{
	if (action == 1)
	{
		SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
		if (scenes->IsObjectAnimFinished(Hash("MENUSCENE\\OPTIONGROUP")))
		{
			SetHighlighterTouch(index);
		}
	}
}

// The mouse menu part. MouseMenu_AreaClicked: the menu's own index tells its owner;
void cMenuHelper::MouseMenu_AreaClicked(unsigned int index)
{
	if (index == m_selected)
	{
		if (m_pMouseListener != 0)
		{
			m_pMouseListener->MouseMenu_Progress();
		}
	}
}

unsigned int cMenuHelper::UpdateTouchpad()
{
	m_pTouchHelper->Update(false);
	m_pMouseHelper->Update(0);
	return m_selected;
}

cMenuHelper::cMenuHelper()
{
	m_pressed = 0;
	m_selected = 0;
	m_count = 0;
	m_pTouchListener = 0;
	for (int i = 0; i < 4; ++i)
	{
		m_titleTexts[i] = new CSizedStringGen(0x100);
	}
	m_pExtraText = new CSizedStringGen(0x100);
}

cMenuHelper::~cMenuHelper()
{
	for (int i = 0; i < 4; ++i)
	{
		if (m_titleTexts[i] != 0)
		{
			delete m_titleTexts[i];
		}
	}
	if (m_pExtraText != 0)
	{
		delete m_pExtraText;
	}
}

void cMenuHelper::TriggerOn()
{
	SceneManager* const scenes = ToolSceneManager();
	scenes->PlayObjectAnimByHash(Hash("MENUSCENE\\MENU"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
	// the highlighter snaps to the current option (the move away from it, at its start)
	char start[100];
	char end[100];
	const unsigned int current = m_selected;
	if (current < 3)
	{
		if (current < m_count)
		{
			sprintf_s(start, 100, "POS_%d_TO_%d_START", current + 1, current + 2);
			sprintf_s(end, 100, "POS_%d_TO_%d_END", m_selected + 1, m_selected + 2);
			SceneManager* const groupScenes = ToolSceneManager();
			groupScenes->PlayObjectAnimByHash(Hash("MENUSCENE\\OPTIONGROUP"), Hash(start), Hash(start), PLAYBACK_LINEAR, true);
			m_selected = current;
		}
	}
	else if (current < m_count)
	{
		sprintf_s(start, 100, "POS_%d_TO_%d_START", current + 1, current);
		sprintf_s(end, 100, "POS_%d_TO_%d_END", m_selected + 1, m_selected);
		SceneManager* const groupScenes = ToolSceneManager();
		groupScenes->PlayObjectAnimByHash(Hash("MENUSCENE\\OPTIONGROUP"), Hash(start), Hash(start), PLAYBACK_LINEAR, true);
		m_selected = current;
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
