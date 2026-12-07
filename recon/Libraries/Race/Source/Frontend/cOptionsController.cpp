// The controller options: a vertical menu of eight rows (0 the in-game control: default / tilt /
// touch, 1 invert flight, 2 invert stunts, 3 flight assist, 4 vibration, 5 the default or advanced
// configuration, 6 the button position, 7 steering assist; 1000 the tilt toggle) over the
// "CONTROLLER_OPTIONS" scene showing the pad's layout, and the tilt calibration pop-up (Update steps
// 10, 11, 12 cancel, 15 set). Confirm keeps the settings in the profile and the master user and
// saves; back drops them.
//
// The names of the unnamed helpers
// of this file are descriptive (w31.manual.csv).
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "Libraries/MemoryCard/Common/SeMemoryCardManager.h"
#include "SlInput/Common/SlGamepadTouchTilt_Platform.h"
#include "SlInput/Common/SlInputDevice.h"
#include "Libraries/Race/Source/UserManager.h"
#include "cASNProfile.h"
#include "cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cFrontEndScene.h"
#include "cHeaderHelper.h"
#include "cLicence.h"
#include "cMouseMenuHelper.h"
#include "cOptions.h"
#include "cOptionsController.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "cVerticalMenuHelper.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include <new>
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlCore/Common/SlMemoryFunctions.h"
#include "Libraries/Race/Source/RacingGame/UIDataFunctions.h"
#include "SlInput/Common/SlInput.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "SlInput/PcDx9/SlInput_Platform.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

unsigned int cOptionsController::m_uiSelectedPos;                           // 0x00C57760

namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: its parts triggered on, waiting for them.
	enum
	{
		kPreStep_Open = 0,
		kPreStep_Opening = 1
	};

	// Guessed: the names. The scene's steps in m_updateStep: taking input; the tilt calibration pop-up coming on, calibrating, cancelled, set.
	enum
	{
		kStep_Input = 0,
		kStep_TiltOpening = 10,
		kStep_TiltCalibrating = 11,
		kStep_TiltCancelled = 12,
		kStep_TiltSet = 15
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: its parts triggered off, waiting for them (and saving), waiting for the save.
	enum
	{
		kPostStep_Close = 0,
		kPostStep_Closing = 1,
		kPostStep_Saving = 2
	};

	// Guessed: the row names (the SetupMenu label of each row)
	enum
	{
		kRow_InGameControls = 0,
		kRow_InvertFlight = 1,
		kRow_InvertStunts = 2,
		kRow_FlightAssist = 3,
		kRow_Vibration = 4,
		kRow_ControllerType = 5,
		kRow_ButtonPos = 6,
		kRow_SteeringAssist = 7,
		kRow_TiltToggle = 1000
	};
}

cOptionsController::cOptionsController()
{
	m_back = 0;
	cOptionsController::m_uiSelectedPos = 0;
	m_vibration = g_ASNProfile->m_userFlags;
	m_invertFlight = g_ASNProfile->m_invertFlight;
	m_tiltOn = g_ASNProfile->m_tiltOn;
	m_invertStunts = g_ASNProfile->m_invertStunts;
	m_flightAssist = g_ASNProfile->m_flightAssist;
	m_advanced = g_ASNProfile->m_advanced;
	m_layout = 5;
	m_controlType = g_ASNProfile->m_altControl;
	m_steeringAssist = static_cast<unsigned int>(g_ASNProfile->m_lastPlayers);
	m_buttonPosition = static_cast<unsigned int>(g_ASNProfile->m_difficulty2);
}

