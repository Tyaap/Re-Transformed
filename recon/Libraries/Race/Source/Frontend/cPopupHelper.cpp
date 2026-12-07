// The generic 1/2/3-option front-end pop-up. The scene name ("SMALL", "1_OPTION", ...) and its main
// object are kept in the global buffers scenebuffer / objectbuffer; m_PopupTouch is the one touch/mouse
// menu of the pop-up. PopupTouch: ITouchMenu, IMouseMenu, a cTouchMenuHelper with its tracker, the touch
// listener and the mouse listener (the menus the input is forwarded to as selection changes and progress).
// HasPopupAnimFinished returns SceneManager::IsObjectAnimFinished's result (a bool: PopUpManager's
// callers test it).
// Members are read raw.
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SlInput/Common/SlGamepad.h"
#include "SlInput/Common/SlTouchPad_Platform.h"
#include "cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cFrontEndScene.h"
#include "cMouseMenuHelper.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "Libraries/Race/Source/Frontend/cPopupHelper.h"
#include "Libraries/Race/Source/PopupHelper_functions.h"

#include "SlInput/Common/SlInput.h"
#include "SlInput/Common/SlInputDevice.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include <new>
#include <stdio.h>
#include <stdlib.h>
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace PopupHelper
{
	char scenebuffer[0x1E];                                   // 0x00BE057C
	char objectbuffer[100];                                   // 0x00BE0518
	int m_uNumOptions;                                        // 0x00BE059C (signed: compared with jle)
	bool m_binfosave;                                         // 0x00BE0510
	::cTouchMenuHelper m_TouchMenuHelper;                     // 0x00BE05E8  only constructed and destroyed
	::cMouseMenuHelper m_MouseMenuHelper;                     // 0x00BE05FC  (PC only: no original name)
	::cTouchAreaList m_TouchAreas;                            // 0x00BE0620  (PC only: no original name)
	PopupTouch m_PopupTouch;                                  // 0x00B7D230

	void PopupTouch::Setup()
	{
		m_TouchAreas.Clear();
		char name[100];
		sprintf_s(name, 100, "%s\\%s", scenebuffer, "OBJECT_%d_BOX");
		m_TouchAreas
			.AddAreas(name, PopupHelper::kArea_Options, 1, ::cTouchMenuArea::AreaType_Touch, m_uNumOptions, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		m_MouseMenuHelper.m_pListener = this;
		m_MouseMenuHelper.m_pAreas = &m_TouchAreas;
		m_touchHelper.SetDefaultPadAndTracker();
		m_touchHelper.m_pAreas = &m_TouchAreas;
		m_touchHelper.m_pTracker = &m_tracker;
		m_touchHelper.m_pListener = this;
	}

	void PopupTouch::Update()
	{
		// (pushes the integer 1: the parameter is probably a bool rather than the float of the declaration)
		m_MouseMenuHelper.Update(1);
		m_touchHelper.Update(true);
	}

	void PopupTouch::TouchMenu_AreaPressed(unsigned int area)
	{
		if (m_pListener != 0)
		{
			m_pListener->TouchMenu_SelectionChanged(static_cast<unsigned char>(area));
		}
	}

	void PopupTouch::TouchMenu_AreaReleased(unsigned int)
	{
		if (m_pListener != 0)
		{
			m_pListener->TouchMenu_Progress();
		}
	}

// the pointer over an area, and a click, go to the mouse listener
	void PopupTouch::MouseMenu_AreaRollOver(unsigned int area)
	{
		if (m_pMouseListener != 0)
		{
			m_pMouseListener->MouseMenu_SelectionChanged(static_cast<unsigned char>(area));
		}
	}

	void PopupTouch::MouseMenu_AreaClicked(unsigned int)
	{
		if (m_pMouseListener != 0)
		{
			m_pMouseListener->MouseMenu_Progress();
		}
	}

	PopupHelper::PopupTouch* GetPopupTouch()
	{
		return &m_PopupTouch;
	}

	void PlayOnLoadSaveIcon()
	{
		if (!EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsSceneCreated(Hash("SAVING_ICON")))
		{
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->CreateScene(Hash("SAVING_ICON"), true, 0);
		}
		SceneManager* const scenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
		const unsigned int on = Hash("ON");
		const unsigned int off = Hash("OFF");
		scenes->PlayObjectAnimByHash(Hash("SAVING_ICON\\MAINGROUP"), off, on, PLAYBACK_LINEAR, true);
		SceneManager* const playScenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
		const unsigned int end = Hash("SAVING_LOOP_END");
		const unsigned int start = Hash("SAVING_LOOP_START");
		const unsigned int from = Hash("SAVING_LOOP_START");
		playScenes->PlayObjectAnimByHash(Hash("SAVING_ICON\\SAVING_GROUP"), from, start, end, PLAYBACK_LINEAR, -1, true);
	}

	void PlayOffLoadSaveIcon()
	{
		SceneManager* const scenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
		if (scenes->IsObjectActive(Hash("SAVING_ICON\\SAVING_GROUP")))
		{
			const unsigned int off = Hash("OFF");
			const unsigned int on = Hash("ON");
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(Hash("SAVING_ICON\\MAINGROUP"), on, off, PLAYBACK_LINEAR, false);
		}
	}

	void KillLoadSaveIconScene()
	{
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->KillScene(Hash("SAVING_ICON"));
	}

	void PlayOffPopup()
	{
		char name[52];
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_BlueBoxClose, OutputRouting_Main);
		if (m_uNumOptions > 1)
		{
			sprintf_s(name, 0x32, "%s\\OPTIONS_HILIGHT_BOX", scenebuffer);
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideObject(Hash(name), true);
		}
		// played backwards: from the end of the "on" animation to its start
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(Hash(objectbuffer), Hash("ANIM_ON_END"), Hash("ANIM_ON_START"), PLAYBACK_LINEAR, true);
		if (m_binfosave)
		{
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(Hash("POP_UP_SAVINIG_ICON\\MAINGROUP"), Hash("ON"), Hash("OFF"), PLAYBACK_LINEAR, false);
		}
		m_PopupTouch.m_touchHelper.Stop(true);
		m_TouchAreas.ResetAreaStates();
		m_MouseMenuHelper.Stop();
	}

	void KillPopupScene()
	{
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->KillScene(Hash(scenebuffer));
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->KillScene(Hash("POP_UP_SAVINIG_ICON"));
	}

	bool HasPopupAnimFinished()
	{
		return static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsObjectAnimFinished(Hash(objectbuffer));
	}

// moves the highlighter from option 'from' to option 'to' (0-based)
	void PlayHighlighterChange(unsigned int to, unsigned int from)
	{
		char start[52];
		char end[52];
		char object[52];
		sprintf_s(start, 0x32, "OPTION_%d_TO_%d_ANIM_START", from + 1, to + 1);
		sprintf_s(end, 0x32, "OPTION_%d_TO_%d_ANIM_END", from + 1, to + 1);
		sprintf_s(object, 0x32, "%s\\OPTIONS", scenebuffer);
		SceneManager* const scenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
		const unsigned int endHash = Hash(end);
		const unsigned int startHash = Hash(start);
		scenes->PlayObjectAnimByHash(Hash(object), startHash, endHash, PLAYBACK_LINEAR, true);
	}

// moves the popup highlighter one option from 'from' towards 'to'
	void StepHighlighter(unsigned int to, unsigned int from)
	{
		if (from == to)
		{
			return;
		}
		const unsigned int next = from > to ? to + 1 : to - 1;
		PopupHelper::PlayHighlighterChange(to, next);
	}

	PopupTouch::~PopupTouch()
	{
	}

	void PopupTouch::Start()
	{
		SlTouchPad* pad = 0;
		const unsigned int deviceCount = SlInput::GetNumInputDevices();
		for (unsigned int i = 0; i < deviceCount; ++i)
		{
			const unsigned int count = static_cast<unsigned int>(g_pInputDevices->size());
			if (count == 0 || i >= count)
			{
				continue;
			}
			SlInputDevice* const device = (*g_pInputDevices)[i];
			if (device != 0 && static_cast<SlGamepad*>(device)->m_touchConnected != 0)
			{
				pad = static_cast<SlGamepad*>(device)->m_pTouchPads[0];
				if (pad != 0)
				{
					m_touchHelper.m_pPad = pad;
					break;
				}
			}
		}
		if (IsTouchScreenAvailable() && pad == 0 && g_SlInput_Platform_touchPad != 0)
		{
			m_touchHelper.m_pPad = g_SlInput_Platform_touchPad;
		}
		m_MouseMenuHelper.SetDefaultMouse();
		m_touchHelper.Start();
	}

// The buttons of the prompt on the right, for the pad answering the popup.
	void ReMapPromptButton(SlGamepad* gamepad)
	{
		char name[0x40];
		sprintf_s(name, 0x32, "%s\\BUTTON_TEXT_RHS", scenebuffer);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->RemapTextObjButtons(Hash(name), 0, gamepad, 0, false);
	}

// header / body: text hashes; numOptions: 0 (no buttons) to 3; options: the option text hashes;
// rhsText: the right-hand button text (0 = keep); textFlags: passed to every text change;
// sceneFlags: passed to CreateScene; pad: whose buttons the prompts show
	void PlayOnPopup(unsigned int header, unsigned int body, int numOptions, unsigned int, unsigned int* options, unsigned int rhsText,
		unsigned int textFlags, unsigned int sceneFlags, SlGamepad* pad)
	{
		char name[52];
		m_binfosave = false;
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_BlueBoxOpen, OutputRouting_Main);
		m_uNumOptions = numOptions;
		sprintf_s(scenebuffer, 0x1E, "3_OPTION");
		sprintf_s(objectbuffer, 100, "%s\\POP_UP_3_OP", scenebuffer);
		switch (numOptions)
		{
		case 0:
			sprintf_s(scenebuffer, 0x1E, "SMALL");
			sprintf_s(objectbuffer, 100, "%s\\POP_UP_SMALL", scenebuffer);
			break;
		case 1:
			sprintf_s(scenebuffer, 0x1E, "1_OPTION");
			sprintf_s(objectbuffer, 100, "%s\\POP_UP_1_OP", scenebuffer);
			break;
		case 2:
			sprintf_s(scenebuffer, 0x1E, "2_OPTION");
			sprintf_s(objectbuffer, 100, "%s\\POP_UP_2_OP", scenebuffer);
			break;
		}

		if (!EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsSceneCreated(Hash(scenebuffer)))
		{
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->CreateScene(Hash(scenebuffer), true, sceneFlags);
		}
		if (m_uNumOptions > 1)
		{
			char highlight[52];
			sprintf_s(highlight, 0x32, "%s\\OPTIONS_HILIGHT_BOX", scenebuffer);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ShowObject(Hash(highlight), true);
		}
		if (!EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsObjectAnimFinished(Hash("SMALL\\POP_UP_SMALL")))
		{
			SceneManager* const scenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
			const unsigned int end = Hash("ANIM_ON_START");
			const unsigned int start = Hash("ANIM_ON_START");
			scenes->PlayObjectAnimByHash(Hash("SMALL\\POP_UP_SMALL"), start, end, PLAYBACK_LINEAR, true);
		}

		sprintf_s(name, 0x32, "%s\\HEADER", scenebuffer);
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ChangeTextObjectString(Hash(name), header, textFlags);
		sprintf_s(name, 0x32, "%s\\MAIN_BODY_TEXT", scenebuffer);
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ChangeTextObjectString(Hash(name), body, textFlags);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->RemapTextObjButtons(Hash(name), 0, pad, 0, false);
		if (numOptions <= 0)
		{
			sprintf_s(name, 0x32, "%s\\BUTTON_TEXT_LHS", scenebuffer);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, 0x32, "%s\\BUTTON_TEXT_RHS", scenebuffer);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, 0x32, "%s\\ACCEPT_BUTTON", scenebuffer);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(Hash(name), true);
			sprintf_s(name, 0x32, "%s\\BACK_BUTTON", scenebuffer);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->HideObject(Hash(name), true);
		}
		else if (rhsText != 0)
		{
			sprintf_s(name, 0x32, "%s\\BUTTON_TEXT_RHS", scenebuffer);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ChangeTextObjectString(Hash(name), rhsText, textFlags);
		}

		switch (m_uNumOptions)
		{
		case 1:
			sprintf_s(name, 0x32, "%s\\OPTION_1_TEXT", scenebuffer);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ChangeTextObjectString(Hash(name), options[0], textFlags);
			break;
		case 2:
			sprintf_s(name, 0x32, "%s\\OPTION_1_TEXT", scenebuffer);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ChangeTextObjectString(Hash(name), options[0], textFlags);
			sprintf_s(name, 0x32, "%s\\OPTION_2_TEXT", scenebuffer);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ChangeTextObjectString(Hash(name), options[1], textFlags);
			break;
		case 3:
			sprintf_s(name, 0x32, "%s\\OPTION_1_TEXT", scenebuffer);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ChangeTextObjectString(Hash(name), options[0], textFlags);
			sprintf_s(name, 0x32, "%s\\OPTION_2_TEXT", scenebuffer);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ChangeTextObjectString(Hash(name), options[1], textFlags);
			sprintf_s(name, 0x32, "%s\\OPTION_3_TEXT", scenebuffer);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->ChangeTextObjectString(Hash(name), options[2], textFlags);
			break;
		}

		sprintf_s(name, 0x32, "%s\\ACCEPT_BUTTON", scenebuffer);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->RemapTexureObjButton(Hash(name), 'A', pad, 0, false);
		sprintf_s(name, 0x32, "%s\\BACK_BUTTON", scenebuffer);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->RemapTexureObjButton(Hash(name), 'B', pad, 0, false);
		sprintf_s(name, 0x32, "%s\\BUTTON_TEXT_RHS", scenebuffer);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->RemapTextObjButtons(Hash(name), 0, pad, 0, false);
		sprintf_s(name, 0x32, "%s\\BUTTON_TEXT_LHS", scenebuffer);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->RemapTextObjButtons(Hash(name), 0, pad, 0, false);
		{
			SceneManager* const scenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
			const unsigned int end = Hash("ANIM_ON_END");
			const unsigned int start = Hash("ANIM_ON_START");
			scenes->PlayObjectAnimByHash(Hash(objectbuffer), start, end, PLAYBACK_LINEAR, true);
		}

		// the "saving, do not switch off" pop-ups also show the saving icon
		if (body == Hash("SAVE_ICON_STRING") || body == Hash("SAVE_ICON_STRING_WIIU") || body == Hash("SAVE_ICON_STRING_PSP2") ||
			body == Hash("SAVE_ICON_STRING_PS3"))
		{
			m_binfosave = true;
			if (!EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsSceneCreated(Hash("POP_UP_SAVINIG_ICON")))
			{
				EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->CreateScene(Hash("POP_UP_SAVINIG_ICON"), true, sceneFlags);
			}
			SceneManager* const scenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
			const unsigned int on = Hash("ON");
			const unsigned int off = Hash("OFF");
			scenes->PlayObjectAnimByHash(Hash("POP_UP_SAVINIG_ICON\\MAINGROUP"), off, on, PLAYBACK_LINEAR, true);
			SceneManager* const playScenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
			const unsigned int end = Hash("SAVING_LOOP_END");
			const unsigned int start = Hash("SAVING_LOOP_START");
			const unsigned int from = Hash("SAVING_LOOP_START");
			playScenes->PlayObjectAnimByHash(Hash("POP_UP_SAVINIG_ICON\\SAVING_GROUP"), from, start, end, PLAYBACK_LINEAR, -1, true);
		}

		m_PopupTouch.Setup();
		m_PopupTouch.m_pListener = 0;
		m_PopupTouch.m_pMouseListener = 0;
		m_PopupTouch.Start();
	}
}
