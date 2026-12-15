#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "ErrorHandlingManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SeCore/Common/SeRTTI.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SlInput/Common/SlGamepad.h"
#include "SlInput/Common/SlGamepadTouchTilt_Platform.h"
#include "SlInput/Common/SlInput.h"
#include "SlInput/Common/SlInputDevice.h"
#include "World.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/Frontend/cPopupHelper.h"
#include "PopupHelper_functions.h"
#include "SlInput/Common/SlInputDevices.h"
#include "SlMemory/Common/SlMemory.h"
#include "ResourceList.h"
#include "ResourceManager.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Race/Source/Frontend/cFrontEndScene.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeTickRate.h"
#include "PauseHandler.h"
#include "PopUpManagerTypes.h"
#include "SoftResetManager.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "VehicleAudioTweaks.h"
#include "SartTestHooks.h"
#include <new>

class SeMenu;

// The pop-up scenes' resources (a table of resource name and scene hash pairs): loaded into a
// resource list, or straight through the resource manager; once none is loading any more the
// scenes not created yet are created (in no viewport).

struct PopUpSceneResource
{
	const char* m_resource;
	unsigned int m_sceneHash;
};

// PopUpManager: a queue of dialog requests (records of 0x2C bytes, a count, a capacity, flags (bit 0: the index list is
// sorted by priority) and an index capacity), the close requests (a count and a list) and the dialog shown, copied from
// its record: the dialog's definition (the type, the title and text hashes, five button texts), the close callback, its
// data, the pad to show the buttons of (-1 the master's), the input focus to give back (8 none), the default button, a
// platform dialog, and whether it is displayed. The update step, the highlighted and the last button, counters, and a
// gamepad to show the buttons of. ITouchMenu sits in the same object and IMouseMenu too.

namespace
{
	const unsigned int kNoFocus = 8;
	const unsigned int kPopupFocus = 3;

	// Guessed: the names (behaviour). The update step of the dialog shown, in m_inputState: Idle takes the next
	// request and shows it (Opening while its popup animates in, PlatformDialog for a platform dialog); Open
	// reads the input; Closing waits for the popup to animate out; Complete calls the close callback. WaitClose has
	// no writer (it waits for a close request on the dialog, then Complete).
	enum
	{
		kInputState_Idle = 0,
		kInputState_Opening = 1,
		kInputState_Closing = 2,
		kInputState_Open = 3,
		kInputState_PlatformDialog = 4,
		kInputState_WaitClose = 5,
		kInputState_Complete = 6
	};
}