// the controller screen for a pad type: its layout, the console pointer sets hidden, coming on
void cOptionsController::ShowControllerScreen(unsigned int padType)
{
	if (!ToolSceneManager()->IsSceneCreated(Hash("CONTROLLER_OPTIONS")))
	{
		ToolSceneManager()->CreateScene(Hash("CONTROLLER_OPTIONS"), true, 0);
	}
	m_layout = GetControllerOptionsLayout(padType);
	ToolSceneManager()->HideObject(Hash("CONTROLLER_OPTIONS\\POINTERS_360"), true);
	ToolSceneManager()->HideObject(Hash("CONTROLLER_OPTIONS\\POINTERS_PS3"), true);
	ToolSceneManager()->HideObject(Hash("CONTROLLER_OPTIONS\\POINTERS_VITA"), true);
	{
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int endHash = Hash("ON");
		const unsigned int startHash = Hash("OFF");
		scenes->PlayObjectAnimByHash(Hash("CONTROLLER_OPTIONS\\MAINGROUP"), startHash, endHash, PLAYBACK_LINEAR, true);
	}
	m_padAnimStep = kPadAnim_Showing;
}

void cOptionsController::SetupHeaderAndButtons()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("MENUSCENE"), Hash("OPTIONS_CONTROLLER_SELECT_VITA"), Hash("SUBHEADER_OPTIONSCONTROLLER_VITA"), 1, 0);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("MENUSCENE"), 0, true, 3, false, "{A}", Hash("CONFIRM"), "{B}", Hash("CANCEL"), "{Y}", Hash("LICENCE"), 0);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
}

// the eight rows with the settings being edited; the in-game control row only with tilt or touch
void cOptionsController::SetupMenu()
{
	const unsigned int tilt = IsTiltSensorAvailable() ? Hash("CONTROLS_TILT") : 0;
	const unsigned int touch = IsTouchScreenAvailable() ? Hash("CONTROLS_TOUCH") : 0;
	if (m_uiSelectedPos == kRow_InGameControls && tilt == 0 && touch == 0)
	{
		m_uiSelectedPos = kRow_InvertFlight;
	}
	m_numRows = 8;
	::cVerticalMenuHelper::SetDetails(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu, false, true, 0, 0, static_cast<int>(Hash("MENUSCENE")),
		static_cast<int>(m_numRows), m_uiSelectedPos,
		0, Hash("IN_GAME_CONTROLS"), 3, m_controlType,
		0, Hash("OPTIONS_INVERT_FLIGHT"), 1, m_invertFlight == 0,
		0, Hash("OPTIONS_INVERT_STUNTS"), 1, m_invertStunts == 0,
		0, Hash("OPTIONS_FLIGHT_ASSIST"), 1, static_cast<int>(m_flightAssist),
		0, Hash("OPTIONS_VIBRATION"), 1, static_cast<int>(m_vibration),
		0, Hash("OPTIONS_CONTROLLERTYPE"), 3, static_cast<int>(m_advanced),
		0, Hash("BUTTON_POS"), 3, static_cast<int>(m_buttonPosition),
		0, Hash("STEERING_ASSIST"), 3, static_cast<int>(m_steeringAssist));
	if (tilt == 0 && touch == 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->HideRow(kRow_InGameControls);
	}
	else
	{
		::cVerticalMenuHelper::SetThreeOptionTexts(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu, kRow_InGameControls, 3, Hash("CONTROLS_DEFAULT"), tilt, touch);
	}
	const unsigned int low = Hash("BUTON_POS_LOW");
	const unsigned int middle = Hash("BUTTON_POS_MIDDLE");
	::cVerticalMenuHelper::SetThreeOptionTexts(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu, kRow_ButtonPos, 3, Hash("BUTTON_POS_HIGH"), middle, low);
	const unsigned int extra = Hash("STEERING_EXTRA");
	const unsigned int normal = Hash("CONTROLS_DEFAULT");
	::cVerticalMenuHelper::SetThreeOptionTexts(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu, kRow_SteeringAssist, 3, Hash("STEERING_NONE"), normal, extra);
	const unsigned int advanced = Hash("CONTROLS_ADVANCED");
	::cVerticalMenuHelper::SetThreeOptionTexts(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu, kRow_ControllerType, 2, Hash("CONTROLS_DEFAULT"), advanced);
}

// the pointers for the control type (pad, tilt or touch) with the default or advanced
// configuration, and the button position title
void cOptionsController::UpdateControlMethod()
{
	unsigned int pointers = Hash("CONTROLLER_OPTIONS\\POINTERS_360");
	const unsigned int title = Hash("CONTROLLER_OPTIONS\\TITLE_DEFAULT");
	const unsigned int position = Hash("CONTROLLER_OPTIONS\\TITLE_POS");
	const unsigned int config = (m_advanced ? Hash("ADVANCED_CONFIG") : Hash("DEFAULT_CONFIG"));
	if (m_controlType == UserControlOptions::kAltControl_Touch)
	{
		pointers = Hash("CONTROLLER_OPTIONS\\POINTERS_TOUCH");
	}
	else if (m_controlType == UserControlOptions::kAltControl_Tilt)
	{
		pointers = Hash("CONTROLLER_OPTIONS\\POINTERS_TILT");
	}
	if (m_advanced)
	{
		ToolSceneManager()->PlayObjectAnimByHash(pointers, config, config, PLAYBACK_LINEAR, true);
		ToolSceneManager()->ChangeTextObjectString(title, Hash("ADVANCED_CONFIG"));
	}
	else
	{
		ToolSceneManager()->PlayObjectAnimByHash(pointers, config, config, PLAYBACK_LINEAR, true);
		ToolSceneManager()->ChangeTextObjectString(title, Hash("DEFAULT_CONFIG"));
	}
	SceneManager* const scenes = ToolSceneManager();
	scenes->PlayObjectAnimByHash(position, Hash("OPTIONS"), Hash("OPTIONS"), PLAYBACK_LINEAR, true);
}

// leaving: the bar, header, menu and controller screen go off; confirmed settings go to the profile
// and the master user and are saved
void cOptionsController::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(m_back);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->TriggerOff(true, true, true);
		{
			SceneManager* const scenes = ToolSceneManager();
			const unsigned int endHash = Hash("OFF_END");
			const unsigned int startHash = Hash("OFF_START");
			scenes->PlayObjectAnimByHash(Hash("CONTROLLER_OPTIONS\\MAINGROUP"), startHash, endHash, PLAYBACK_LINEAR, true);
		}
		m_postUpdateStep = kPostStep_Closing;
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_LargePaneOff, OutputRouting_Main);
	}
	if (m_postUpdateStep == kPostStep_Closing && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->HasVerticalMenuHelperAnimFinished())
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("CONTROLLER_OPTIONS\\MAINGROUP")) != 0)
		{
			if (m_back == 0)
			{
				g_ASNProfile->m_userFlags = m_vibration;
				g_ASNProfile->m_invertFlight = m_invertFlight;
				g_ASNProfile->m_tiltOn = m_tiltOn;
				g_ASNProfile->m_invertStunts = m_invertStunts;
				g_ASNProfile->m_flightAssist = m_flightAssist;
				g_ASNProfile->m_advanced = m_advanced;
				g_ASNProfile->m_altControl = m_controlType;
				g_ASNProfile->m_lastPlayers = m_steeringAssist;
				g_ASNProfile->m_difficulty2 = m_buttonPosition;
				UserControlOptions& options =
					GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetOrAddUser(cFrontEndManager::m_MasterPlayerDevice)->m_controlOptions;
				options.m_invertFlight = g_ASNProfile->m_invertFlight;
				options.m_rumble = g_ASNProfile->m_userFlags;
				options.m_invertStunts = g_ASNProfile->m_invertStunts;
				options.m_flightAssist = g_ASNProfile->m_flightAssist;
				options.m_tiltOn = g_ASNProfile->m_tiltOn;
				options.m_advanced = static_cast<char>(g_ASNProfile->m_advanced) != 0;
				options.m_altControl = g_ASNProfile->m_altControl;
				options.m_pilotAid = g_ASNProfile->m_lastPlayers;
				options.m_buttonPosition = g_ASNProfile->m_difficulty2;
				g_ASNProfile->OnSave();
				if (m_back == 0)
				{
					SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->StartAutoSave();
				}
			}
			m_postUpdateStep = kPostStep_Saving;
		}
	}
	if (m_postUpdateStep == kPostStep_Saving && SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->m_state == SeMemoryCardManager::kState_Idle)
	{
		NextState();
	}
}