// The dialog definitions (PopUpDialogDef, PopUpManagerTypes.h): the record of an id.
PopUpDialogDef PopupList[83] = {
	{ Hash("TestDlg"), Hash("SAVELOADTEXT"), 0, Hash("TestHeader"), Hash("TestBody"),{ Hash("TestOpt1"), 0, 0, 0, 0 } },
	{ Hash("kCHEAT"), Hash("SAVELOADTEXT"), 50, Hash("CHEATTITLE"), Hash("CHEATBODY"),{ Hash("MSG_BOX_MC_LOAD_ERROR_OPT1"), 0, 0, 0, 0 } },
	{ Hash("kPENALTYPOPUP"), Hash("NETWORKTEXT"), 50, Hash("MSG_BOX_NETWORK_NOTGOLDNON360_HEADER"), Hash("MSG_BOX_PENALTY"),{ Hash("MSG_BOX_OK"), 0, 0, 0, 0 } },
	{ Hash("kTILTCONFIRMPOPUP"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_TILTTITLE"), Hash("MSG_BOX_TILTCONFIRM"),{ Hash("MSG_BOX_OK"), 0, 0, 0, 0 } },
	{ Hash("kALEXKIDDDLC"), Hash("SAVELOADTEXT"), 50, Hash("ALEXKIDDDLCTITLE"), Hash("ALEXKIDDDLCBODY"),{ Hash("MSG_BOX_MC_LOAD_ERROR_OPT1"), 0, 0, 0, 0 } },
	{ Hash("kTIMEATTACKWARNING"), Hash("SAVELOADTEXT"), 50, Hash("WARNING"), Hash("TIMEATTACKWARNINGBODY"),{ Hash("MSG_BOX_MC_LOAD_ERROR_OPT1"), 0, 0, 0, 0 } },
	{ Hash("kPARTYPLAYWARNING"), Hash("SAVELOADTEXT"), 50, Hash("WARNING"), Hash("PARTYPLAYWARNINGBODY"),{ Hash("MSG_BOX_MC_LOAD_ERROR_OPT1"), 0, 0, 0, 0 } },
	{ Hash("kRESETDEFAULTS"), Hash("SAVELOADTEXT"), 50, Hash("RESETDEFAULTSTITLE"), Hash("RESETDEFAULTSBODY"),{ Hash("MSG_BOX_NO"), Hash("MSG_BOX_YES"), 0, 0, 0 } },
	{ Hash("kMATCHMAKINGPOPUPQUIT"), Hash("SAVELOADTEXT"), 50, Hash("MATCHMAKINGPOPUPQUITTITLE"), Hash("MATCHMAKINGPOPUPQUITBODY"),{ Hash("MSG_BOX_NO"), Hash("MSG_BOX_YES"), 0, 0, 0 } },
	{ Hash("kPARTYPOPUPQUIT"), Hash("SAVELOADTEXT"), 50, Hash("PARTYPOPUPQUITTITLE"), Hash("PARTYPOPUPQUITBODY"),{ Hash("MSG_BOX_NO"), Hash("MSG_BOX_YES"), 0, 0, 0 } },
	{ Hash("kPARTY_NODRC"), Hash("MENUSCENE"), 50, Hash("PARTY_NODRC_HEADING"), Hash("PARTY_NODRC_BODY"),{ Hash("PARTY_NODRC_OPT1"), 0, 0, 0, 0 } },
	{ Hash("kPARTY_TOOFEWPLAYERS"), Hash("MENUSCENE"), 50, Hash("PARTY_TOOFEWPLAYERS_HEADING"), Hash("PARTY_TOOFEWPLAYERS_BODY"),{ Hash("PARTY_TOOFEWPLAYERS_OPT1"), 0, 0, 0, 0 } },
	{ Hash("kARE_YOU_SURE"), Hash("POST_RACE_STRINGS"), 50, Hash("ARE_YOU_SURE"), Hash("SELECT"),{ Hash("NO"), Hash("YES"), 0, 0, 0 } },
	{ Hash("kFLIGHT_ASSIST_ENABLE"), Hash("1_OPTION"), 50, Hash("FLIGHT_ASSIST_ENABLE"), Hash("FLIGHT_ASSIST_ENABLE_DESC"),{ Hash("YES"), Hash("NO"), 0, 0, 0 } },
	{ Hash("kFLIGHT_ASSIST_ENABLE_HARD"), Hash("1_OPTION"), 50, Hash("FLIGHT_ASSIST_ENABLE_HARD"), Hash("FLIGHT_ASSIST_ENABLE_HARD_DESC"),{ Hash("OKAY"), 0, 0, 0, 0 } },
	{ Hash("kINVERT_Y"), Hash("1_OPTION"), 50, Hash("INVERT_Y"), Hash("INVERT_Y_DESC"),{ Hash("YES"), Hash("NO"), 0, 0, 0 } },
	{ Hash("kREVERT_Y"), Hash("1_OPTION"), 50, Hash("REVERT_Y"), Hash("REVERT_Y_DESC"),{ Hash("YES"), Hash("NO"), 0, 0, 0 } },
	{ Hash("kFLIGHT_ASSIST_ENABLE_P1"), Hash("1_OPTION"), 50, Hash("FLIGHT_ASSIST_ENABLE"), Hash("FLIGHT_ASSIST_ENABLE_P1"),{ Hash("YES"), Hash("NO"), 0, 0, 0 } },
	{ Hash("kINVERT_Y_P1"), Hash("1_OPTION"), 50, Hash("INVERT_Y"), Hash("INVERT_Y_DESC_P1"),{ Hash("YES"), Hash("NO"), 0, 0, 0 } },
	{ Hash("kFLIGHT_ASSIST_ENABLE_P2"), Hash("1_OPTION"), 50, Hash("FLIGHT_ASSIST_ENABLE"), Hash("FLIGHT_ASSIST_ENABLE_P2"),{ Hash("YES"), Hash("NO"), 0, 0, 0 } },
	{ Hash("kINVERT_Y_P2"), Hash("1_OPTION"), 50, Hash("INVERT_Y"), Hash("INVERT_Y_DESC_P2"),{ Hash("YES"), Hash("NO"), 0, 0, 0 } },
	{ Hash("kFLIGHT_ASSIST_ENABLE_P3"), Hash("1_OPTION"), 50, Hash("FLIGHT_ASSIST_ENABLE"), Hash("FLIGHT_ASSIST_ENABLE_P3"),{ Hash("YES"), Hash("NO"), 0, 0, 0 } },
	{ Hash("kINVERT_Y_P3"), Hash("1_OPTION"), 50, Hash("INVERT_Y"), Hash("INVERT_Y_DESC_P3"),{ Hash("YES"), Hash("NO"), 0, 0, 0 } },
	{ Hash("kFLIGHT_ASSIST_ENABLE_P4"), Hash("1_OPTION"), 50, Hash("FLIGHT_ASSIST_ENABLE"), Hash("FLIGHT_ASSIST_ENABLE_P4"),{ Hash("YES"), Hash("NO"), 0, 0, 0 } },
	{ Hash("kINVERT_Y_P4"), Hash("1_OPTION"), 50, Hash("INVERT_Y"), Hash("INVERT_Y_DESC_P4"),{ Hash("YES"), Hash("NO"), 0, 0, 0 } },
	{ Hash("kFLIGHT_ASSIST_ENABLE_P5"), Hash("1_OPTION"), 50, Hash("FLIGHT_ASSIST_ENABLE"), Hash("FLIGHT_ASSIST_ENABLE_P5"),{ Hash("YES"), Hash("NO"), 0, 0, 0 } },
	{ Hash("kINVERT_Y_P5"), Hash("1_OPTION"), 50, Hash("INVERT_Y"), Hash("INVERT_Y_DESC_P5"),{ Hash("YES"), Hash("NO"), 0, 0, 0 } },
	{ Hash("kFLIGHT_ASSIST_ENABLE"), Hash("1_OPTION"), 50, Hash("FLIGHT_ASSIST_ENABLE"), Hash("FLIGHT_ASSIST_ENABLE_DESC"),{ Hash("YES"), Hash("NO"), 0, 0, 0 } },
	{ Hash("kFLIGHT_ASSIST_ENABLE_HARD"), Hash("1_OPTION"), 50, Hash("FLIGHT_ASSIST_ENABLE_HARD"), Hash("FLIGHT_ASSIST_ENABLE_HARD_DESC"),{ Hash("OKAY"), 0, 0, 0, 0 } },
	{ Hash("kINVERT_Y"), Hash("1_OPTION"), 50, Hash("INVERT_Y"), Hash("INVERT_Y_DESC"),{ Hash("YES"), Hash("NO"), 0, 0, 0 } },
	{ Hash("kREVERT_Y"), Hash("1_OPTION"), 50, Hash("REVERT_Y"), Hash("REVERT_Y_DESC"),{ Hash("YES"), Hash("NO"), 0, 0, 0 } },
	{ Hash("kRESTART"), Hash("HEADER"), 50, Hash("RESTART_HEADER"), Hash("CONFIRM_RESTART"),{ Hash("NO"), Hash("YES"), 0, 0, 0 } },
	{ Hash("kQUIT"), Hash("HEADER"), 50, Hash("QUIT_HEADER"), Hash("CONFIRM_QUIT"),{ Hash("NO"), Hash("YES"), 0, 0, 0 } },
	{ Hash("kEND_SESSION"), Hash("HEADER"), 50, Hash("END_SESSION_HEADER"), Hash("CONFIRM_END_SESSION"),{ Hash("NO"), Hash("YES"), 0, 0, 0 } },
	{ Hash("kRESTART_GP"), Hash("HEADER"), 50, Hash("RESTART_GP_HEADER"), Hash("CONFIRM_RESTART_GP"),{ Hash("NO"), Hash("YES"), 0, 0, 0 } },
	{ Hash("kFORCE_SIGN_IN_WARNING"), Hash("SAVELOADTEXT"), 50, Hash("WARNING"), Hash("FORCED_SIGN_IN_MESSAGE"),{ Hash("MSG_BOX_OK"), 0, 0, 0, 0 } },
	{ Hash("FRIENDLIST_EMPTY"), Hash("SAVELOADTEXT"), 50, Hash("FRIENDLISTEMPTY_HEADING"), Hash("FRIENDLISTEMPTY_BODY"),{ Hash("MSG_BOX_OK"), 0, 0, 0, 0 } },
	{ Hash("KDIALOG_GUEST_AUTOSAVE_WARNING"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_DIALOG_WARNING_AUTOSAVE_OFF_HEADER"), Hash("MSG_BOX_SYSTEM_DISABLED"),{ Hash("MSG_BOX_OK"), 0, 0, 0, 0 } },
	{ Hash("kINFOSAVEWARNING"), Hash("POP_UP_SAVINIG_ICON"), 50, Hash("WARNING"), Hash("SAVE_ICON_STRING"),{ Hash("OKAY"), 0, 0, 0, 0 } },
	{ Hash("kSIGNIN_CHANGE"), Hash("SAVELOADTEXT"), 25, Hash("MSG_BOX_PROFILE_CHANGED_HEADER_NON360"), Hash("MSG_BOX_PROFILE_CHANGED_TEXT_NON360"),{ Hash("MSG_BOX_PROFILE_CHANGED_INVITE_OPT1"), 0, 0, 0, 0 } },
	{ Hash("kCONTROLLER_REMOVED"), Hash("SAVELOADTEXT"), 0, Hash("WARNING"), Hash("PS_NO_CONTROLLER"),{ Hash("MSG_BOX_PROFILE_CHANGED_INVITE_OPT1"), 0, 0, 0, 0 } },
	{ Hash("kDIALOG_SAVE_CORRUPT_SAVE"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_LOAD_CORRUPT_SAVE_HEADER"), Hash("MSG_BOX_MC_LOAD_CORRUPT_SAVE_TEXT"),{ Hash("MSG_BOX_MC_LOAD_CORRUPT_SAVE_OPT1"), Hash("MSG_BOX_MC_LOAD_CORRUPT_SAVE_OPT2"), Hash("MSG_BOX_MC_LOAD_CORRUPT_SAVE_OPT3"), 0, 0 } },
	{ Hash("kDIALOG_DEVICE_ERROR"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_DEVICE_ERROR_HEADER"), Hash("MSG_BOX_MC_DEVICE_ERROR_TEXT"),{ Hash("MSG_BOX_MC_DIALOG_SAVE_NOT_CURRENT_OPT3"), 0, 0, 0, 0 } },
	{ Hash("kDIALOG_DEVICE_ERROR_LOAD"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_DEVICE_ERROR_HEADER"), Hash("MSG_BOX_MC_DEVICE_ERROR_LOAD_TEXT"),{ Hash("MSG_BOX_MC_LOAD_NO_SAVE_OPT2"), 0, 0, 0, 0 } },
	{ Hash("kDIALOG_PROFILE_ERROR"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_PROFILE_ERROR_HEADER"), Hash("MSG_BOX_MC_PROFILE_ERROR_TEXT"),{ Hash("PROFILE_SIGNIN"), Hash("MSG_BOX_MC_DIALOG_WARNING_AUTOSAVE_OFF_OPT1"), 0, 0, 0 } },
	{ Hash("kDIALOG_PROFILE_ERROR"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_PROFILE_ERROR_HEADER"), Hash("MSG_BOX_MC_PROFILE_ERROR_TEXT"),{ Hash("MSG_BOX_MC_PROFILE_ERROR_OPT1"), 0, 0, 0, 0 } },
	{ Hash("kDIALOG_LOAD_ERROR"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_LOAD_ERROR_HEADER"), Hash("MSG_BOX_MC_LOAD_ERROR_TEXT"),{ Hash("MSG_BOX_MC_LOAD_ERROR_OPT1"), 0, 0, 0, 0 } },
	{ Hash("kDIALOG_LOAD_SUCCESS"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_LOAD_SUCCESS_HEADER"), Hash("MSG_BOX_MC_LOAD_SUCCESS_TEXT"),{ Hash("MSG_BOX_MC_LOAD_SUCCESS_OPT1"), 0, 0, 0, 0 } },
	{ Hash("kDIALOG_LOAD_CREATE_SAVE"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_LOAD_CREATE_SAVE_HEADER"), Hash("MSG_BOX_MC_LOAD_CREATE_SAVE_TEXT"),{ Hash("MSG_BOX_MC_LOAD_CREATE_SAVE_OPT1"), Hash("MSG_BOX_MC_LOAD_CREATE_SAVE_OPT3"), 0, 0, 0 } },
	{ Hash("kDIALOG_LOAD_NO_MEMORY_STICK"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_LOAD_NO_MEMORY_STICK_HEADER"), Hash("MSG_BOX_MC_LOAD_NO_MEMORY_STICK_TEXT"),{ Hash("MSG_BOX_MC_LOAD_NO_MEMORY_STICK_OPT1"), Hash("MSG_BOX_MC_LOAD_NO_MEMORY_STICK_OPT2"), 0, 0, 0 } },
	{ Hash("kDIALOG_LOAD_NO_SAVE"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_LOAD_NO_SAVE_HEADER"), Hash("MSG_BOX_MC_LOAD_NO_SAVE_TEXT"),{ Hash("MSG_BOX_MC_LOAD_NO_SAVE_OPT1"), Hash("MSG_BOX_MC_LOAD_NO_SAVE_OPT2"), 0, 0, 0 } },
	{ Hash("kDIALOG_LOAD_CORRUPT_SAVE"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_LOAD_CORRUPT_SAVE_HEADER"), Hash("MSG_BOX_MC_LOAD_CORRUPT_SAVE_TEXT"),{ Hash("MSG_BOX_MC_LOAD_CORRUPT_SAVE_OPT2"), Hash("MSG_BOX_MC_LOAD_CORRUPT_SAVE_OPT3"), 0, 0, 0 } },
	{ Hash("kDIALOG_SAVE_CORRUPT_SAVE"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_LOAD_CORRUPT_SAVE_HEADER"), Hash("MSG_BOX_MC_LOAD_CORRUPT_SAVE_TEXT"),{ Hash("MSG_BOX_MC_LOAD_CORRUPT_SAVE_OPT1"), Hash("MSG_BOX_MC_LOAD_CORRUPT_SAVE_OPT2"), Hash("MSG_BOX_MC_LOAD_CORRUPT_SAVE_OPT3"), 0, 0 } },
	{ Hash("kDIALOG_DELETE_SAVE"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_DIALOG_DELETE_SAVE_HEADER"), Hash("MSG_BOX_MC_DIALOG_DELETE_SAVE_TEXT"),{ Hash("MSG_BOX_MC_DIALOG_DELETE_SAVE_OPT1"), Hash("MSG_BOX_MC_DIALOG_DELETE_SAVE_OPT2"), 0, 0, 0 } },
	{ Hash("kDIALOG_DELETE_SUCCESS"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_DIALOG_DELETE_SUCCESS_HEADER"), Hash("MSG_BOX_MC_DIALOG_DELETE_SUCCESS_TEXT"),{ Hash("MSG_BOX_MC_DIALOG_DELETE_SUCCESS_OPT1"), 0, 0, 0, 0 } },
	{ Hash("kDIALOG_DELETE_ERROR"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_DIALOG_DELETE_ERROR_HEADER"), Hash("MSG_BOX_MC_DIALOG_DELETE_ERROR_TEXT"),{ Hash("MSG_BOX_MC_DIALOG_DELETE_ERROR_OPT1"), 0, 0, 0, 0 } },
	{ Hash("kDIALOG_NOT_ENOUGH_SPACE"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_DIALOG_NOT_ENOUGH_SPACE_HEADER"), Hash("MSG_BOX_MC_DIALOG_NOT_ENOUGH_SPACE_TEXT"),{ Hash("MSG_BOX_MC_DIALOG_NOT_ENOUGH_SPACE_OPT1"), 0, 0, 0, 0 } },
	{ Hash("kDIALOG_SAVE_NOT_CURRENT"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_DIALOG_SAVE_NOT_CURRENT_HEADER"), Hash("MSG_BOX_MC_DIALOG_SAVE_NOT_CURRENT_TEXT"),{ Hash("MSG_BOX_MC_DIALOG_SAVE_NOT_CURRENT_OPT1"), Hash("MSG_BOX_MC_DIALOG_SAVE_NOT_CURRENT_OPT2"), Hash("MSG_BOX_MC_DIALOG_SAVE_NOT_CURRENT_OPT3"), 0, 0 } },
	{ Hash("kDIALOG_CONFIRM_OVERWRITE"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_DIALOG_OVERWRITE_HEADER"), Hash("MSG_BOX_MC_DIALOG_OVERWRITE_TEXT"),{ Hash("MSG_BOX_MC_DIALOG_OVERWRITE_OPT1"), Hash("MSG_BOX_MC_DIALOG_OVERWRITE_OPT2"), 0, 0, 0 } },
	{ Hash("kDIALOG_WARNING_AUTOSAVE_OFF"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_DIALOG_WARNING_AUTOSAVE_OFF_HEADER"), Hash("MSG_BOX_MC_DIALOG_WARNING_AUTOSAVE_OFF_TEXT"),{ Hash("MSG_BOX_MC_DIALOG_WARNING_AUTOSAVE_OFF_OPT2"), Hash("MSG_BOX_MC_DIALOG_WARNING_AUTOSAVE_OFF_OPT1"), 0, 0, 0 } },
	{ Hash("kDIALOG_REQUEST_REALLY_LOAD_DATA"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_DIALOG_REALLY_LOAD_DATA_HEADER"), Hash("MSG_BOX_MC_DIALOG_REALLY_LOAD_DATA_TEXT"),{ Hash("MSG_BOX_MC_DIALOG_REALLY_LOAD_DATA_OPT1"), Hash("MSG_BOX_MC_DIALOG_REALLY_LOAD_DATA_OPT2"), 0, 0, 0 } },
	{ Hash("kDIALOG_NOW_SAVING"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_SAVING_HEADER"), Hash("MSG_BOX_SAVING_TEXT"),{ 0, 0, 0, 0, 0 } },
	{ Hash("kDIALOG_NOW_LOADING"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_LOADING_HEADER"), Hash("MSG_BOX_LOADING_TEXT"),{ 0, 0, 0, 0, 0 } },
	{ Hash("kDIALOG_WARN_DEVICE_REMOVED"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_360_DEVICE_REMOVED_HEADER"), Hash("MSG_BOX_360_DEVICE_REMOVED_TEXT"),{ Hash("MSG_BOX_360_DEVICE_REMOVED_OPT1"), Hash("MSG_BOX_360_DEVICE_REMOVED_OPT2"), 0, 0, 0 } },
	{ Hash("kDIALOG_WARN_DEVICE_REMOVED_LOAD"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_360_DEVICE_REMOVED_HEADER"), Hash("MSG_BOX_360_DEVICE_REMOVED_LOAD_TEXT"),{ Hash("MSG_BOX_360_DEVICE_REMOVED_OPT1"), Hash("MSG_BOX_360_DEVICE_REMOVED_LOAD_OPT2"), 0, 0, 0 } },
	{ Hash("kDIALOG_CONFIRM_CONTINUE_WITHOUT_SAVING"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_CONFIRM_WITHOUT_SAVING_HEADER"), Hash("MSG_BOX_MC_CONFIRM_WITHOUT_SAVING_TEXT"),{ Hash("MSG_BOX_MC_CONFIRM_WITHOUT_SAVING_OPT1"), Hash("MSG_BOX_MC_CONFIRM_WITHOUT_SAVING_OPT2"), 0, 0, 0 } },
	{ Hash("kDIALOG_CONFIRM_CONTINUE_WITHOUT_LOADING"), Hash("SAVELOADTEXT"), 50, Hash("MSG_BOX_MC_CONFIRM_WITHOUT_LOADING_HEADER"), Hash("MSG_BOX_MC_CONFIRM_WITHOUT_LOADING_TEXT"),{ Hash("MSG_BOX_MC_CONFIRM_WITHOUT_LOADING_OPT1"), Hash("MSG_BOX_MC_CONFIRM_WITHOUT_LOADING_OPT2"), 0, 0, 0 } },
	{ Hash("kDIALOG_NETWORK_LOST_CONNECTION"), Hash("NETWORKTEXT"), 40, Hash("MSG_BOX_NETWORK_ERROR_HEADER"), Hash("MSG_BOX_NET_LOST_CONNECTION_PS3_BODY"),{ Hash("MSG_BOX_OK"), 0, 0, 0, 0 } },
	{ Hash("kDIALOG_NETWORK_LOST_CONNECTION_RETURNING"), Hash("NETWORKTEXT"), 30, Hash("MSG_BOX_NETWORK_ERROR_HEADER"), Hash("MSG_BOX_NET_LOST_CONNECTION_RETURNING_PC_BODY"),{ Hash("MSG_BOX_OK"), 0, 0, 0, 0 } },
	{ Hash("kDIALOG_NETWORK_GAME_ERROR"), Hash("NETWORKTEXT"), 50, Hash("MSG_BOX_NETWORK_ERROR_HEADER"), Hash("MSG_BOX_NETWORK_ERROR_GAME_TEXT"),{ Hash("MSG_BOX_OK"), 0, 0, 0, 0 } },
	{ Hash("kDIALOG_NETWORK_LOBBY_ERROR"), Hash("NETWORKTEXT"), 50, Hash("MSG_BOX_NETWORK_ERROR_HEADER"), Hash("MSG_BOX_NETWORK_ERROR_LOBBY_TEXT"),{ Hash("MSG_BOX_OK"), 0, 0, 0, 0 } },
	{ Hash("kDIALOG_HOST_KICKED"), Hash("NETWORKTEXT"), 50, Hash("MSG_BOX_NETWORK_ERROR_HEADER"), Hash("MSG_BOX_NETWORK_HOST_KICK"),{ Hash("MSG_BOX_OK"), 0, 0, 0, 0 } },
	{ Hash("kDIALOG_NO_HOST"), Hash("NETWORKTEXT"), 50, Hash("MSG_BOX_NETWORK_ERROR_HEADER"), Hash("MSG_BOX_NETWORK_ERROR_HOST_LEFT"),{ Hash("MSG_BOX_OK"), 0, 0, 0, 0 } },
	{ Hash("kDIALOG_PEERS_LEFT"), Hash("NETWORKTEXT"), 50, Hash("MSG_BOX_NETWORK_ERROR_HEADER"), Hash("MSG_BOX_NETWORK_ERROR_PLAYERS_LEFT_TEXT"),{ Hash("MSG_BOX_OK"), 0, 0, 0, 0 } },
	{ Hash("kDIALOG_NETWORK_RACE_STATE"), Hash("NETWORKTEXT"), 50, Hash("MSG_BOX_NETWORK_ERROR_HEADER"), Hash("MSG_BOX_NETWORK_ERROR_RETURN_LOBBY"),{ Hash("MSG_BOX_OK"), 0, 0, 0, 0 } },
	{ Hash("kDIALOG_MATCH_NOT_FOUND"), Hash("NETWORKTEXT"), 50, Hash("MSG_BOX_NETWORK_ERROR_HEADER"), Hash("MSG_BOX_NETWORK_ERROR_JOINING_MATCH_UNSPECIFIED"),{ Hash("MSG_BOX_OK"), 0, 0, 0, 0 } },
	{ Hash("kDIALOG_MATCH_FULL"), Hash("NETWORKTEXT"), 50, Hash("MSG_BOX_NETWORK_ERROR_HEADER"), Hash("MSG_BOX_NETWORK_ERROR_JOINING_MATCH_FULL"),{ Hash("MSG_BOX_OK"), 0, 0, 0, 0 } },
	{ Hash("kDIALOG_NOTGOLDENABLED"), Hash("NETWORKTEXT"), 50, Hash("MSG_BOX_NETWORK_NOTGOLDNON360_HEADER"), Hash("MSG_BOX_NETWORK_NOTGOLDNON360BODY"),{ Hash("MSG_BOX_OK"), 0, 0, 0, 0 } },
	{ Hash("kDIALOG_NETWORK_CHAT_RESTRICTED"), Hash("NETWORKTEXT"), 50, Hash("MSG_BOX_CHAT_RESTRICT_TITLE"), Hash("MSG_BOX_CHAT_RESTRICT_BODY"),{ Hash("MSG_BOX_OK"), 0, 0, 0, 0 } },
	{ Hash("kDIALOG_NETWORK_PARENTAL_RESTRICTED"), Hash("NETWORKTEXT"), 50, Hash("MSG_BOX_ONLINE_RESTRICT_TITLE"), Hash("MSG_BOX_ONLINE_RESTRICT"),{ Hash("MSG_BOX_OK"), 0, 0, 0, 0 } },
	{ Hash("kDIALOG_NETWORK_UNABLETOPOST"), Hash("NETWORKTEXT"), 50, Hash("MSG_BOX_NETWORK_ERROR_HEADER"), Hash("MSG_BOX_NETWORK_FAIL_LEADERBOARD"),{ Hash("MSG_BOX_OK"), 0, 0, 0, 0 } },
	{ Hash("kSTEAM_NOT_RUNNING"), Hash("NETWORKTEXT"), 0, Hash("MSG_BOX_NETWORK_ERROR_HEADER"), Hash("MSG_BOX_STEAM_CLIENT_FAILED"),{ Hash("MSG_BOX_OK"), 0, 0, 0, 0 } },
	{ Hash("kQUIT_APP"), Hash("HEADER"), 0, Hash("QUIT_HEADER"), Hash("CONFIRM_QUIT"),{ Hash("NO"), Hash("YES"), 0, 0, 0 } }
};  // 0x00BC7F28

int g_PopUpDialogCount = 83;  // 0x00B66680
int g_PopUpSceneResourceCount = 2;  // 0x00B66684
PopUpSceneResource g_PopUpSceneResources[2] =
{
	{ "ui\\frontend\\saveload\\saveload", Hash("SAVELOADTEXT") },
	{ "ui\\frontend\\saveload\\network", Hash("NETWORKTEXT") }
};  // 0x00B666A4

float g_PopUpRepeatDelay;  // 0x00BC7EE0

PopUpManager* PopUpManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A400

int PopUpManager::IsPopUpDisplayed()
{
	return m_current.m_displayed;
}

// the shown dialog goes (its scene with it when it has no buttons)
void PopUpManager::CloseDialog()
{
	if (m_current.m_displayed != 0)
	{
		PopupHelper::PlayOffPopup();
		if (m_lastButton == -1)
		{
			PopupHelper::KillPopupScene();
		}
	}
}

int PopUpManager::FindDialog(unsigned int id, const void** dialog)
{
	for (int i = 0; i < g_PopUpDialogCount; ++i)
	{
		if (PopupList[i].m_id == id)
		{
			*dialog = &PopupList[i];
			return 1;
		}
	}
	return 0;
}

// the shown dialog is done: the input focus goes back
void PopUpManager::DialogComplete()
{
	if (m_current.m_displayed == 0)
	{
		return;
	}
	if (m_current.m_platformDialog == 0 && m_current.m_returnFocus != kNoFocus)
	{
		SlInput::SetFocusChannel(m_current.m_returnFocus);
	}
	++m_dialogsDone;
	m_current.m_displayed = 0;
	if (m_requests.GetSize() == 0)
	{
		PopupHelper::KillPopupScene();
	}
}

void PopUpManager::TouchMenu_SelectionChanged(unsigned int button)
{
	if (m_current.m_displayed != 0)
	{
		m_pGamepad = g_pTouchScreenDevice;
		if (m_lastButton != -1)
		{
			if (button != static_cast<unsigned int>(m_highlighted))
			{
				PopupHelper::StepHighlighter(button, static_cast<unsigned int>(m_highlighted));
				m_highlighted = button;
				m_touchedAgain = 0;
			}
			else
			{
				m_touchedAgain = 1;
			}
		}
	}
}

void PopUpManager::TouchMenu_Progress()
{
	if (m_current.m_displayed != 0)
	{
		m_pGamepad = g_pTouchScreenDevice;
		if (m_touchedAgain != 0)
		{
			m_touchedAgain = 0;
			const unsigned int button = static_cast<unsigned int>(m_highlighted);
			if (button != 0xFFFFFFFF)
			{
				if (m_current.m_onClose != 0)
				{
					m_current.m_onClose(m_current.m_data, button);
				}
				CloseDialog();
				DialogComplete();
				m_inputState = kInputState_Closing;
			}
		}
	}
}

// a mouse click presses the highlighted button at once
void PopUpManager::MouseMenu_Progress()
{
	if (m_current.m_displayed != 0)
	{
		m_pGamepad = g_pTouchScreenDevice;
		const unsigned int button = static_cast<unsigned int>(m_highlighted);
		if (button != 0xFFFFFFFF)
		{
			if (m_current.m_onClose != 0)
			{
				m_current.m_onClose(m_current.m_data, button);
			}
			CloseDialog();
			DialogComplete();
			m_inputState = kInputState_Closing;
		}
	}
}

// takes the close request for the dialog out of the list (swapping the last one in)
int PopUpManager::PopCloseRequest(unsigned int dialog)
{
	for (unsigned int i = 0; i < m_closeList.GetSize(); ++i)
	{
		if (m_closeList[i] == dialog)
		{
			m_closeList.RemoveAtSwap(i);
			++m_closesDone;
			return 1;
		}
	}
	return 0;
}

// the focus to give back once the dialogs are done (the queued ones too)
void PopUpManager::SetReturnFocus(unsigned int focus)
{
	m_current.m_returnFocus = focus;
	for (unsigned int i = 0; i < m_requests.GetSize(); ++i)
	{
		m_requests[i].m_returnFocus = focus;
	}
}

void PopUpManager::LoadPopupResources(ResourceList* list)
{
	if (list != 0)
	{
		for (int i = 0; i < g_PopUpSceneResourceCount; ++i)
		{
			const SlStringT<char> name(g_PopUpSceneResources[i].m_resource);
			list->AddResource(name, eResourceType_SumoTool, false);
		}
	}
	else
	{
		for (int i = 0; i < g_PopUpSceneResourceCount; ++i)
		{
			const SlStringT<char> name(g_PopUpSceneResources[i].m_resource);
			g_pResourceManager->LoadResource(name, eResourceType_SumoTool, false);
		}
	}
}

int PopUpManager::CreatePopupScenes()
{
	int loading = 0;
	for (int i = 0; i < g_PopUpSceneResourceCount; ++i)
	{
		const SlStringT<char> name(g_PopUpSceneResources[i].m_resource);
		loading |= g_pResourceManager->IsLoading(name);
	}
	if (loading != 0)
	{
		return loading;
	}
	for (int i = 0; i < g_PopUpSceneResourceCount; ++i)
	{
		if (!EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsSceneCreated(g_PopUpSceneResources[i].m_sceneHash))
		{
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->CreateScene(g_PopUpSceneResources[i].m_sceneHash, true, 0);
		}
	}
	return loading;
}

// shows the dialog taken from the queue: the popup scene with its texts and buttons, the input
// focus on the popup and the button prompts of the pad that asked
void PopUpManager::DisplayDialog()
{
	if (m_current.m_displayed == 0 || m_current.m_platformDialog != 0)
	{
		return;
	}
	if (m_current.m_returnFocus == kNoFocus)
	{
		m_current.m_returnFocus = SlInput::ms_uCurrentFocusChannel;
	}
	SlInput::SetFocusChannel(kPopupFocus);
	m_lastButton = -1;
	m_highlighted = -1;
	for (unsigned int button = 0; button < 5; ++button)
	{
		if (m_current.m_dialog->m_buttons[button] != 0)
		{
			++m_lastButton;
			m_highlighted = 0;
		}
	}
	SlInputDevice* pad = SlInput::GetInputDevice(cFrontEndManager::m_MasterPlayerDevice);
	if (m_current.m_pad != 0xFFFFFFFF)
	{
		pad = SlInput::GetInputDevice(m_current.m_pad);
	}
	PopupHelper::KillPopupScene();
	if (m_pGamepad != 0)
	{
		pad = m_pGamepad;
	}
	PopupHelper::PlayOnPopup(m_current.m_dialog->m_header, m_current.m_dialog->m_body, m_lastButton + 1, 0,
		m_current.m_dialog->m_buttons, 0, m_current.m_dialog->m_textSheet, m_current.m_defaultButton,
		static_cast<SlGamepad*>(pad));
	PopupHelper::GetPopupTouch()->m_pListener = this;
	PopupHelper::GetPopupTouch()->m_pMouseListener = this;
	if (m_pGamepad != 0)
	{
		PopupHelper::ReMapPromptButton(static_cast<SlGamepad*>(m_pGamepad));
		return;
	}
	PopupHelper::ReMapPromptButton(static_cast<SlGamepad*>(g_InputDevicesByPad[cFrontEndManager::m_MasterPlayerDevice]));
}

// The shown dialog's gamepad, once its animation is done: a short repeat delay runs out first; then the
// touch screen is updated and, while the dialog is open for input (kInputState_Open), the dialog's pad
// (else the master player's; with the every-pad flag every pad in turn) is read: up and down (d-pad
// bits 1 / 0 of the channel's word, or the stick past 0.4) move the highlighter, the confirm button
// presses the highlighted button, and the back button (the two are swapped where the device says so)
// presses the back button. A pressed button closes and completes the dialog before the callback gets it.
void PopUpManager::UpdateGamepad()
{
	if (m_current.m_displayed == 0)
	{
		SartTestHooks::PopupPress() = 0;  // not in the original: a test run's press for a pop-up that went
	}
	if (m_current.m_displayed == 0 || !PopupHelper::HasPopupAnimFinished())
	{
		return;
	}
	if (g_PopUpRepeatDelay > 0.0f)
	{
		g_PopUpRepeatDelay -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_time;
		return;
	}
	PopupHelper::GetPopupTouch()->Update();
	if (m_inputState != kInputState_Open)
	{
		return;
	}
	unsigned int pad = cFrontEndManager::m_MasterPlayerDevice;
	if (m_current.m_pad != 0xFFFFFFFF)
	{
		pad = m_current.m_pad;
	}
	SlInputDevice* device;
	if (m_current.m_allPads != 0)
	{
		pad = 0;
		device = g_InputDevicesByPad[0];
	}
	else
	{
		device = g_InputDevicesByPad[pad];
	}
	int done = 0;
	if (device == 0)
	{
		return;
	}
	// not in the original: a test run's scripted press (SART_MENUKEYS), read with the first pad
	unsigned int test = SartTestHooks::PopupPress();
	SartTestHooks::PopupPress() = 0;
	while (done == 0 && static_cast<int>(pad) < static_cast<int>(SlInput::GetNumInputDevices()))
	{
		unsigned int confirm = 0x10;
		unsigned int back = 0x80;
		if (static_cast<SlGamepad*>(device)->UseAlternativePrimaryUIButton() != 0)
		{
			confirm = 0x80;
			back = 0x10;
		}
		const float stick = device->m_pPadChannels[device->GetCleanedFocusChannelRead(3)].m_stickY;
		if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(3)].m_pressed & SlGamepadButton_DPadDown) != 0 || stick < -0.4f || (test & cFrontEndManager::Button_Down) != 0)
		{
			m_pGamepad = device;
			PopupHelper::ReMapPromptButton(static_cast<SlGamepad*>(device));
			if (m_lastButton != -1 && m_highlighted < m_lastButton)
			{
				const int to = m_highlighted + 1;
				g_PopUpRepeatDelay = 0.16f;
				m_highlighted = to;
				PopupHelper::PlayHighlighterChange(to, to - 1);
				cFrontEndScene::PlaySound(cFrontEndScene::kSound_Navigate, OutputRouting_Main);
				done = 1;
			}
		}
		else if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(3)].m_pressed & SlGamepadButton_DPadUp) != 0 || stick > 0.4f || (test & cFrontEndManager::Button_Up) != 0)
		{
			m_pGamepad = device;
			PopupHelper::ReMapPromptButton(static_cast<SlGamepad*>(device));
			if (m_lastButton != -1 && m_highlighted > 0)
			{
				const int to = m_highlighted - 1;
				g_PopUpRepeatDelay = 0.16f;
				m_highlighted = to;
				PopupHelper::PlayHighlighterChange(to, to + 1);
				cFrontEndScene::PlaySound(cFrontEndScene::kSound_Navigate, OutputRouting_Main);
				done = 1;
			}
		}
		else if (device->IsChannelPressed(3, confirm) || (test & cFrontEndManager::Button_Accept) != 0)
		{
			m_pGamepad = device;
			PopupHelper::ReMapPromptButton(static_cast<SlGamepad*>(device));
			if (m_highlighted != -1)
			{
				CloseDialog();
				DialogComplete();
				if (m_current.m_onClose != 0)
				{
					m_current.m_onClose(m_current.m_data, static_cast<unsigned int>(m_highlighted));
				}
				m_inputState = kInputState_Closing;
				cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
				done = 1;
			}
		}
		else if (device->IsChannelPressed(3, back) || (test & cFrontEndManager::Button_Cancel) != 0)
		{
			m_pGamepad = device;
			PopupHelper::ReMapPromptButton(static_cast<SlGamepad*>(device));
			if (m_current.m_backIndex != -1)
			{
				CloseDialog();
				DialogComplete();
				if (m_current.m_onClose != 0)
				{
					m_current.m_onClose(m_current.m_data, static_cast<unsigned int>(m_current.m_backIndex));
				}
				m_inputState = kInputState_Closing;
				cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
				done = 1;
			}
		}
		test = 0;
		if (m_current.m_allPads == 0)
		{
			return;
		}
		if (static_cast<int>(++pad) >= 4)
		{
			return;
		}
		device = g_InputDevicesByPad[pad];
		if (device == 0)
		{
			return;
		}
	}
}

// the button {B} chooses on the queued requests for the dialog
void PopUpManager::SetBackIndex(unsigned int dialog, int index)
{
	for (unsigned int i = 0; i < m_requests.GetSize(); ++i)
	{
		if (m_requests[i].m_dialog->m_id == dialog)
		{
			m_requests[i].m_backIndex = index;
		}
	}
}

// The constructor: the dialog state is emptied and each list gets room for 32 entries at once; then the
// highlighted and last buttons are -1.
PopUpManager::PopUpManager()
{
	m_current.m_displayed = 0;
	m_closeRequests = 0;
	m_displayCount = 0;
	m_dialogsDone = 0;
	m_completedOnShow = 0;
	m_closesDone = 0;
	m_closesQueued = 0;
	m_touchedAgain = 0;
	m_pKeptGamepad = 0;
	m_pGamepad = 0;
	m_requests.Reserve(32);
	m_closeList.Reserve(32);
	m_highlighted = -1;
	m_lastButton = -1;
	m_current.m_displayed = 0;
	m_inputState = kInputState_Idle;
	m_requests.DestroyAll();
	m_closeList.DestroyAll();
	m_openCounter = 0;
	m_touchedAgain = 0;
}

// The destructor: the lists free their storage as the members are destroyed.
PopUpManager::~PopUpManager()
{
}

SE_RTTI* PopUpManager::GetSE_RTTI() const
{
	return &PopUpManager::m_SE_RTTI;
}

SE_RTTI* PopUpManager::GetSE_RTTIPtr() const
{
	return &PopUpManager::m_SE_RTTI;
}

int PopUpManager::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int PopUpManager::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void PopUpManager::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* PopUpManager::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int PopUpManager::PostOpenRequest(unsigned int id, void (*onClose)(void*, int), void* data, int pad, unsigned int closeLower, void (*onCancel)(void*), int defaultButton, int allPads)
{
	if (id == Hash("kDIALOG_NOW_SAVING") || id == Hash("kDIALOG_NOW_LOADING"))
	{
		PopupHelper::PlayOnLoadSaveIcon();
		return 1;
	}
	Se_TSortedDataArray<StackDlg>& queue = m_requests;
	StackDlg request;
	request.m_displayed = 0;
	const int found = FindDialog(id, &request.m_pDialogRecord);
	if (found != 0 && request.m_dialog->m_textSheet == Hash("WIIUERROR"))
	{
		request.m_onClose = onClose;
		request.m_data = data;
		request.m_pad = pad;
		request.m_backIndex = -1;
		request.m_defaultButton = defaultButton;
		request.m_onCancel = 0;
		request.m_platformDialog = 1;
		request.m_returnFocus = kNoFocus;
		request.m_allPads = allPads;
		queue.Add(request);
		m_openCounterSaved = m_openCounter;
		m_openCounter = 0;
	}
	else
	{
		for (unsigned int i = 0; i < queue.GetSize(); ++i)
		{
			if (queue[i].m_dialog->m_id == id && queue[i].m_pad == pad)
			{
				return 0;
			}
		}
		if (RaceHandler::IsFullScreen() == 0 && RaceHandler::m_pWorld != 0)
		{
			if (defaultButton == -1)
			{
				defaultButton = RaceHandler::m_pWorld->m_pCameraManager->m_renderList;
			}
		}
		else if (defaultButton == -1)
		{
			defaultButton = 0;
		}
		if (found == 0)
		{
			return 0;
		}
		request.m_onCancel = onCancel;
		request.m_onClose = onClose;
		request.m_data = data;
		request.m_pad = pad;
		request.m_backIndex = -1;
		request.m_defaultButton = defaultButton;
		request.m_platformDialog = 0;
		request.m_returnFocus = kNoFocus;
		request.m_allPads = allPads;
		queue.Add(request);
	}
	queue.Sort();
	if (closeLower != 0)
	{
		for (unsigned int i = queue.GetSize(); i != 0; )
		{
			--i;
			StackDlg& queued = queue.At(i);
			if (queued.m_dialog->m_priority > request.m_dialog->m_priority)
			{
				if (queued.m_onCancel != 0)
				{
					queued.m_onCancel(queued.m_data);
				}
				queue.RemoveAt(i);
			}
		}
	}
	return 1;
}

void PopUpManager::PostCloseRequest(unsigned int id)
{
	if (id == Hash("kDIALOG_NOW_SAVING") || id == Hash("kDIALOG_NOW_LOADING"))
	{
		PopupHelper::KillLoadSaveIconScene();
		return;
	}
	int known = (m_current.m_displayed != 0 && m_current.m_dialog->m_id == id);
	for (unsigned int i = 0; known == 0 && i < m_requests.GetSize(); ++i)
	{
		if (m_requests[i].m_dialog->m_id == id)
		{
			known = 1;
		}
	}
	++m_closeRequests;
	if (known == 0)
	{
		return;
	}
	++m_closesQueued;
	m_closeList.Add(id);
}

// The shown dialog back on the queue (no caller found): the pop-up goes off (its scene too when
// the dialog has no last button), the update step and the shown flag are cleared and the dialog's
// record is queued again and the queue sorted.
void PopUpManager::RequeueShownDialog()
{
	if (m_current.m_displayed == 0)
	{
		return;
	}
	PopupHelper::PlayOffPopup();
	if (m_lastButton == -1)
	{
		PopupHelper::KillPopupScene();
	}
	m_inputState = kInputState_Idle;
	m_current.m_displayed = 0;
	m_requests.Add(m_current);
	m_requests.Sort();
}

void PopUpManager::OnUpdate()
{
	if (SoftResetManager::ms_pSE_RTTI_SINGLETON->IsResetInProgress())
	{
		if (m_current.m_displayed != 0 && m_current.m_onClose != 0)
		{
			m_current.m_onClose(m_current.m_data, -1);
		}
		PopupHelper::KillPopupScene();
		m_current.m_displayed = 0;
		m_inputState = kInputState_Idle;
		m_highlighted = -1;
		m_lastButton = -1;
		m_requests.DestroyAll();
		m_closeList.DestroyAll();
		m_openCounter = 0;
		m_touchedAgain = 0;
		return;
	}
	switch (m_inputState)
	{
	case kInputState_Idle:
		if (m_current.m_displayed != 0 || m_openCounter != 0 || m_requests.GetSize() == 0)
		{
			break;
		}
		m_current = m_requests.At(0);
		m_current.m_displayed = 1;
		m_requests.RemoveAt(0);
		if (PopCloseRequest(m_current.m_dialog->m_id))
		{
			DialogComplete();
			++m_completedOnShow;
			m_current.m_displayed = 0;
			break;
		}
		++m_displayCount;
		DisplayDialog();
		m_inputState = m_current.m_platformDialog != 0 ? kInputState_PlatformDialog : kInputState_Opening;
		break;
	case kInputState_Opening:
		if (PopupHelper::HasPopupAnimFinished())
		{
			m_inputState = kInputState_Open;
		}
		break;
	case kInputState_Closing:
		if (PopupHelper::HasPopupAnimFinished())
		{
			m_inputState = kInputState_Idle;
		}
		break;
	case kInputState_WaitClose:
		if (PopCloseRequest(m_current.m_dialog->m_id))
		{
			m_inputState = kInputState_Complete;
		}
		// falls through
	case kInputState_Complete:
		if (m_current.m_onClose != 0)
		{
			m_current.m_onClose(m_current.m_data, 0);
		}
		DialogComplete();
		m_inputState = kInputState_Idle;
		if (m_requests.GetSize() == 0 || m_requests.At(0).m_platformDialog == 0)
		{
			m_openCounter = m_openCounterSaved;
		}
		break;
	case kInputState_Open:
		if (m_current.m_displayed == 0)
		{
			break;
		}
		if (m_openCounter != 0)
		{
			RequeueShownDialog();
			return;
		}
		if (m_requests.GetSize() > 0 && m_current.m_dialog->m_priority > m_requests.At(0).m_dialog->m_priority)
		{
			CloseDialog();
			m_inputState = kInputState_Closing;
			m_requests.Add(m_current);
			m_requests.Sort();
			m_current.m_displayed = 0;
			break;
		}
		if (PopCloseRequest(m_current.m_dialog->m_id))
		{
			m_inputState = kInputState_Closing;
			CloseDialog();
			DialogComplete();
		}
		if (m_inputState == kInputState_Open)
		{
			UpdateGamepad();
			return;
		}
		break;
	}
}

void PopUpManager::UpdateRenderLists()
{
	if (RaceHandler::m_pWorld == 0)
	{
		return;
	}
	m_pKeptGamepad = m_pGamepad;
	m_pGamepad = 0;
	const unsigned int renderList = RaceHandler::m_pWorld->m_pCameraManager->m_renderList;
	for (unsigned int i = 0; i < m_requests.GetSize(); ++i)
	{
		m_requests[i].m_defaultButton = renderList;
	}
	if (m_current.m_displayed != 0)
	{
		m_current.m_defaultButton = renderList;
		RequeueShownDialog();
	}
}

void PopUpManager::FlushRequests()
{
	for (unsigned int i = 0; i < m_requests.GetSize(); ++i)
	{
		m_requests[i].m_defaultButton = 0;
	}
	if (m_current.m_displayed != 0)
	{
		m_current.m_defaultButton = 0;
		RequeueShownDialog();
	}
	SlInputDevice* const kept = m_pKeptGamepad;
	m_pKeptGamepad = 0;
	m_pGamepad = kept;
}

void PopUpManager::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x005768C0 folded on PC with RaceApp_FrontEndManager::OnOpen
int PopUpManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(this, 1);
	// not in the original: the pop-ups at every fast tick, as the menus (cFrontEndManager::OnOpen; their repeat delay
	// goes by the clock's frame time)
	SeApp_SetManagerFast(this, 1);
	return 1;
}

bool ITouchMenu::TouchMenu_AreaRollOver(unsigned int)
{
	return false;
}