void cOptionsController::ClearData()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->Kill();
	ToolSceneManager()->KillScene(Hash("TILT_CALIBRATION"));
	ToolSceneManager()->KillScene(Hash("CONTROLLER_OPTIONS"));
}

// back to the options menu either way
void cOptionsController::Finish()
{
	// backed out or not, the options menu comes back
	if (m_back != 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cOptions", new ::cOptions(), 3);
	}
	else
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cOptions", new ::cOptions(), 3);
	}
}

// the tilt row's "calibrate": the calibration pop-up with its three touch areas
void cOptionsController::TouchMenu_Progress()
{
	if (m_updateStep != kStep_Input || m_state != kSceneState_Update)
	{
		return;
	}
	ToolSceneManager()->CreateScene(Hash("TILT_CALIBRATION"), true, 0);
	{
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int endHash = Hash("ANIM_ON_END");
		const unsigned int startHash = Hash("ANIM_ON_START");
		scenes->PlayObjectAnimByHash(Hash("TILT_CALIBRATION\\POP_UP_TILT_CALIBRATION"), startHash, endHash, PLAYBACK_LINEAR, true);
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("TILT_CALIBRATION\\OPTION_SET_LEFT_POINTER"), 0, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("TILT_CALIBRATION\\OPTION_CANCEL_POINTER"), 1, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("TILT_CALIBRATION\\OPTION_SET_RIGHT_POINTER"), 2, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->m_pListener = this;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Start();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = this;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
	m_updateStep = kStep_TiltOpening;
}

void cOptionsController::TouchMenu_SelectionChanged(unsigned int row)
{
	if (m_updateStep == kStep_Input && m_state == kSceneState_Update && row != m_uiSelectedPos)
	{
		m_uiSelectedPos = row;
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
	}
}

// the controller screen follows the master pad: shown once the menu is up, redrawn when the pad's
// layout changes
void cOptionsController::UpdatePadAnim()
{
	switch (m_padAnimStep)
	{
	case kPadAnim_Wait:
		if (m_state == kSceneState_Update)
		{
			ShowControllerScreen(static_cast<unsigned int>(PartyManager::GetMemberPadType(PartyManager::GetMasterMember())));
			UpdateControlMethod();
			m_padAnimStep = kPadAnim_Showing;
		}
		return;
	case kPadAnim_Showing:
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("CONTROLLER_OPTIONS\\MAINGROUP")) != 0)
		{
			m_padAnimStep = kPadAnim_Shown;
		}
		// (falls through)
	case kPadAnim_Shown:
		if (GetControllerOptionsLayout(static_cast<unsigned int>(PartyManager::GetMemberPadType(PartyManager::GetMasterMember()))) !=
			m_layout)
		{
			ToolSceneManager()->MoveObjectToKeyFrame(Hash("CONTROLLER_OPTIONS\\MAINGROUP"), Hash("OFF"), PLAYBACK_LINEAR, true);
			m_padAnimStep = kPadAnim_Hiding;
		}
		return;
	case kPadAnim_Hiding:
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("CONTROLLER_OPTIONS\\MAINGROUP")) != 0)
		{
			m_padAnimStep = kPadAnim_Wait;
		}
		return;
	}
}

// the tilt screen's button position pointer (HIGH / MIDDLE / LOW)
void cOptionsController::ShowButtonPosition()
{
	unsigned int position = 0;
	switch (m_buttonPosition)
	{
	case UserControlOptions::kButtonPosition_High:
		position = Hash("HIGH");
		break;
	case UserControlOptions::kButtonPosition_Middle:
		position = Hash("MIDDLE");
		break;
	case UserControlOptions::kButtonPosition_Low:
		position = Hash("LOW");
		break;
	}
	ToolSceneManager()->PlayObjectAnimByHash(Hash("CONTROLLER_OPTIONS\\POINTERS_POS_TILT"), position, position, PLAYBACK_LINEAR, true);
	UpdateControlMethod();
}

// the tilt calibration pop-up's choices
void cOptionsController::TouchMenu_AreaPressed(unsigned int area)
{
	if (area > 2)
	{
		return;
	}
	if (area == 1)
	{
		{
			SceneManager* const scenes = ToolSceneManager();
			const unsigned int endHash = Hash("PRESS_END");
			const unsigned int startHash = Hash("PRESS_START");
			scenes->PlayObjectAnimByHash(Hash("TILT_CALIBRATION\\OPTION_CANCEL"), startHash, endHash, PLAYBACK_LINEAR, true);
		}
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Back, OutputRouting_Main);
		m_updateStep = kStep_TiltCancelled;
		return;
	}
	if (area == 0)
	{
		{
			SceneManager* const scenes = ToolSceneManager();
			const unsigned int endHash = Hash("PRESS_END");
			const unsigned int startHash = Hash("PRESS_START");
			scenes->PlayObjectAnimByHash(Hash("TILT_CALIBRATION\\OPTION_SET_LEFT"), startHash, endHash, PLAYBACK_LINEAR, true);
		}
	}
	else if (area == 2)
	{
		{
			SceneManager* const scenes = ToolSceneManager();
			const unsigned int endHash = Hash("PRESS_END");
			const unsigned int startHash = Hash("PRESS_START");
			scenes->PlayObjectAnimByHash(Hash("TILT_CALIBRATION\\OPTION_SET_RIGHT"), startHash, endHash, PLAYBACK_LINEAR, true);
		}
	}
	if (g_pTouchScreenDevice != 0)
	{
		g_pTouchScreenDevice->CalibrateTilt();
	}
	::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
	m_updateStep = kStep_TiltSet;
}

// the rows and screen parts of a control type (UserControlOptions::kAltControl_): the pad (the message, the pad
// rows), tilt (the tilt screen, its rows and the tilt toggle), touch (the touch pointers)
void cOptionsController::ShowControlRows(int controlType)
{
	ToolSceneManager()->HideObject(Hash("CONTROLLER_OPTIONS\\CONTROLLERS_GROUP"), true);
	switch (controlType)
	{
	case UserControlOptions::kAltControl_Pad:
		{
			ToolSceneManager()->ShowObject(Hash("CONTROLLER_OPTIONS\\CONTROL_MESSAGE_GROUP"), true);
		}
		ToolSceneManager()->HideObject(Hash("CONTROLLER_OPTIONS\\POINTERS_TOUCH"), true);
		ToolSceneManager()->HideObject(Hash("CONTROLLER_OPTIONS\\TILT_GROUP"), true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->ShowRow(kRow_Vibration);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->HideRow(kRow_ControllerType);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->HideRow(kRow_ButtonPos);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->HideRow(kRow_SteeringAssist);
		break;
	case UserControlOptions::kAltControl_Tilt:
		{
			ToolSceneManager()->HideObject(Hash("CONTROLLER_OPTIONS\\CONTROL_MESSAGE_GROUP"), true);
		}
		ToolSceneManager()->HideObject(Hash("CONTROLLER_OPTIONS\\POINTERS_TOUCH"), true);
		ToolSceneManager()->ShowObject(Hash("CONTROLLER_OPTIONS\\TILT_GROUP"), true);
		ShowButtonPosition();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->HideRow(kRow_Vibration);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->ShowRow(kRow_ControllerType);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->ShowRow(kRow_ButtonPos);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->ShowRow(kRow_SteeringAssist);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->ShowRow(0x3E9);
		m_tiltOn = 1;
		return;
	case UserControlOptions::kAltControl_Touch:
		{
			ToolSceneManager()->HideObject(Hash("CONTROLLER_OPTIONS\\CONTROL_MESSAGE_GROUP"), true);
		}
		ToolSceneManager()->ShowObject(Hash("CONTROLLER_OPTIONS\\POINTERS_TOUCH"), true);
		ToolSceneManager()->HideObject(Hash("CONTROLLER_OPTIONS\\TILT_GROUP"), true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->HideRow(kRow_Vibration);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->ShowRow(kRow_ControllerType);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->HideRow(kRow_ButtonPos);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->ShowRow(kRow_SteeringAssist);
		break;
	default:
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->HideRow(0x3E9);
	m_tiltOn = 0;
}

// the menu: confirm keeps, back drops, up / down move over the visible rows, left / right change the
// row (the control type, toggles, the configuration, the button position, steering assist, the tilt
// toggle), the licence button opens the licence; then the tilt calibration pop-up's steps
void cOptionsController::Update()
{
	UpdatePadAnim();
	if (cLicence::m_bTriggeredLicence)
	{
		return;
	}
	if (m_updateStep == kStep_Input)
	{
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
			m_back = 1;
			::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Back, OutputRouting_Main);
			NextState();
			return;
		}
		unsigned int row;
		if ((buttons & ::cFrontEndManager::Button_Down) != 0)
		{
			row = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->GetNextVisibleRow(m_uiSelectedPos);
		}
		else if ((buttons & ::cFrontEndManager::Button_Up) != 0)
		{
			row = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->GetPreviousVisibleRow(m_uiSelectedPos);
		}
		else
		{
			if ((buttons & ::cFrontEndManager::Button_Left) != 0 || buttons == 0x10)
			{
				const bool right = buttons == 0x10;
				switch (m_uiSelectedPos)
				{
				case kRow_InGameControls:
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->StepThreeOption(m_uiSelectedPos, right, false);
					m_controlType = static_cast<unsigned int>(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->m_values[m_uiSelectedPos]);
					ShowControlRows(m_controlType);
					::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_NavAlt, OutputRouting_Main);
					return;
				case kRow_InvertFlight:
					m_invertFlight = m_invertFlight == 0;
					break;
				case kRow_InvertStunts:
					m_invertStunts = m_invertStunts == 0;
					break;
				case kRow_FlightAssist:
					m_flightAssist = m_flightAssist == 0;
					break;
				case kRow_Vibration:
					m_vibration = m_vibration == 0;
					break;
				case kRow_ControllerType:
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->StepThreeOption(m_uiSelectedPos, right, false);
					m_advanced = static_cast<unsigned int>(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->m_values[m_uiSelectedPos]) != 0;
					UpdateControlMethod();
					::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_NavAlt, OutputRouting_Main);
					return;
				case kRow_ButtonPos:
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->StepThreeOption(m_uiSelectedPos, right, false);
					m_buttonPosition = static_cast<unsigned int>(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->m_values[m_uiSelectedPos]);
					ShowButtonPosition();
					::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_NavAlt, OutputRouting_Main);
					return;
				case kRow_SteeringAssist:
					cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->StepThreeOption(m_uiSelectedPos, right, false);
					m_steeringAssist = static_cast<unsigned int>(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->m_values[m_uiSelectedPos]);
					::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_NavAlt, OutputRouting_Main);
					return;
				case kRow_TiltToggle:
					m_tiltOn = m_tiltOn == 0;
					break;
				}
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->MoveToggle(m_uiSelectedPos);
				::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_NavAlt, OutputRouting_Main);
				return;
			}
			if ((buttons & ::cFrontEndManager::Button_Y) != 0)
			{
				::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
				::cLicence::SetLicenceType(false, 0);
				::cLicence* const licence = new (kMemAlloc) ::cLicence();
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", licence, 0x37);
			}
			return;
		}
		if (row != m_uiSelectedPos)
		{
			m_uiSelectedPos = row;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->SetHighlighterTouch(row);
			::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
		}
		return;
	}
	if (m_updateStep == kStep_TiltOpening)
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("TILT_CALIBRATION\\POP_UP_TILT_CALIBRATION")) != 0)
		{
			m_updateStep = kStep_TiltCalibrating;
		}
		return;
	}
	if (m_updateStep == kStep_TiltCalibrating)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
		return;
	}
	if (m_updateStep == kStep_TiltCancelled)
	{
		if (GetSceneManager()->IsObjectAnimFinished(Hash("TILT_CALIBRATION\\OPTION_CANCEL")) == 0)
		{
			return;
		}
	}
	else if (m_updateStep != kStep_TiltSet)
	{
		return;
	}
	// the pop-up is done: the menu comes back
	GetSceneManager()->KillScene(Hash("TILT_CALIBRATION"));
	SetupMenu();
	SetupHeaderAndButtons();
	ShowControlRows(m_controlType);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->m_pTouchListener = this;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->m_pMouseListener = this;
	m_updateStep = kStep_Input;
}

// a touched or dragged row changes its setting (with the move sound when it changed)
void cOptionsController::TouchMenu_ValueChanged(unsigned int row, unsigned int value)
{
	if (m_updateStep != kStep_Input || m_state != kSceneState_Update || row > kRow_TiltToggle)
	{
		return;
	}
	bool changed;
	if (row == kRow_TiltToggle)
	{
		changed = m_tiltOn != (value != 0);
		m_tiltOn = value != 0;
	}
	else
	{
		switch (row)
		{
		case kRow_InGameControls:
			changed = static_cast<unsigned int>(m_controlType) != value;
			m_controlType = value;
			ShowControlRows(static_cast<int>(value));
			break;
		case kRow_InvertFlight:
			changed = m_invertFlight != (value != 0);
			m_invertFlight = value != 0;
			break;
		case kRow_InvertStunts:
			changed = m_invertStunts != (value != 0);
			m_invertStunts = value != 0;
			break;
		case kRow_FlightAssist:
			changed = value != 0;
			m_flightAssist = changed;
			break;
		case kRow_Vibration:
			changed = m_vibration != (value != 0);
			m_vibration = value != 0;
			break;
		case kRow_ControllerType:
			changed = value != 0;
			m_advanced = changed;
			UpdateControlMethod();
			break;
		case kRow_ButtonPos:
			changed = m_buttonPosition != value;
			m_buttonPosition = value;
			if (!changed)
			{
				return;
			}
			ShowButtonPosition();
			break;
		case kRow_SteeringAssist:
			changed = m_steeringAssist != value;
			m_steeringAssist = value;
			break;
		default:
			return;
		}
	}
	if (changed)
	{
		::cFrontEndScene::StopSound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
	}
}

// the menu and controller screen come on for the master pad, then wait for the panels
void cOptionsController::PreUpdate()
{
	if (m_preUpdateStep == kPreStep_Open)
	{
		SetupMenu();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->m_pTouchListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->m_pMouseListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->TriggerOn(true, true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->m_shown = 0;
		unsigned int pad = cFrontEndManager::m_MasterPlayerDevice;
		if (static_cast<int>(pad) < 0)
		{
			pad = 0;
		}
		ShowControllerScreen(static_cast<unsigned int>(PartyManager::GetMemberPadType(pad)));
		UpdateControlMethod();
		ShowControlRows(m_controlType);
		SetupHeaderAndButtons();
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_LargePaneOn, OutputRouting_Main);
		m_preUpdateStep = kPreStep_Opening;
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->HasVerticalMenuHelperAnimFinished())
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->m_shown = 1;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pVerticalMenu->SetHighlighter(m_uiSelectedPos, true, true, true, false, false);
		NextState();
	}
}

cOptionsController::~cOptionsController()
{
}
