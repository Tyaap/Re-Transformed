#include "Libraries/Race/Source/GenHashTable_AnnouncerHashes.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffScreenFit.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeTickRate.h"
#include "SeRender/Common/SeCamera.h"
#include "SlInput/Common/SlGamepad.h"
#include "SlInput/Common/SlGamepadVirtual_Platform.h"
#include "SlInput/Common/SlMouse.h"
#include "SlPhysics/Common/SlXML.h"
#include "cFrontEndManager.h"
#include "SeCore/Common/SeMessageManagerTypes.h"
#include "SlInput/Common/SlInputDevices.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "stFrontEndExposedGlobals.inl"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/Frontend/cFrontEndScene.h"
#include "Libraries/Race/Source/Frontend/cButtonBar.h"
#include "Libraries/Race/Source/Frontend/cTouchMenuHelper.h"
#include "Libraries/Race/Source/Frontend/cTouchAreaList.h"
#include "Libraries/Race/Source/Frontend/cMouseMenuHelper.h"
#include "c3dManager.h"
#include "Libraries/Race/Source/Frontend/cNetwork.h"
#include "Libraries/Race/Source/Frontend/cTitleScreen.h"
#include "Libraries/Race/Source/Frontend/cASNProfile.h"
#include "Libraries/Race/Source/SoftResetManager.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "Libraries/Race/Source/AudioGameSyncs.h"
#include "Libraries/Race/Source/ResourceManager.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "SeCore/Common/SeApp.h"
#include "Libraries/Race/Source/PopupHelper_functions.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/Frontend/cFriendsMenu.h"
#include "Libraries/Race/Source/Frontend/cLicence.h"
#include "Libraries/Race/Source/Frontend/cPartyPlayGameModeSelect.h"
#include "SeRender/Common/SeWindowManager.inl"
#include "SlInput/Common/SlInputDevice.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "Libraries/SumoPlatform/Common/SumoUserManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "SlInput/Common/SlInput.h"
#include <chrono>
#include "SlInput/Common/SlKeyboardRecord.h"
#include "Libraries/Race/Source/GameDataLoader.h"
#include "Libraries/Race/Source/UserManager.h"
#include "Libraries/Race/Source/User.h"
#include "Libraries/Race/Source/SecondaryScreenManager.h"
#include "Libraries/Race/Source/Frontend/cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/Frontend/cBackFromGame.h"
#include "Libraries/Race/Source/Frontend/cStartup.h"
#include "Libraries/Race/Source/Frontend/cGrandPrixPodium.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/GrandPrixTournament.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "SeCore/Common/SePtrBase.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SeCreateNode.h"
#include "Libraries/Race/Source/AnimationState.h"
#include "Libraries/Race/Source/Frontend/cPartyPlayChooseNetType.h"
#include "RaceHandler.h"
#include "CameraManager.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Movie/Source/MoviePlayer2.h"
#include "SlFile/Common/SlFile.h"
#include "Libraries/SumoNet/SumoNet/NetManager.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "Libraries/Race/Source/Frontend/cMenuHelper.h"
#include "Libraries/Race/Source/Frontend/cVerticalMenuHelper.h"
#include "Libraries/Race/Source/Frontend/cHeaderHelper.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SlCore/PcDx9/SlClock.h"
#include "SlCore/Common/SlSystemTimeFields.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/LeaderboardFEHelpers.h"
#include "eFrontEndMode.h"
#include "SlParticle/Common/SlParticleEmitter.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Environment_Node.h"
#include "SeRender/Common/SeWindow.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/GamePause.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_FramePositions.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include <stdio.h>
#include <time.h>
#include "Libraries/Race/Source/SartTestHooks.h"
#include <string.h>
#include <math.h>

class SeMenu;
class SlXMLAttribute;

// The scene list, transitions, music and the network lobby flow.
// The scenes run by the manager are kept in a std::list (head node pointer, count) of FeSceneEntry records allocated by AddScene:
// {name hash, priority, scene, name[0x34]}. The entry's name is that of the scene being processed. cFrontEndScene keeps its state
// (0 start, 1 pre-update, 2 running, 3 post-update, 4 finished) and its paused flag; its virtual functions are PreUpdate, Update,
// PostUpdate, ClearData, Finish, RenderDebug and AfterUpdate (names from the scene classes).

namespace
{
	typedef std::list<FeSceneEntry*> SceneList;

	const unsigned int kStrip = 20;

	// the FruitMachineHashes entries in use, named from their FRUIT_MACHINE hash
	// strings; a per player group takes the player index on top
	enum
	{
		kFruit_Player1 = 0,                   // PLAYER1
		kFruit_MultiPlayer = 4,               // MULTIPLAYER
		kFruit_SinglePlayer = 5,              // SINGLEPLAYER
		kFruit_MainGroup = 6,                 // MAINGROUP
		kFruit_Reel1 = 8,                     // REEL_1
		kFruit_WinnerPopup = 23,               // WINNER_POPUP
		kFruit_WinnerText = 24,                // WINNER_TEXT
		kFruit_WinnerPopupText = 26,           // WINNER_POPUP_TEXT
		kFruit_WinnerPopupIcon = 27,           // WINNER_POPUP_ICON
		kFruit_WarningPopup = 48,              // WARNING_POPUP
		kFruit_SpCoinSlot = 53,                // SP_COIN_SLOT
		kFruit_SpCoinCountText = 58,           // SP_COINCOUNT_TEXT
		kFruit_SpButton = 63,                  // SP_BUTTON
		kFruit_LoopPressString = 68,           // LOOP_PRESS_STRING
		kFruit_YouWonText = 78,                // YOU_WON_TEXT
		kFruit_LoopGroup = 83,                 // LOOP_GROUP
		kFruit_LoopGroupP1 = 84,               // LOOP_GROUP_P1
		kFruit_NoCoinsGroup = 88,              // NO_COINS_GROUP
		kFruit_NoCoinsGroupP1 = 89,            // NO_COINS_GROUP_P1
		kFruit_NotActive = 93,                 // NOT_ACTIVE
		kFruit_NotActiveP1 = 94,               // NOT_ACTIVE_P1
		kFruit_YouWonGroup = 98,               // YOU_WON_GROUP
		kFruit_YouWonGroupP1 = 99,             // YOU_WON_GROUP_P1
		kFruit_LoopCoinNumber = 103,            // LOOP_COIN_NUMBER
		kFruit_LoadingIconGroup = 108,          // _LOADING_ICON\ICON_GROUP
		kFruit_LoadingSearchingText = 109,      // _LOADING_ICON\SEARCHING_TEXT
		kFruit_LoadingIconGroupMulti = 110,     // _LOADING_ICON\ICON_GROUP_MULITPLAYER
		kFruit_LoadingSearchingTextMulti = 111, // _LOADING_ICON\SEARCHING_TEXT_MULTI
		kFruit_SpCoinPlaceholderLarge = 112,    // SP_COIN_PLACEHOLDER_LARGE
		kFruit_PointerSingle = 117              // POINTER_SINGLE
	};

	const float kReelRest = 0.96666664f;

	// Not in the original: the mouse cursor drawn where the mouse is at each display frame, not where the last 60 Hz
	// update read it (a SumoToolFrame draw hook: the cursor object's place set from the mouse now, then put back).
	// Only while the update itself places it: the cursor shown, a mouse there and no platform overlay.
	struct FrameCursor
	{
		CObjectEntry* m_pObject;
		CurrentKeyFrameState* m_pState;
		float m_x;
		float m_y;
	};
	FrameCursor g_frameCursor = { 0, 0, 0.0f, 0.0f };

	// Not in the original: a test run's menu presses (SartTestHooks::MenuKeys), one each time the menus have been
	// still (every scene running its update, no transition) for SartTestHooks::AutoMenu updates in a row; listed to
	// SART_MENULOG. Nothing without SART_AUTOMENU.
	struct MenuScript
	{
		const char* m_pNext;
		const char* m_pLoop;
		unsigned int m_button;
		unsigned int m_left;
		unsigned int m_still;
		unsigned int m_pad;  // the press's pad after the master's: 0 the master, 1 the next pad ("2A"), ...
		FILE* m_pLog;
		bool m_started;
	};
	MenuScript g_menuScript = { 0, 0, 0, 0, 0, 0, 0, false };

	}
	extern int (*g_SlKeyboard_Platform_testHeldKey)();
	namespace
	{
	// Not in the original: SART_KEYTAPS (with SART_AUTOMENU), short taps of the keyboard's down and up arrows made
	// at the keyboard's read (SlKeyboard_Platform::ProcessKeys), as a player's are, from 12 s after the menus start:
	// each held 15 to 110 ms, 0.45 to 0.75 s apart; the taps and the presses the menus took from them (one update
	// with the direction in the master's buttons) are listed to SART_MENULOG ("keytaps <taps> <taken>")
	struct KeyTaps
	{
		__int64 m_frequency;
		__int64 m_begin;
		__int64 m_pressStart;
		__int64 m_pressEnd;
		unsigned int m_taps;
		unsigned int m_taken;
		unsigned int m_random;
		int m_key;
	};
	KeyTaps g_keyTaps = { 0, 0, 0, 0, 0, 0, 12345u, -1 };

	__int64 cFrontEndManager_KeyTapNow()
	{
		return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
	}

	int cFrontEndManager_KeyTapKey()
	{
		KeyTaps& taps = g_keyTaps;
		struct { __int64 QuadPart; } now = { cFrontEndManager_KeyTapNow() };
		if (now.QuadPart < taps.m_begin)
		{
			return -1;
		}
		if (taps.m_pressEnd != 0 && now.QuadPart >= taps.m_pressEnd)
		{
			taps.m_pressEnd = 0;
			taps.m_random = taps.m_random * 1103515245u + 12345u;
			const double gap = 0.45 + static_cast<double>((taps.m_random >> 8) & 0xFFFF) / 65536.0 * 0.3;
			taps.m_pressStart = now.QuadPart + static_cast<__int64>(gap * static_cast<double>(taps.m_frequency));
		}
		if (taps.m_pressEnd == 0 && now.QuadPart >= taps.m_pressStart)
		{
			taps.m_random = taps.m_random * 1103515245u + 12345u;
			const double hold = 0.015 + static_cast<double>((taps.m_random >> 8) & 0xFFFF) / 65536.0 * 0.095;
			taps.m_pressEnd = now.QuadPart + static_cast<__int64>(hold * static_cast<double>(taps.m_frequency));
			taps.m_key = (taps.m_taps & 1) != 0 ? kSlKey_Up : kSlKey_Down;
			++taps.m_taps;
		}
		return taps.m_pressEnd != 0 ? taps.m_key : -1;
	}

	void cFrontEndManager_KeyTapsTaken(const cFrontEndManager& manager)
	{
		static int s_on = -1;
		if (s_on < 0)
		{
			s_on = SartTestHooks::AutoMenu() != 0 && SartTestHooks::ReadEnv("SART_KEYTAPS", 0) != 0 ? 1 : 0;
			if (s_on != 0)
			{
				g_keyTaps.m_frequency = 1000000;
				g_keyTaps.m_begin = cFrontEndManager_KeyTapNow() + 12 * g_keyTaps.m_frequency;
				g_keyTaps.m_pressStart = g_keyTaps.m_begin;
				g_SlKeyboard_Platform_testHeldKey = &cFrontEndManager_KeyTapKey;
			}
		}
		if (s_on == 0)
		{
			return;
		}
		unsigned int taken = 0;
		for (unsigned int pad = 0; pad < 4; ++pad)
		{
			taken |= manager.m_controllerState[pad] & (cFrontEndManager::Button_Up | cFrontEndManager::Button_Down);
		}
		if (taken != 0)
		{
			++g_keyTaps.m_taken;
		}
		static unsigned int s_logged = 0;
		if (g_menuScript.m_pLog != 0 && g_keyTaps.m_taps != s_logged && g_keyTaps.m_pressEnd == 0)
		{
			s_logged = g_keyTaps.m_taps;
			fprintf(g_menuScript.m_pLog, "keytaps %u %u\n", g_keyTaps.m_taps, g_keyTaps.m_taken);
			fflush(g_menuScript.m_pLog);
		}
	}

	// the next token's button and count (W: none), false at the end of the script
	bool cFrontEndManager_NextMenuKey(MenuScript& script)
	{
		for (;;)
		{
			const char* p = script.m_pNext;
			while (*p == ' ' || *p == ',')
			{
				++p;
			}
			if (*p == '|')
			{
				script.m_pLoop = p + 1;
				script.m_pNext = p + 1;
				continue;
			}
			if (*p == 0)
			{
				if (script.m_pLoop == 0 || *script.m_pLoop == 0)
				{
					script.m_pNext = p;
					return false;
				}
				script.m_pNext = script.m_pLoop;
				continue;
			}
			// a leading 1 to 4: the player whose pad presses (1, or none, the master)
			unsigned int pad = 0;
			if (*p >= '1' && *p <= '4' && p[1] >= 'A' && p[1] <= 'Z')
			{
				pad = static_cast<unsigned int>(*p - '1');
				++p;
			}
			unsigned int button = 0;
			if (p[0] == 'L' && p[1] == 'S') { button = cFrontEndManager::Button_LeftShoulder; p += 2; }
			else if (p[0] == 'R' && p[1] == 'S') { button = cFrontEndManager::Button_RightShoulder; p += 2; }
			else if (p[0] == 'L' && p[1] == 'T') { button = cFrontEndManager::Button_LeftTrigger; p += 2; }
			else if (p[0] == 'R' && p[1] == 'T') { button = cFrontEndManager::Button_RightTrigger; p += 2; }
			else
			{
				switch (*p)
				{
				case 'U': button = cFrontEndManager::Button_Up; break;
				case 'D': button = cFrontEndManager::Button_Down; break;
				case 'L': button = cFrontEndManager::Button_Left; break;
				case 'R': button = cFrontEndManager::Button_Right; break;
				case 'A': button = cFrontEndManager::Button_Accept; break;
				case 'B': button = cFrontEndManager::Button_Cancel; break;
				case 'X': button = cFrontEndManager::Button_X; break;
				case 'Y': button = cFrontEndManager::Button_Y; break;
				case 'S': button = cFrontEndManager::Button_Start; break;
				default: break;  // W, or anything else: a step without a press
				}
				++p;
			}
			unsigned int count = 0;
			while (*p >= '0' && *p <= '9')
			{
				count = count * 10 + static_cast<unsigned int>(*p - '0');
				++p;
			}
			script.m_pNext = p;
			script.m_button = button;
			script.m_pad = pad;
			script.m_left = count != 0 ? count : 1;
			return true;
		}
	}

	unsigned int cFrontEndManager_MenuPress(cFrontEndManager& manager, bool game)
	{
		const unsigned int gap = SartTestHooks::AutoMenu();
		if (gap == 0)
		{
			return 0;
		}
		MenuScript& script = g_menuScript;
		if (!script.m_started)
		{
			script.m_started = true;
			script.m_pNext = SartTestHooks::MenuKeys();
			const char* const log = getenv("SART_MENULOG");
			script.m_pLog = log != 0 && log[0] != 0 ? fopen(log, "w") : 0;
		}
		// (game: the loading screen's fruit machine and the game states' menus, which are no scenes of the front end's)
		bool still = game || (!manager.m_scenes.empty() && manager.HasTransitionFinished());
		for (std::list<FeSceneEntry*>::const_iterator it = manager.m_scenes.begin(); still && it != manager.m_scenes.end(); ++it)
		{
			if ((*it)->m_pScene->m_paused == 0 && (*it)->m_pScene->m_state != cFrontEndScene::kSceneState_Update)
			{
				still = false;
			}
		}
		script.m_still = still ? script.m_still + 1 : 0;
		// (the gap is in 60 Hz ticks: the menus update at every tick)
		if (script.m_still < gap * SeTickRate::TicksPerBaseTick())
		{
			return 0;
		}
		script.m_still = 0;
		if (script.m_left == 0 && !cFrontEndManager_NextMenuKey(script))
		{
			return 0;
		}
		--script.m_left;
		++SeTickRate::g_testMenuPresses;
		const bool popup = PopUpManager::ms_pSE_RTTI_SINGLETON != 0 && PopUpManager::ms_pSE_RTTI_SINGLETON->IsPopUpDisplayed() != 0;
		if (script.m_pLog != 0)
		{
			// (the CRT's clock is the wall time since the process started)
			fprintf(script.m_pLog, "%.2f 0x%X", static_cast<double>(clock()) / CLOCKS_PER_SEC, script.m_button);
			if (script.m_pad != 0)
			{
				fprintf(script.m_pLog, "@%u", script.m_pad + 1);
			}
			for (std::list<FeSceneEntry*>::const_iterator it = manager.m_scenes.begin(); it != manager.m_scenes.end(); ++it)
			{
				fprintf(script.m_pLog, " %s", (*it)->m_name);
			}
			fprintf(script.m_pLog, popup ? " popup\n" : "\n");
			fflush(script.m_pLog);
		}
		if (popup)
		{
			// a pop-up reads its pad itself (PopUpManager::UpdateGamepad), not the front end's buttons
			SartTestHooks::PopupPress() = script.m_button;
			return 0;
		}
		return script.m_button;
	}

	// the script's press where a game state reads the pads itself, the same at every read of a tick
	void cFrontEndManager_GamePress(cFrontEndManager& manager)
	{
		static unsigned int s_tick = 0;
		static unsigned int s_press = 0;
		if (SartTestHooks::AutoMenu() == 0 || !manager.m_scenes.empty())
		{
			return;
		}
		if (s_tick != SeTickRate::g_simTick)
		{
			s_tick = SeTickRate::g_simTick;
			s_press = cFrontEndManager_MenuPress(manager, true);
		}
		manager.m_controllerState[(manager.m_MasterPlayerDevice + g_menuScript.m_pad) % 4] |= s_press;
	}

	void cFrontEndManager_DrawCursor(bool begin)
	{
		if (!begin)
		{
			if (g_frameCursor.m_pState != 0)
			{
				g_frameCursor.m_pState->m_x = g_frameCursor.m_x;
				g_frameCursor.m_pState->m_y = g_frameCursor.m_y;
				g_frameCursor.m_pObject->UpdateRenderProperties();
				g_frameCursor.m_pState = 0;
			}
			return;
		}
		g_frameCursor.m_pState = 0;
		cFrontEndManager* const manager = cFrontEndManager::ms_pSE_RTTI_SINGLETON;
		if (manager == 0 || manager->m_pMouseCursor == 0 || g_pMouseDevices == 0 || g_pMouseDevices->empty())
		{
			return;
		}
		const cMouseCursor& cursor = *manager->m_pMouseCursor;
		const SlInputDevice* const mouse = (*g_pMouseDevices)[0];
		if (cursor.m_shown == 0 || cursor.m_showPending != 0 || mouse == 0 || mouse->m_present == 0 ||
			SumoPlatform::GetInstance()->m_pPlatform->m_overlayActive != 0)
		{
			return;
		}
		const unsigned int object = cursor.GetCurrentCursor().m_object;
		CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(object);
		CObjectEntry* const entry = ToolSceneManager()->GetSumoObject(object);
		float x = 0.0f;
		float y = 0.0f;
		if (state == 0 || entry == 0 || (ToolSceneManager()->GetOverrideType(object) & 2) == 0 || !SlMouse_Platform_CursorNow(&x, &y))
		{
			return;
		}
		g_frameCursor.m_pObject = entry;
		entry->m_besideArea = true;  // on the whole screen (SiffScreenFit.h)
		g_frameCursor.m_pState = state;
		g_frameCursor.m_x = state->m_x;
		g_frameCursor.m_y = state->m_y;
		x = x / g_MouseRangeX;
		y = y / g_MouseRangeY;
		SiffScreenFit::PointFromScreen(&x, &y);
		state->m_x = x;
		state->m_y = y;
		entry->UpdateRenderProperties();  // its transforms remade from the place, as an animation's frame does
	}
}

SePtr<SeInstanceCameraNode> cFrontEndManager::m_MainCamera;  // 0x00BC7BC8  cFrontEndManager::m_MainCamera
SePtr<SeInstanceCameraNode> cFrontEndManager::m_pDefaultViewportCamera;  // 0x00BC7BD0  cFrontEndManager::m_pDefaultViewportCamera
SlStringT<char> g_IslandsSoundBank("ASN_Frontend_TrackBank.bnk");  // 0x00BC7BD8  IslandsSoundBank
bool cFrontEndManager::m_bGoneThroughFrontEnd;  // 0x00BC7B7C

int g_LastMenuDeviceType;  // 0x00BC7B80  type of the device that last pressed something
// Fruit machine helpers.
// the fruit machine scene's objects, hashed: the player markers, the two layouts and the reel /
// coin objects, indexed [set][object] (the kFruit_ constants; the PC names the first set only)
unsigned int FruitMachineHashes[2][122] =
{
	Hash("FRUIT_MACHINE\\PLAYER1"),
	Hash("FRUIT_MACHINE\\PLAYER2"),
	Hash("FRUIT_MACHINE\\PLAYER3"),
	Hash("FRUIT_MACHINE\\PLAYER4"),
	Hash("FRUIT_MACHINE\\MULTIPLAYER"),
	Hash("FRUIT_MACHINE\\SINGLEPLAYER"),
	Hash("FRUIT_MACHINE\\MAINGROUP"),
	Hash("FRUIT_MACHINE\\PLAYERLIST"),
	Hash("FRUIT_MACHINE\\REEL_1"),
	Hash("FRUIT_MACHINE\\REEL_2"),
	Hash("FRUIT_MACHINE\\REEL_3"),
	Hash("FRUIT_MACHINE\\P1_REEL_1"),
	Hash("FRUIT_MACHINE\\P1_REEL_2"),
	Hash("FRUIT_MACHINE\\P1_REEL_3"),
	Hash("FRUIT_MACHINE\\P2_REEL_1"),
	Hash("FRUIT_MACHINE\\P2_REEL_2"),
	Hash("FRUIT_MACHINE\\P2_REEL_3"),
	Hash("FRUIT_MACHINE\\P3_REEL_1"),
	Hash("FRUIT_MACHINE\\P3_REEL_2"),
	Hash("FRUIT_MACHINE\\P3_REEL_3"),
	Hash("FRUIT_MACHINE\\P4_REEL_1"),
	Hash("FRUIT_MACHINE\\P4_REEL_2"),
	Hash("FRUIT_MACHINE\\P4_REEL_3"),
	Hash("FRUIT_MACHINE\\WINNER_POPUP"),
	Hash("FRUIT_MACHINE\\WINNER_TEXT"),
	Hash("FRUIT_MACHINE\\WINNER_PANEL"),
	Hash("FRUIT_MACHINE\\WINNER_POPUP_TEXT"),
	Hash("FRUIT_MACHINE\\WINNER_POPUP_ICON"),
	Hash("FRUIT_MACHINE\\WINNER_POPUP_P1"),
	Hash("FRUIT_MACHINE\\WINNER_TEXT_P1"),
	Hash("FRUIT_MACHINE\\WINNER_PANEL_P1"),
	Hash("FRUIT_MACHINE\\WINNER_POPUP_TEXT1_P1"),
	Hash("FRUIT_MACHINE\\WINNER_POPUP_ICON1_P1"),
	Hash("FRUIT_MACHINE\\WINNER_POPUP_P2"),
	Hash("FRUIT_MACHINE\\WINNER_TEXT_P2"),
	Hash("FRUIT_MACHINE\\WINNER_PANEL_P2"),
	Hash("FRUIT_MACHINE\\WINNER_POPUP_TEXT1_P2"),
	Hash("FRUIT_MACHINE\\WINNER_POPUP_ICON1_P2"),
	Hash("FRUIT_MACHINE\\WINNER_POPUP_P3"),
	Hash("FRUIT_MACHINE\\WINNER_TEXT_P3"),
	Hash("FRUIT_MACHINE\\WINNER_PANEL_P3"),
	Hash("FRUIT_MACHINE\\WINNER_POPUP_TEXT1_P3"),
	Hash("FRUIT_MACHINE\\WINNER_POPUP_ICON1_P3"),
	Hash("FRUIT_MACHINE\\WINNER_POPUP_P4"),
	Hash("FRUIT_MACHINE\\WINNER_TEXT_P4"),
	Hash("FRUIT_MACHINE\\WINNER_PANEL_P4"),
	Hash("FRUIT_MACHINE\\WINNER_POPUP_TEXT1_P4"),
	Hash("FRUIT_MACHINE\\WINNER_POPUP_ICON1_P4"),
	Hash("FRUIT_MACHINE\\WARNING_POPUP"),
	Hash("FRUIT_MACHINE\\WARNING_POPUP_P1"),
	Hash("FRUIT_MACHINE\\WARNING_POPUP_P2"),
	Hash("FRUIT_MACHINE\\WARNING_POPUP_P3"),
	Hash("FRUIT_MACHINE\\WARNING_POPUP_P4"),
	Hash("FRUIT_MACHINE\\SP_COIN_SLOT"),
	Hash("FRUIT_MACHINE\\P1_COIN_SLOT"),
	Hash("FRUIT_MACHINE\\P2_COIN_SLOT"),
	Hash("FRUIT_MACHINE\\P3_COIN_SLOT"),
	Hash("FRUIT_MACHINE\\P4_COIN_SLOT"),
	Hash("FRUIT_MACHINE\\SP_COINCOUNT_TEXT"),
	Hash("FRUIT_MACHINE\\P1_COINCOUNT_TEXT"),
	Hash("FRUIT_MACHINE\\P2_COINCOUNT_TEXT"),
	Hash("FRUIT_MACHINE\\P3_COINCOUNT_TEXT"),
	Hash("FRUIT_MACHINE\\P4_COINCOUNT_TEXT"),
	Hash("FRUIT_MACHINE\\SP_BUTTON"),
	Hash("FRUIT_MACHINE\\P1_BUTTON"),
	Hash("FRUIT_MACHINE\\P2_BUTTON"),
	Hash("FRUIT_MACHINE\\P3_BUTTON"),
	Hash("FRUIT_MACHINE\\P4_BUTTON"),
	Hash("FRUIT_MACHINE\\LOOP_PRESS_STRING"),
	Hash("FRUIT_MACHINE\\LOOP_PRESS_STRING_P1"),
	Hash("FRUIT_MACHINE\\LOOP_PRESS_STRING_P2"),
	Hash("FRUIT_MACHINE\\LOOP_PRESS_STRING_P3"),
	Hash("FRUIT_MACHINE\\LOOP_PRESS_STRING_P4"),
	Hash("FRUIT_MACHINE\\WIN_GROUP_SP"),
	Hash("FRUIT_MACHINE\\WIN_GROUP1"),
	Hash("FRUIT_MACHINE\\WIN_GROUP2"),
	Hash("FRUIT_MACHINE\\WIN_GROUP3"),
	Hash("FRUIT_MACHINE\\WIN_GROUP4"),
	Hash("FRUIT_MACHINE\\YOU_WON_TEXT"),
	Hash("FRUIT_MACHINE\\WINNER_MP_TEXT_P1"),
	Hash("FRUIT_MACHINE\\WINNER_MP_TEXT_P2"),
	Hash("FRUIT_MACHINE\\WINNER_MP_TEXT_P3"),
	Hash("FRUIT_MACHINE\\WINNER_MP_TEXT_P4"),
	Hash("FRUIT_MACHINE\\LOOP_GROUP"),
	Hash("FRUIT_MACHINE\\LOOP_GROUP_P1"),
	Hash("FRUIT_MACHINE\\LOOP_GROUP_P2"),
	Hash("FRUIT_MACHINE\\LOOP_GROUP_P3"),
	Hash("FRUIT_MACHINE\\LOOP_GROUP_P4"),
	Hash("FRUIT_MACHINE\\NO_COINS_GROUP"),
	Hash("FRUIT_MACHINE\\NO_COINS_GROUP_P1"),
	Hash("FRUIT_MACHINE\\NO_COINS_GROUP_P2"),
	Hash("FRUIT_MACHINE\\NO_COINS_GROUP_P3"),
	Hash("FRUIT_MACHINE\\NO_COINS_GROUP_P4"),
	Hash("FRUIT_MACHINE\\NOT_ACTIVE"),
	Hash("FRUIT_MACHINE\\NOT_ACTIVE_P1"),
	Hash("FRUIT_MACHINE\\NOT_ACTIVE_P2"),
	Hash("FRUIT_MACHINE\\NOT_ACTIVE_P3"),
	Hash("FRUIT_MACHINE\\NOT_ACTIVE_P4"),
	Hash("FRUIT_MACHINE\\YOU_WON_GROUP"),
	Hash("FRUIT_MACHINE\\YOU_WON_GROUP_P1"),
	Hash("FRUIT_MACHINE\\YOU_WON_GROUP_P2"),
	Hash("FRUIT_MACHINE\\YOU_WON_GROUP_P3"),
	Hash("FRUIT_MACHINE\\YOU_WON_GROUP_P4"),
	Hash("FRUIT_MACHINE\\LOOP_COIN_NUMBER"),
	Hash("FRUIT_MACHINE\\LOOP_COIN_NUMBER_P1"),
	Hash("FRUIT_MACHINE\\LOOP_COIN_NUMBER_P2"),
	Hash("FRUIT_MACHINE\\LOOP_COIN_NUMBER_P3"),
	Hash("FRUIT_MACHINE\\LOOP_COIN_NUMBER_P4"),
	Hash("FRUIT_MACHINE_LOADING_ICON\\ICON_GROUP"),
	Hash("FRUIT_MACHINE_LOADING_ICON\\SEARCHING_TEXT"),
	Hash("FRUIT_MACHINE_LOADING_ICON\\ICON_GROUP_MULITPLAYER"),
	Hash("FRUIT_MACHINE_LOADING_ICON\\SEARCHING_TEXT_MULTI"),
	Hash("FRUIT_MACHINE\\SP_COIN_PLACEHOLDER_LARGE"),
	Hash("FRUIT_MACHINE\\P1_COIN_PLACEHOLDER_LARGE"),
	Hash("FRUIT_MACHINE\\P2_COIN_PLACEHOLDER_LARGE"),
	Hash("FRUIT_MACHINE\\P3_COIN_PLACEHOLDER_LARGE"),
	Hash("FRUIT_MACHINE\\P4_COIN_PLACEHOLDER_LARGE"),
	Hash("FRUIT_MACHINE\\POINTER_SINGLE"),
	Hash("FRUIT_MACHINE\\POINTER_P1"),
	Hash("FRUIT_MACHINE\\POINTER_P2"),
	Hash("FRUIT_MACHINE\\POINTER_P3"),
	Hash("FRUIT_MACHINE\\POINTER_P4")
};  // 0x00BC7C60

extern const char* g_FrontEndAttractCharacters[33] = {
	"aiai", "alexkidd", "amigo", "amy",
	"avatar", "bdjoe", "beat", "danicapatrick",
	"eggman", "footballmanager", "gilius", "gum",
	"joemusashi", "knuckles", "meemee", "metalsonic",
	"mii", "nights", "pudding", "reala",
	"segabot", "shadow", "shogun", "sonic",
	"tails", "teamfortress", "ulala", "vyse",
	"wreckitralph", "winter", "summer", "dragon",
	"yogscast"
};  // 0x00B65EB0

int g_cFrontEndManager_TerminateStep;  // 0x00BC7B84

int cFrontEndManager::m_bIsCheatOn;  // 0x00BC7B78

cFrontEndManager* cFrontEndManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A410
int cFrontEndManager::m_bIsAssetViewer;  // 0x00BC7B74
int cFrontEndManager::m_bIsDemo;  // 0x00BC7B70
unsigned int cFrontEndManager::m_MasterPlayerDevice;  // 0x00BC7B68

// nothing of its own to drop (the menu interfaces' destructors)
cFruitMachineCallback::~cFruitMachineCallback()
{
}

void cFrontEndManager::StartTransition()
{
	if (!ToolSceneManager()->IsSceneCreated(Hash("TRANSITION")))
	{
		ToolSceneManager()->CreateScene(Hash("TRANSITION"), true, 0);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("TRANSITION\\ANIM_GROUP"), Hash("START"), Hash("START"), Hash("END"), PLAYBACK_LINEAR, -1, true);
	}
	m_inTransition = 1;
	ToolSceneManager()->PlayObjectAnimByHash(Hash("TRANSITION\\WIPE3D"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, false);
}

bool cFrontEndManager::HasTransitionFinished()
{
	return ToolSceneManager()->IsObjectAnimFinished(Hash("TRANSITION\\WIPE3D")) != 0;
}

void cFrontEndManager::FinishTransition()
{
	m_inTransition = 0;
	ToolSceneManager()->PlayObjectAnimByHash(Hash("TRANSITION\\WIPE3D"), Hash("ON"), Hash("OFF"), PLAYBACK_LINEAR, false);
}

void cFrontEndManager::KillTransitionScene()
{
	m_inTransition = 0;
	ToolSceneManager()->KillScene(Hash("TRANSITION"));
}

// OnTerminate's steps (one a frame, the ones between count on). Guessed: the names.
enum
{
	kTerminate_Stop = 0,
	kTerminate_DrainFiles = 3,
	kTerminate_Close = 50,
	kTerminate_Done = 51
};

// Shutting down over several frames: everything is stopped, the file jobs drain, the sound gets
// its last frames (steps 1 to 0x31 update it), then the sound and file systems close.
int cFrontEndManager::OnTerminate()
{
	if (static_cast<unsigned int>(g_cFrontEndManager_TerminateStep - 1) <= 48)
	{
		SlAudio_Wwise::Update();
	}
	switch (g_cFrontEndManager_TerminateStep)
	{
	case kTerminate_Stop:
		MoviePlayer2::Shutdown();
		SumoNet::g_NetManager.ClearSession();
		SumoPlatform::GetInstance()->Shutdown();
		SlAudio_Wwise::StopAll(0xFFFFFFFF);
		++g_cFrontEndManager_TerminateStep;
		return 0;
	case kTerminate_DrainFiles:
		if (SlFile::GetJobsToProcess() == 0)
		{
			++g_cFrontEndManager_TerminateStep;
			return 0;
		}
		return 0;
	case kTerminate_Close:
		SlAudio_Wwise::Shutdown();
		SlFile::Shutdown();
		++g_cFrontEndManager_TerminateStep;
		return 1;
	case kTerminate_Done:
		return 1;
	default:
		++g_cFrontEndManager_TerminateStep;
		return 0;
	}
}

void cFrontEndManager::RemoveListener()
{
	SoftResetManager::ms_pSE_RTTI_SINGLETON->ClearSoftResetCallbackFunc();
	SoftResetManager::ms_pSE_RTTI_SINGLETON->RemoveListener(this);
}

void cFrontEndManager::SetInFrontEnd(bool inFrontEnd)
{
	m_inFrontEnd = inFrontEnd;
	if (inFrontEnd == true)
	{
		c3dManager* const islands = m_p3dManager;
		if (islands != 0)
		{
			islands->ResetAudio();
		}
	}
}

unsigned char cFrontEndManager::IsInFrontEnd()
{
	return m_inFrontEnd;
}

void cFrontEndManager::AddButtonPress(unsigned int pad, unsigned int buttons)
{
	m_controllerState[pad] |= buttons;
}

unsigned int cFrontEndManager::GetControllerState(unsigned int pad)
{
	return m_controllerState[pad];
}

void cFrontEndManager::StartLoadingFESoundBank()
{
	g_pResourceManager->LoadResource(g_IslandsSoundBank, eResourceType_SoundBank, false);
}

int cFrontEndManager::IsLoadingFESoundBank()
{
	return g_pResourceManager->IsLoading(g_IslandsSoundBank);
}

void cFrontEndManager::UnloadFESoundBank()
{
	g_pResourceManager->UnloadResource(g_IslandsSoundBank);
}

// copies a goal description into the goal text buffer (and returns it), replacing "{n}" with the number (or
// with text when useText is set) and "{p}" with the place name for 1..9 (FINISH_1ST ...)
char* cFrontEndManager::GoalParse(char* description, bool useText, unsigned int number, char* text)
{
	if (description == 0)
	{
		return 0;
	}
	char place[20];
	char value[20];
	const unsigned int length = static_cast<unsigned int>(strlen(description));
	unsigned int out = 0;
	// the goal text buffer is read again at each use (after each sprintf_s)
	for (unsigned int i = 0; i < length; ++i)
	{
		if (i < length - 2 && description[i] == '{')
		{
			if (description[i + 1] == 'n' && description[i + 2] == '}')
			{
				if (useText)
				{
					sprintf_s(value, sizeof(value), "%s", text);
				}
				else
				{
					sprintf_s(value, sizeof(value), "%d", number);
				}
				sprintf_s(m_pGoalText->m_pBuffer + out, 100 - out, "%s", value);
				out += static_cast<unsigned int>(strlen(value));
				i += 2;
				continue;
			}
			if (description[i + 1] == 'p' && description[i + 2] == '}')
			{
				switch (number)
				{
				case 1:
					sprintf_s(place, sizeof(place), "%s", ToolSceneManager()->GetTextString(Hash("GOAL_TEXT"), Hash("FINISH_1ST")));
					break;
				case 2:
					sprintf_s(place, sizeof(place), "%s", ToolSceneManager()->GetTextString(Hash("GOAL_TEXT"), Hash("FINISH_2ND")));
					break;
				case 3:
					sprintf_s(place, sizeof(place), "%s", ToolSceneManager()->GetTextString(Hash("GOAL_TEXT"), Hash("FINISH_3RD")));
					break;
				case 4:
					sprintf_s(place, sizeof(place), "%s", ToolSceneManager()->GetTextString(Hash("GOAL_TEXT"), Hash("FINISH_4TH")));
					break;
				case 5:
					sprintf_s(place, sizeof(place), "%s", ToolSceneManager()->GetTextString(Hash("GOAL_TEXT"), Hash("FINISH_5TH")));
					break;
				case 6:
					sprintf_s(place, sizeof(place), "%s", ToolSceneManager()->GetTextString(Hash("GOAL_TEXT"), Hash("FINISH_6TH")));
					break;
				case 7:
					sprintf_s(place, sizeof(place), "%s", ToolSceneManager()->GetTextString(Hash("GOAL_TEXT"), Hash("FINISH_7TH")));
					break;
				case 8:
					sprintf_s(place, sizeof(place), "%s", ToolSceneManager()->GetTextString(Hash("GOAL_TEXT"), Hash("FINISH_8TH")));
					break;
				case 9:
					sprintf_s(place, sizeof(place), "%s", ToolSceneManager()->GetTextString(Hash("GOAL_TEXT"), Hash("FINISH_9TH")));
					break;
				default:
					// (for other numbers the place buffer is used as it is)
					break;
				}
				sprintf_s(m_pGoalText->m_pBuffer + out, 100 - out, "%s", place);
				out += static_cast<unsigned int>(strlen(place));
				i += 2;
				continue;
			}
		}
		m_pGoalText->m_pBuffer[out] = description[i];
		++out;
	}
	m_pGoalText->m_pBuffer[out] = '\0';
	return m_pGoalText->m_pBuffer;
}

// the tuning spreadsheet chosen in the debug menu, 0 when none ("NULL") or tuning is off
const char* cFrontEndManager::GetTuningSheet()
{
	if (!m_bGoneThroughFrontEnd)
	{
		return 0;
	}
	const char* const sheet = m_tuningSheet;
	if (strcmp(sheet, "NULL") == 0)
	{
		return 0;
	}
	return sheet;
}

void cFrontEndManager::SetTuningSheet(const char* sheet)
{
	if (sheet != 0 && strcmp(sheet, "") != 0)
	{
		sprintf_s(m_tuningSheet, sizeof(m_tuningSheet), "%s", sheet);
		return;
	}
	sprintf_s(m_tuningSheet, sizeof(m_tuningSheet), "NULL");
}

// Continue: in the lobby, VoteOver: voting finished (mode Voting), InGame: the game is running and
// this machine is in it
int cFrontEndManager::HandleNetworkUpdate(int mode)
{
	if (Network_IsGameStarted() && Network_AmIInGame() && !Network_IsReturningToLobby() && !Network_IsMyGameEnded())
	{
		return kNetFlow_InGame;
	}
	if (mode == kNetMode_Voting && !Network_IsVoting())
	{
		return kNetFlow_VoteOver;
	}
	if (!Network_HasCountdownStarted() && Network_GetNumPlayingPeers() >= 2 && Network_AmIHost() && Network_IsLobbyReady() &&
		!Network_IsVoting() && mode == kNetMode_Lobby)
	{
		if (SeApp::ms_pSingleton->FindCommandLineArg("netmanualstart") == 0 &&
			ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_Online)
		{
			Network_StartGameCountDown(45);
		}
	}
	if (Network_HasCountdownStarted() && Network_GetNumPlayingPeers() >= 2)
	{
		m_countdownLength = Network_IsVoting() ? 10 : 45;
	}
	if (Network_HasCountdownStarted() && Network_GetNumPlayingPeers() < 2 && Network_AmIHost())
	{
		Network_StopCountdown();
	}
	return kNetFlow_Continue;
}

// time in seconds as "m:ss.hh" (or "m:ss.ttt" with millis)
void cFrontEndManager::GetTimeStringFromFloat(float time, char* text, unsigned int millis)
{
	// every conversion truncates
	const unsigned int minutes = static_cast<unsigned int>(time / 60.0f);
	const unsigned int seconds = static_cast<unsigned int>(time - static_cast<float>(minutes * 60));
	if (millis != 0)
	{
		const float fraction = time - static_cast<float>(static_cast<unsigned int>(time));
		sprintf_s(text, 20, "%d:%02d.%03d", minutes, seconds, static_cast<unsigned int>(fraction * 1000.0));
	}
	else
	{
		const float fraction = time - static_cast<float>(static_cast<unsigned int>(time));
		sprintf_s(text, 20, "%d:%02d.%02d", minutes, seconds, static_cast<unsigned int>(fraction * 100.0));
	}
}

int cFrontEndManager::GetFruitMachineWinItemHash(unsigned int member)
{
	unsigned int pad = PartyManager::IsInitialised() ? PartyManager::GetPadIndexByCount(member) : 0;
	const unsigned int count = PartyManager::IsInitialised() ? PartyManager::CountMemberNum() : 0;
	if (pad > count)
	{
		pad = 0;
	}
	if (m_fruitWinState[pad] == ::User::kFruitMachine_Gift)
	{
		return static_cast<int>(m_pFruitWinItem[pad]->m_nameHash);
	}
	const FruitMachineChallengeInfo* const gift = m_pFruitWinGift[pad];
	if (gift != 0 && m_fruitWinState[pad] == ::User::kFruitMachine_Challenge)
	{
		return static_cast<int>(gift->m_nameHash);
	}
	return 0;
}

// texture 0 hides the backdrop; texture set 0 uses the one-argument texture change
void cFrontEndManager::SetupFruitMachineBackground(unsigned int texture, unsigned int textureSet, unsigned int gradient)
{
	if (texture == 0)
	{
		ToolSceneManager()->HideObject(Hash("FRUIT_MACHINE\\BKG"), true);
		ToolSceneManager()->HideObject(Hash("FRUIT_MACHINE_DRC\\BKG"), true);
	}
	else if (textureSet == 0)
	{
		ToolSceneManager()->ShowObject(Hash("FRUIT_MACHINE\\BKG"), true);
		ToolSceneManager()->ShowObject(Hash("FRUIT_MACHINE_DRC\\BKG"), true);
		ToolSceneManager()->SetNewTexture(Hash("FRUIT_MACHINE\\BKG"), texture);
		ToolSceneManager()->SetNewTexture(Hash("FRUIT_MACHINE_DRC\\BKG"), texture);
	}
	else
	{
		ToolSceneManager()->ShowObject(Hash("FRUIT_MACHINE\\BKG"), true);
		ToolSceneManager()->ShowObject(Hash("FRUIT_MACHINE_DRC\\BKG"), true);
		ToolSceneManager()->SetNewTexture(Hash("FRUIT_MACHINE\\BKG"), texture, textureSet);
		ToolSceneManager()->SetNewTexture(Hash("FRUIT_MACHINE_DRC\\BKG"), texture, textureSet);
	}
	if (gradient == 0)
	{
		ToolSceneManager()->HideObject(Hash("FRUIT_MACHINE\\GRAD_BKG"), true);
		ToolSceneManager()->HideObject(Hash("FRUIT_MACHINE_DRC\\GRAD_BKG"), true);
	}
}

// starts the reels of one pad's machine (the third reel only on three-reel machines)
void cFrontEndManager::SpinReels(unsigned int pad)
{
	unsigned char& flags = m_fruitPadFlags[pad];
	if ((flags & 1) != 0)
	{
		flags |= 8;
	}
	if (m_fruitReelChoice[pad].m_player != -1)
	{
		char end[64];
		char start[64];
		sprintf_s(start, sizeof(start), "P%d_REEL1_ON_START", m_fruitReelChoice[pad].m_player);
		sprintf_s(end, sizeof(end), "P%d_REEL1_OFF_END", m_fruitReelChoice[pad].m_player);
		ToolSceneManager()->PlayObjectAnimByHash(FruitMachineHashes[0][kFruit_Reel1 + (m_fruitReelChoice[pad].m_player * 3 + 0)], Hash(start), Hash(end), PLAYBACK_LINEAR, true);
		sprintf_s(start, sizeof(start), "P%d_REEL2_ON_START", m_fruitReelChoice[pad].m_player);
		sprintf_s(end, sizeof(end), "P%d_REEL2_OFF_END", m_fruitReelChoice[pad].m_player);
		ToolSceneManager()->PlayObjectAnimByHash(FruitMachineHashes[0][kFruit_Reel1 + (m_fruitReelChoice[pad].m_player * 3 + 1)], Hash(start), Hash(end), PLAYBACK_LINEAR, true);
		if ((m_fruitPadFlags[pad] & 1) == 0)
		{
			sprintf_s(start, sizeof(start), "P%d_REEL3_ON_START", m_fruitReelChoice[pad].m_player);
			sprintf_s(end, sizeof(end), "P%d_REEL3_OFF_END", m_fruitReelChoice[pad].m_player);
			ToolSceneManager()->PlayObjectAnimByHash(FruitMachineHashes[0][kFruit_Reel1 + (m_fruitReelChoice[pad].m_player * 3 + 2)],
				Hash(start), Hash(end), PLAYBACK_LINEAR, true);
		}
	}
	else
	{
		ToolSceneManager()->PlayObjectAnimByHash(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_Reel1 + 0],
			Hash("SP1_REEL1_ON_START"), Hash("SP1_REEL1_ON_END"), PLAYBACK_LINEAR, true);
		ToolSceneManager()->PlayObjectAnimByHash(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_Reel1 + 1],
			Hash("SP1_REEL2_ON_START"), Hash("SP1_REEL2_ON_END"), PLAYBACK_LINEAR, true);
		if ((m_fruitPadFlags[pad] & 1) == 0)
		{
			ToolSceneManager()->PlayObjectAnimByHash(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_Reel1 + 2],
				Hash("SP1_REEL3_ON_START"), Hash("SP1_REEL3_ON_END"), PLAYBACK_LINEAR, true);
		}
	}
}

void cFrontEndManager::ReplaceTipText(unsigned char* tag, unsigned char* text)
{
	m_pButtonBar->ReplaceText(tag, text, 0xFF, 0, 0, true);
}

unsigned char cFrontEndManager::HasSelectedRandomCharacterByPadIndex(unsigned int pad)
{
	return m_randomCharacter[pad];
}

// music: 0 = off, 1..10 = the front-end music states; while a jingle plays the request waits
void cFrontEndManager::PlayFEMusic(cFrontEndManager::FE_Music music, OutputRouting routing)
{
	if (m_jingle != 0)
	{
		m_musicAfterJingle = music;
		return;
	}
	if (SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->m_enabled == 0 || music == m_music)
	{
		return;
	}
	if (music == FE_Music_None)
	{
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Stop_00_FE", 0, routing);
	}
	if (m_music == FE_Music_None)
	{
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Play_00_FE", 0, routing);
	}
	int state = -1;
	switch (music)
	{
	case FE_Music_Pause: state = AudioState_Pause; break;
	case FE_Music_Loading: state = AudioState_Loading; break;
	case FE_Music_Results: state = AudioState_Results; break;
	case FE_Music_MainMenu: state = AudioState_MainMenu; break;
	case FE_Music_GP_Battle_Online: state = AudioState_GP_Battle_Online; break;
	case FE_Music_Options: state = AudioState_Options; break;
	case FE_Music_TitleScreen: state = AudioState_TitleScreen; break;
	case FE_Music_WorldTour: state = AudioState_WorldTour; break;
	case FE_Music_Credits: state = AudioState_Credits; break;
	case FE_Music_FruitMachine: state = AudioState_FruitMachine; break;
	}
	if (state >= 0)
	{
		const unsigned int value = AudioGameSyncs::GetGameState(state);
		SlAudio_Wwise::SetState(AudioGameSyncs::GetGameState(AudioState_FE_Music), value);
	}
	m_music = music;
}

void cFrontEndManager::PlayJingle(unsigned int sound, OutputRouting routing)
{
	if (m_jingle != 0)
	{
		return;
	}
	m_musicAfterJingle = m_music;
	PlayFEMusic(FE_Music_None, routing);
	m_jingle = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound(sound, 0, routing);
}

void cFrontEndManager::UpdateJingleCheck()
{
	const unsigned int jingle = static_cast<unsigned int>(m_jingle);
	if (jingle != 0 && !SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Is2DSoundPlaying(jingle, 0))
	{
		m_jingle = 0;
		PlayFEMusic(m_musicAfterJingle, OutputRouting_Main);
		m_musicAfterJingle = FE_Music_None;
	}
}

// in the race the "VOICE" scene is (re)created in the world's viewport (network games only)
void cFrontEndManager::CreateVoiceScene()
{
	if (RaceHandler::m_pWorld == 0)
	{
		return;
	}
	const unsigned int viewport = RaceHandler::m_pWorld->m_pCameraManager->m_renderList;
	if (ToolSceneManager()->IsSceneCreated(Hash("VOICE")))
	{
		ToolSceneManager()->KillScene(Hash("VOICE"));
	}
	if (Network_IsNetworkGame())
	{
		ToolSceneManager()->CreateScene(Hash("VOICE"), true, viewport);
	}
}

// kills the "VOICE" scene when it exists
void cFrontEndManager::KillVoiceScene()
{
	if (ToolSceneManager()->IsSceneCreated(Hash("VOICE")))
	{
		ToolSceneManager()->KillScene(Hash("VOICE"));
	}
}

// The fruit machine (award) tuning, the XP cap and the matchmaking trigger. Every group is
// only read when the one before it exists.
void stFrontEndExposedGlobals::SerialiseStatics(SlXMLAttribute* parent, unsigned int flags)
{
	if (parent == 0)
	{
		return;
	}
	SlXMLAttribute* const machine = SlXML::AccessAttribute(parent, "FruitMachine", flags, 1);
	if (machine == 0)
	{
		return;
	}
	SlXML::AccessGap(machine, "Misc", flags);
	SlXML::AccessU32(machine, "WTCooldownEvents", &m_wTCooldownEvents, flags, 0, 10);
	SlXML::AccessU32(machine, "TokenCost", &m_tokenCost, flags, 0, 10);
	SlXML::AccessU32(machine, "MaxCoinsEarnedPerRace", &m_maxCoinsEarnedPerRace, flags, 0, 100);
	SlXML::AccessU32(machine, "MaxCoins", &m_maxCoins, flags, 0, 1000);
	SlXMLAttribute* const animations = SlXML::AccessAttribute(machine, "Animations", flags, 1);
	if (animations == 0)
	{
		return;
	}
	SlXML::AccessGap(animations, "Misc", flags);
	SlXML::AccessF32(animations, "PercentChanceOfTensionOnWin", &m_percentChanceOfTensionOnWin, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(animations, "PercentChanceOfTensionOnLose", &m_percentChanceOfTensionOnLose, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(animations, "PostAnimationDelay", &m_postAnimationDelay, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessGap(animations, "GeneralAnimationSettings", flags);
	SlXML::AccessF32(animations, "StartSpeeed", &m_postAnimationDelay, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(animations, "FallOffOnWin", &m_fallOffOnWin, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(animations, "FallOffOnLose", &m_fallOffOnLose, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(animations, "MinFallOff", &m_minFallOff, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessGap(animations, "Bounce", flags);
	SlXML::AccessF32(animations, "ShakeAmount", &m_shakeAmount, flags, 0.0f, 0.1f, 0.0001f);
	SlXML::AccessF32(animations, "Speed", &m_speed, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(animations, "SpeedLossPercentPerBounce", &m_speedLossPercentPerBounce, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessU32(animations, "AmountOfBounces", &m_amountOfBounces, flags, 1, 10);
	SlXML::AccessGap(animations, "Jump", flags);
	SlXML::AccessBool(animations, "EnableJump", &m_enableJump, flags);
	SlXML::AccessF32(animations, "TimeToWaitBeforeJump", &m_timeToWaitBeforeJump, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessF32(animations, "PercentOfAnimationToJumpFromWin", &m_percentOfAnimationToJumpFromWin, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(animations, "SpeedOfJumpOnWin", &m_speedOfJumpOnWin, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(animations, "PercentOfAnimationToJumpToOnLose", &m_percentOfAnimationToJumpToOnLose, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(animations, "SpeedOfJumpOnLose", &m_speedOfJumpOnLose, flags, 0.0f, 1.0f, 0.01f);
	SlXMLAttribute* const awards = SlXML::AccessAttribute(machine, "AwardChances", flags, 1);
	if (awards == 0)
	{
		return;
	}
	SlXML::AccessGap(awards, "Rating", flags);
	SlXML::AccessF32(awards, "InitialRating", &m_initialRating, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(awards, "MaxVariancePerGame", &m_maxVariancePerGame, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(awards, "MinMaxVariancePerGame", &m_minMaxVariancePerGame, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessU32(awards, "VarianceFalloffGames", &m_varianceFalloffGames, flags, 0, 100);
	SlXML::AccessF32(awards, "MinRatingForExpertChallenges", &m_minRatingForExpertChallenges, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(awards, "MinRatingForHardChallenges", &m_minRatingForHardChallenges, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(awards, "MinRatingForMediumChallenges", &m_minRatingForMediumChallenges, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(awards, "LatestGameWeighting", &m_latestGameWeighting, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessGap(awards, "Percentages", flags);
	SlXML::AccessF32(awards, "Chance0Percentage", &m_chance0Percentage, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(awards, "Chance1Percentage", &m_chance1Percentage, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(awards, "Chance2Percentage", &m_chance2Percentage, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(awards, "Chance3Percentage", &m_chance3Percentage, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(awards, "MinChanceOfGift", &m_minChanceOfGift, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(awards, "MaxChanceOfGift", &m_maxChanceOfGift, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(awards, "MinChanceOfChallenge", &m_minChanceOfChallenge, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(awards, "MaxChanceOfChallenge", &m_maxChanceOfChallenge, flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessGap(awards, "AfterSomethingHasBeenGiven", flags);
	SlXML::AccessF32(awards, "ChanceModifierAfterSomething", &m_chanceModifierAfterSomething, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(awards, "ChanceModifierChangePerGame", &m_chanceModifierChangePerGame, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(awards, "MaxChanceModifier", &m_maxChanceModifier, flags, 0.0f, 10.0f, 0.01f);
	SlXMLAttribute* const gifts = SlXML::AccessAttribute(awards, "Gifts", flags, 1);
	if (gifts == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < GameDatabase::m_uNumFruitMachineAwards; ++i)
	{
		SlXMLAttribute* const gift = SlXML::AccessAttribute(gifts, GameDatabase::m_pFruitMachineAwardsInfo[i].m_pName, flags, 1);
		if (gift == 0)
		{
			return;
		}
		SlXML::AccessGap(gift, "Misc", flags);
		SlXML::AccessU32(gift, "Chance", &m_fruitMachineAwardTier[i], flags, 0, 3);
	}
	SlXMLAttribute* const challenges = SlXML::AccessAttribute(awards, "Challenges", flags, 1);
	if (challenges == 0)
	{
		return;
	}
	SlXMLAttribute* group = SlXML::AccessAttribute(challenges, "Easy", flags, 1);
	if (group == 0)
	{
		return;
	}
	SlXML::AccessF32(group, "ChanceOfLevel0Gift", &m_challengeGiftChances[0][0], flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(group, "ChanceOfLevel1Gift", &m_challengeGiftChances[0][1], flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(group, "ChanceOfLevel2Gift", &m_challengeGiftChances[0][2], flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(group, "ChanceOfLevel3Gift", &m_challengeGiftChances[0][3], flags, 0.0f, 100.0f, 0.1f);
	group = SlXML::AccessAttribute(challenges, "Medium", flags, 1);
	if (group == 0)
	{
		return;
	}
	SlXML::AccessF32(group, "ChanceOfLevel0Gift", &m_challengeGiftChances[1][0], flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(group, "ChanceOfLevel1Gift", &m_challengeGiftChances[1][1], flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(group, "ChanceOfLevel2Gift", &m_challengeGiftChances[1][2], flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(group, "ChanceOfLevel3Gift", &m_challengeGiftChances[1][3], flags, 0.0f, 100.0f, 0.1f);
	group = SlXML::AccessAttribute(challenges, "Hard", flags, 1);
	if (group == 0)
	{
		return;
	}
	SlXML::AccessF32(group, "ChanceOfLevel0Gift", &m_challengeGiftChances[2][0], flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(group, "ChanceOfLevel1Gift", &m_challengeGiftChances[2][1], flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(group, "ChanceOfLevel2Gift", &m_challengeGiftChances[2][2], flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(group, "ChanceOfLevel3Gift", &m_challengeGiftChances[2][3], flags, 0.0f, 100.0f, 0.1f);
	group = SlXML::AccessAttribute(challenges, "Expert", flags, 1);
	if (group == 0)
	{
		return;
	}
	SlXML::AccessF32(group, "ChanceOfLevel0Gift", &m_challengeGiftChances[3][0], flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(group, "ChanceOfLevel1Gift", &m_challengeGiftChances[3][1], flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(group, "ChanceOfLevel2Gift", &m_challengeGiftChances[3][2], flags, 0.0f, 100.0f, 0.1f);
	SlXML::AccessF32(group, "ChanceOfLevel3Gift", &m_challengeGiftChances[3][3], flags, 0.0f, 100.0f, 0.1f);
	SlXMLAttribute* const xp = SlXML::AccessAttribute(parent, "XP", flags, 1);
	if (xp == 0)
	{
		return;
	}
	SlXML::AccessGap(xp, "Misc", flags);
	SlXML::AccessF32(xp, "XPCap", &m_fMaxEarnedXP, flags, 0.0f, 10000.0f, 1.0f);
	SlXMLAttribute* const matchmaking = SlXML::AccessAttribute(parent, "Matchmaking", flags, 1);
	if (matchmaking != 0)
	{
		SlXML::AccessU32(matchmaking, "CustomEventTrigger", &m_customEventTrigger, flags, 0, 100);
	}
}

// the defaults of the tuning values (see SerialiseStatics)
stFrontEndExposedGlobals::stFrontEndExposedGlobals()
{
	m_percentChanceOfTensionOnWin = 0.25f;
	m_percentChanceOfTensionOnLose = 0.25f;
	m_startSpeed = 0.5f;
	m_varianceFalloffGames = 5;
	m_tokenCost = 5;
	m_fallOffOnWin = 0.4f;
	m_customEventTrigger = 5;
	m_amountOfBounces = 4;
	m_fallOffOnLose = 0.45f;
	m_enableJump = 0;
	m_wTCooldownEvents = 2;
	m_minFallOff = 0.04f;
	m_maxCoins = 99;
	m_maxCoinsEarnedPerRace = 20;
	m_shakeAmount = 0.0056f;
	m_speed = 0.04f;
	m_speedLossPercentPerBounce = 0.6f;
	m_timeToWaitBeforeJump = 2.0f;
	m_percentOfAnimationToJumpFromWin = 0.96f;
	m_speedOfJumpOnWin = 0.3f;
	m_speedOfJumpOnLose = 0.3f;
	m_percentOfAnimationToJumpToOnLose = 0.96f;
	m_postAnimationDelay = 1.0f;
	m_initialRating = 50.0f;
	m_maxVariancePerGame = 30.0f;
	m_minMaxVariancePerGame = 10.0f;
	m_chanceModifierAfterSomething = 0.33f;
	m_chanceModifierChangePerGame = 0.33f;
	m_maxChanceModifier = 2.0f;
	m_latestGameWeighting = 3.0f;
	m_fMaxEarnedXP = 3000.0f;
	for (unsigned int i = 0; i < 64; ++i)
	{
		m_unknown44[i] = 0;
		m_fruitMachineAwardTier[i] = 0;
	}
	m_chance0Percentage = 0.0f;
	m_chance1Percentage = 0.0f;
	m_chance2Percentage = 0.0f;
	m_chance3Percentage = 0.0f;
	for (unsigned int level = 0; level < 4; ++level)
	{
		for (unsigned int gift = 0; gift < 4; ++gift)
		{
			m_challengeGiftChances[level][gift] = 0.0f;
		}
	}
}

// The fruit machine's touch menu: a pressed area sets the "pressed" bit (0x20) of that
// controller's state word
void cFruitMachineCallback::TouchMenu_AreaPressed(unsigned int area)
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_controllerState[area] |= cFrontEndManager::Button_Accept;
}

void cFrontEndManager::SetMasterPlayer(unsigned int pad)
{
	m_MasterPlayerDevice = pad;
	SumoUserManager& users = SumoPlatform::GetInstance()->m_userManager;
	SumoUser* const user = users.GetUser(0);
	SumoPlatform::GetInstance()->m_userManager.SetMasterUser(user);
	cButtonBar* const bar = ms_pSE_RTTI_SINGLETON->m_pButtonBar;
	bar->m_pGamepad = static_cast<SlGamepad*>(g_InputDevicesByPad[pad]);
	bar->m_gamepadIndex = 0;
	bar->RefreshButtonPrompts(pad, 0xFFFFFFFF);
}

// true when every party member has finished with the fruit machine (state 0, 1 or 5; 7 =
// pressed to leave); unless the machine has run 10 seconds the members must also be done, or
// the player cannot afford another go
int cFrontEndManager::HasFinishedFruitMachine()
{
	const unsigned int count = PartyManager::IsInitialised() ? PartyManager::CountMemberNum() : 0;
	bool leave = count == 0;
	bool allDone = true;
	for (unsigned int i = 0; i < count; ++i)
	{
		const unsigned int pad = PartyManager::GetPadIndexByCount(i);
		const unsigned int state = m_fruitPadState[pad];
		if (state == kFruitPad_Leave)
		{
			leave = true;
		}
		else if (state != kFruitPad_Prize && state != kFruitPad_Intro && state != kFruitPad_Ready)
		{
			return false;
		}
		if (m_fruitPadDone[pad] == 0)
		{
			allDone = false;
		}
	}
	if (m_fruitTimer < 10.0f)
	{
		const bool cannotAfford = g_ASNProfile != 0 &&
			g_ASNProfile->m_experience < stFrontEndExposedGlobals::GetInstance()->m_tokenCost;
		if (!cannotAfford && m_mode != eFrontEndMode_WorldTour && !allDone)
		{
			return false;
		}
	}
	if (leave)
	{
		const unsigned int device = m_MasterPlayerDevice > 3 ? 3 : m_MasterPlayerDevice;
		if (g_InputDevicesByPad[device] != 0)
		{
			static_cast<SlGamepadMenu_Platform*>(g_InputDevicesByPad[device])->m_subPadActive[1] = 1;
		}
		m_touchHelper.Stop(false);
		m_fruitAreaList.ResetAreaStates();
		m_mouseHelper.Stop();
		m_fruitMachineActive = 0;
	}
	return leave;
}

// directions: 2 up, 4 down, 8 left, 0x10 right (d-pad bits 1/2/4/8 or the left stick past 0.4)
void cFrontEndManager::UpdateDirections(bool repeating, SlGamepad* gamepad, unsigned int pad, bool held, unsigned int channel)
{
	SlInputDevice* const device = static_cast<SlInputDevice*>(gamepad);
	if (device != 0)
	{
		if ((static_cast<unsigned char>(device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_pressed) & SlGamepadButton_DPadUp) != 0 ||
			(held && (static_cast<unsigned char>(device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_held) & SlGamepadButton_DPadUp) != 0))
		{
			if (repeating)
			{
				m_heldDirections[pad] |= Button_Up;
			}
			else
			{
				const float delay = m_repeatDelay[pad];
				m_controllerState[pad] |= Button_Up;
				m_repeatTimer[pad] = delay;
			}
		}
		if ((static_cast<unsigned char>(device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_pressed) & SlGamepadButton_DPadDown) != 0 ||
			(held && (static_cast<unsigned char>(device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_held) & SlGamepadButton_DPadDown) != 0))
		{
			if (repeating)
			{
				m_heldDirections[pad] |= Button_Down;
			}
			else
			{
				const float delay = m_repeatDelay[pad];
				m_controllerState[pad] |= Button_Down;
				m_repeatTimer[pad] = delay;
			}
		}
		if ((static_cast<unsigned char>(device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_pressed) & SlGamepadButton_DPadLeft) != 0 ||
			(held && (static_cast<unsigned char>(device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_held) & SlGamepadButton_DPadLeft) != 0))
		{
			if (repeating)
			{
				m_heldDirections[pad] |= Button_Left;
			}
			else
			{
				const float delay = m_repeatDelay[pad];
				m_controllerState[pad] |= Button_Left;
				m_repeatTimer[pad] = delay;
			}
		}
		if ((static_cast<unsigned char>(device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_pressed) & SlGamepadButton_DPadRight) != 0 ||
			(held && (static_cast<unsigned char>(device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_held) & SlGamepadButton_DPadRight) != 0))
		{
			if (repeating)
			{
				m_heldDirections[pad] |= Button_Right;
			}
			else
			{
				const float delay = m_repeatDelay[pad];
				m_controllerState[pad] |= Button_Right;
				m_repeatTimer[pad] = delay;
			}
		}
		if (0.4f < device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_stickY)
		{
			if (repeating)
			{
				m_heldDirections[pad] |= Button_Up;
			}
			else
			{
				const float delay = m_repeatDelay[pad];
				m_controllerState[pad] |= Button_Up;
				m_repeatTimer[pad] = delay;
			}
		}
		if (device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_stickY < -0.4f)
		{
			if (repeating)
			{
				m_heldDirections[pad] |= Button_Down;
			}
			else
			{
				const float delay = m_repeatDelay[pad];
				m_controllerState[pad] |= Button_Down;
				m_repeatTimer[pad] = delay;
			}
		}
		if (0.4f < device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_stickX)
		{
			if (repeating)
			{
				m_heldDirections[pad] |= Button_Right;
			}
			else
			{
				const float delay = m_repeatDelay[pad];
				m_controllerState[pad] |= Button_Right;
				m_repeatTimer[pad] = delay;
			}
		}
		if (device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_stickX < -0.4f)
		{
			if (repeating)
			{
				m_heldDirections[pad] |= Button_Left;
			}
			else
			{
				const float delay = m_repeatDelay[pad];
				m_controllerState[pad] |= Button_Left;
				m_repeatTimer[pad] = delay;
			}
		}
	}
	if (repeating)
	{
		if (m_heldDirections[pad] != 0)
		{
			return;
		}
	}
	else if (m_controllerState[pad] != 0)
	{
		if (m_repeatDelay[pad] > 0.04f)
		{
			m_repeatDelay[pad] -= 0.04f;
		}
		return;
	}
	// nothing held: the repeat starts again from the full delay
	m_repeatTimer[pad] = 0.0f;
	m_repeatDelay[pad] = 0.32f;
}

// OverrideFruitMachineDetails shows a pad's machine ready for a coin: the coin counter (played
// from its start when asked), the lit slot and its arrow; a player without enough tokens sees
// the "no coins" sign instead (the counter shakes when asked), else the coin slot loops. The
// win objects are hidden and the "spin" label reads the token cost (the "{n}" of the scene's
// SPIN text).
void cFrontEndManager::OverrideFruitMachineDetails(unsigned int pad, bool restartCounter)
{
	if (restartCounter)
	{
		ToolSceneManager()->PlayObjectAnimByHash(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_SpCoinSlot +
			(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], Hash("COIN_ANIM_START"), Hash("COIN_ANIM_START"),
			PLAYBACK_LINEAR, true);
	}
	ToolSceneManager()->ShowObject(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_SpButton +
		(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], true);
	ToolSceneManager()->ShowObject(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_SpCoinPlaceholderLarge +
		(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], true);
	cASNProfile* const profile = g_ASNProfile;
	if (profile != 0 && profile->m_experience < stFrontEndExposedGlobals::GetInstance()->m_tokenCost)
	{
		ToolSceneManager()->ShowObject(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_NoCoinsGroup +
			(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], true);
		ToolSceneManager()->HideObject(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_LoopGroup +
			(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], true);
		if (restartCounter)
		{
			ToolSceneManager()->PlayObjectAnimByHash(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_SpCoinSlot +
				(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], Hash("COIN_COUNT_ANIM_START"),
				Hash("COIN_COUNT_ANIM_START"), PLAYBACK_LINEAR, true);
		}
		ToolSceneManager()->HideObject(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_SpButton +
			(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], true);
		ToolSceneManager()->HideObject(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_SpCoinPlaceholderLarge +
			(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], true);
	}
	else
	{
		ToolSceneManager()->HideObject(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_NoCoinsGroup +
			(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], true);
		ToolSceneManager()->ShowObject(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_LoopGroup +
			(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], true);
		ToolSceneManager()->PlayObjectAnimByHash(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_LoopGroup +
			(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], Hash("LOOP_START"), Hash("LOOP_START"),
			Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
	}
	ToolSceneManager()->HideObject(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_YouWonGroup +
		(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], true);
	ToolSceneManager()->HideObject(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_NotActive +
		(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], true);

	SceneManager* const scenes = ToolSceneManager();
	const unsigned int spin = Hash("SPIN");
	SlStringT<char> text(scenes->GetTextString(Hash("FRUIT_MACHINE"), spin));
	char cost[8];
	sprintf_s(cost, sizeof(cost), "%d", ::stFrontEndExposedGlobals::GetInstance()->m_tokenCost);
	text.Replace("{n}", cost);
	strcpy_s(m_pFruitTexts[pad * 2 + 1]->m_pBuffer, 64, text.AsChar());
	ToolSceneManager()->ChangeTextObjectString(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_LoopCoinNumber +
		(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], m_pFruitTexts[pad * 2 + 1]);
}

unsigned int cFrontEndManager::GetNumFruitmachinePlayers()
{
	return PartyManager::IsInitialised() ? PartyManager::CountMemberNum() : 0;
}

bool cFrontEndManager::IsMainScreenMultiplayer()
{
	return GetNumFruitmachinePlayers() > 1;
}

// one pad's buttons into its controller state word: directions (see above), 0x20 accept,
// 0x40 back (swapped on devices that swap them), 0x80, 0x100, 0x200, 0x400, 0x800, 0x1000,
// 0x2000, 0x4000, 0x8000 from the other buttons
void cFrontEndManager::HandleCursorMovement(unsigned int pad, bool held, unsigned int channel, SlInputDevice* device)
{
	if (device == 0)
	{
		device = SlInput::GetInputDevice(pad);
	}
	unsigned int& state = m_controllerState[pad];
	state = 0;
	m_heldDirections[pad] = 0;
	if (m_repeatTimer[pad] > 0.0f)
	{
		m_repeatTimer[pad] -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_time;
		UpdateDirections(true, static_cast<SlGamepad*>(device), pad, held, channel);
	}
	else
	{
		UpdateDirections(false, static_cast<SlGamepad*>(device), pad, held, channel);
	}

	// non-zero: the accept / back buttons are swapped
	if (static_cast<SlGamepad*>(device)->UseAlternativePrimaryUIButton())
	{
		if (device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_pressed & SlGamepadButton_A)
		{
			state |= Button_Cancel;
		}
		if (device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_pressed & SlGamepadButton_B)
		{
			state |= Button_Accept;
		}
	}
	else
	{
		if (device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_pressed & SlGamepadButton_A)
		{
			state |= Button_Accept;
		}
		if (device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_pressed & SlGamepadButton_B)
		{
			state |= Button_Cancel;
		}
	}
	if (device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_pressed & SlGamepadButton_X)
	{
		state |= Button_X;
	}
	if (device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_pressed & SlGamepadButton_Y)
	{
		state |= Button_Y;
	}
	if (device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_pressed & SlGamepadButton_Start)
	{
		state |= Button_Start;
	}
	if (device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_pressed & SlGamepadButton_Back)
	{
		state |= Button_Back;
	}
	if (device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_pressed & SlGamepadButton_Unknown13)
	{
		state |= Button_LeftTrigger;
	}
	if (device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_pressed & SlGamepadButton_Unknown15)
	{
		state |= Button_RightTrigger;
	}
	if (device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_pressed & SlGamepadButton_RightTrigger)
	{
		state |= Button_RightShoulder;
	}
	if (device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_pressed & SlGamepadButton_LeftTrigger)
	{
		state |= Button_LeftShoulder;
	}
	if (device->m_pPadChannels[device->GetCleanedFocusChannelRead(channel)].m_pressed & SlGamepadButton_LeftThumb)
	{
		state |= Button_LeftThumb;
	}

	// the menu keyboard / pad remembers its type for the button prompts
	const char* const className = device->GetClassName();
	if (_stricmp("SlGamepadMenu_Platform", className) == 0 &&
		(state != 0 || (static_cast<SlGamepadMenu_Platform*>(device)->m_lastUsed == SlInputDeviceType_Touch && pad == m_MasterPlayerDevice)))
	{
		g_LastMenuDeviceType = static_cast<SlGamepadMenu_Platform*>(device)->m_lastUsed;
	}
}

void cFrontEndManager::UpdateControllers(unsigned int channel, bool held)
{
	const int lastType = g_LastMenuDeviceType;
	unsigned int count = g_pInputDevices != 0 ? static_cast<unsigned int>(g_pInputDevices->size()) : 0;
	if (g_UsePadSlots == 1)
	{
		count = 4;
	}
	if (count != 0)
	{
		for (unsigned int pad = 0; pad < count; ++pad)
		{
			SlInputDevice* device = 0;
			if (g_UsePadSlots == 1)
			{
				device = static_cast<SlInputDevice*>(g_InputDevicesByPad[pad]);
				if (device == 0)
				{
					continue;
				}
			}
			HandleCursorMovement(pad, held, channel, device);
		}
		if (g_LastMenuDeviceType != lastType)
		{
			cButtonBar* const bar = m_pButtonBar;
			bar->m_pGamepad = static_cast<SlGamepad*>(g_InputDevicesByPad[m_MasterPlayerDevice]);
			bar->m_gamepadIndex = 0;
			bar->RefreshButtonPrompts(m_MasterPlayerDevice, 0xFFFFFFFF);
		}
	}
	cFrontEndManager_GamePress(*this);  // not in the original: a test run's press (SART_MENUKEYS)

	// the first mouse moves the cursor
	const unsigned int mice = g_pMouseDevices != 0 ? static_cast<unsigned int>(g_pMouseDevices->size()) : 0;
	for (unsigned int i = 0; i < mice; ++i)
	{
		const unsigned int listed = static_cast<unsigned int>(g_pMouseDevices->size());
		if (listed == 0 || i >= listed)
		{
			continue;
		}
		SlInputDevice* const mouse = (*g_pMouseDevices)[i];
		if (mouse == 0 || m_pMouseCursor == 0 || m_pMouseHelper == 0)
		{
			continue;
		}
		mouse->Update();
		const unsigned int focus = SlInput::ms_uCurrentFocusChannel;
		const float rangeX = g_MouseRangeX;
		const float rangeY = g_MouseRangeY;
		float x = static_cast<SlMouse*>(mouse)->m_pMousePositions[mouse->GetCleanedFocusChannelRead(focus)].m_x / rangeX;
		float y = static_cast<SlMouse*>(mouse)->m_pMousePositions[mouse->GetCleanedFocusChannelRead(focus)].m_y / rangeY;
		SiffScreenFit::PointFromScreen(&x, &y);  // not in the original
		m_pMouseCursor->SetPosition(x, y, 1);
		m_pMouseHelper->Update(0);
		return;
	}
}

// the render node's camera becomes the front end's main camera
void cFrontEndManager::SetCamera()
{
	SePtr<SeWindowNode> node(SeWindowManager::GetDefaultWindow().Get());
	const SePtr<SeInstanceCameraNode> camera(m_MainCamera);
	node.Get()->m_pCamera = camera;
}

// Either the islands' or the characters' lights: bit 0 of the node's flags hides it.
void cFrontEndManager::SetLights(bool islands)
{
	const SePtr<SeGraphNode> root = SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode();
	if (root.Get() == 0)
	{
		return;
	}
	SePtr<SeNodeBase> lighting(root->FindNodeByName("IslandLighting"));
	if (lighting.Get() != 0)
	{
		if (islands)
		{
			lighting.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
		}
		else
		{
			lighting.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
	}
	lighting = SePtr<SeNodeBase>(root->FindNodeByName("CharacterLighting"));
	if (lighting.Get() != 0)
	{
		if (!islands)
		{
			lighting.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
		}
		else
		{
			lighting.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
	}
}

int cFrontEndManager::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug);
	// the scene list is emptied; the records are not freed here
	m_scenes.clear();
	return 1;
}

void cFrontEndManager::OnStopTrigger()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug);
	if (cFrontEndManager::m_pDefaultViewportCamera != 0)
	{
		SePtr<SeWindowNode> node(SeWindowManager::GetDefaultWindow().Get());
		{
			const SePtr<SeInstanceCameraNode> camera(cFrontEndManager::m_pDefaultViewportCamera);
			node.Get()->m_pCamera = camera;
		}
	}
}

void cFrontEndManager::RestoreCamera()
{
	if (cFrontEndManager::m_pDefaultViewportCamera != 0)
	{
		SePtr<SeWindowNode> node(SeWindowManager::GetDefaultWindow().Get());
		{
			const SePtr<SeInstanceCameraNode> camera(cFrontEndManager::m_pDefaultViewportCamera);
			node.Get()->m_pCamera = camera;
		}
	}
}

void cFrontEndManager::OnPostUpdate()
{
	SceneList::iterator it = m_scenes.begin();
	if (it != m_scenes.end())
	{
		do
		{
			if ((*it)->m_pScene->m_paused == 0)
			{
				m_pCurrentSceneName = (*it)->m_name;
				switch ((*it)->m_pScene->m_state)
				{
				case cFrontEndScene::kSceneState_Update:
					(*it)->m_pScene->AfterUpdate();
					break;
				}
			}
		} while (it != m_scenes.end() && ++it != m_scenes.end());
	}
	// the mouse cursor scene is made once the resident data is in
	if (m_cursorCreated == 0 && GameManager::ms_pSE_RTTI_SINGLETON->m_residentLoaded == 1)
	{
		m_cursorCreated = 1;
		cMouseCursor* const cursor = m_pMouseCursor;
		cursor->CreateCursorScene();
		m_pMouseCursor->SetCursor(cMouseCursor::kCursor_Pointer, cMouseCursor::kPriority_Default);
		m_pMouseHelper->SetDefaultMouse();
	}
}

bool cFrontEndManager::DoesSceneExist(const char* name)
{
	if (m_scenes.empty())
	{
		return 0;
	}
	for (SceneList::iterator it = m_scenes.begin(); it != m_scenes.end(); ++it)
	{
		if (strcmp((*it)->m_name, name) == 0)
		{
			return 1;
		}
	}
	return 0;
}

cFrontEndScene* cFrontEndManager::FindScene(const char* name)
{
	if (DoesSceneExist(name))
	{
		for (SceneList::iterator it = m_scenes.begin(); it != m_scenes.end(); ++it)
		{
			if (strcmp((*it)->m_name, name) == 0)
			{
				return (*it)->m_pScene;
			}
		}
	}
	return 0;
}

void cFrontEndManager::PauseScene(const char* name)
{
	const unsigned int hash = Hash(name);
	for (SceneList::iterator it = m_scenes.begin(); it != m_scenes.end(); ++it)
	{
		if ((*it)->m_hash == hash)
		{
			m_pCurrentSceneName = ((*it))->m_name;
			(*it)->m_pScene->m_paused = 1;
		}
	}
}

void cFrontEndManager::UnPauseScene(const char* name)
{
	const unsigned int hash = Hash(name);
	for (SceneList::iterator it = m_scenes.begin(); it != m_scenes.end(); ++it)
	{
		if ((*it)->m_hash == hash)
		{
			m_pCurrentSceneName = ((*it))->m_name;
			(*it)->m_pScene->m_paused = 0;
		}
	}
}

// the lobby part of a network game: errors, the waiting / countdown / progress texts of the
// button bar and the countdown shouts. Returns 0 on an error, 2 / 3 as HandleNetworkUpdate,
// otherwise 1.
int cFrontEndManager::HandleNetworkFlow(int mode, bool showWaiting)
{
	if (m_mode != eFrontEndMode_Online &&
		(ms_pSE_RTTI_SINGLETON->m_mode != eFrontEndMode_PartyPlay || cPartyPlayGameModeSelect::m_bModeIsMinigame))
	{
		return kNetFlow_Continue;
	}
	m_networkErrorShown = 0;
	m_networkInGame = 0;
	if (Network_IsError() && Network_AreErrorsHandled())
	{
		m_waitingShown = 0;
		m_votingWaitShown = 0;
		m_networkErrorShown = 1;
		return kNetFlow_Lost;
	}
	if (!Network_IsJoinedGame())
	{
		return kNetFlow_Continue;
	}
	switch (HandleNetworkUpdate(mode))
	{
	case kNetFlow_Lost:
		m_waitingShown = 0;
		m_votingWaitShown = 0;
		m_networkErrorShown = 1;
		return kNetFlow_Lost;
	case kNetFlow_VoteOver:
		m_waitingShown = 0;
		m_votingWaitShown = 0;
		memset(m_shoutsPlayed, 0, sizeof(m_shoutsPlayed));
		return kNetFlow_VoteOver;
	case kNetFlow_InGame:
		m_waitingShown = 0;
		m_votingWaitShown = 0;
		m_networkInGame = 1;
		memset(m_shoutsPlayed, 0, sizeof(m_shoutsPlayed));
		return kNetFlow_InGame;
	}

	if (DoesSceneExist("cLobby") && Network_IsVoting())
	{
		// waiting for the vote to end
		if (m_votingWaitShown == 0)
		{
			const unsigned int text = Hash("WAITING_VOTING_TO_FINISH");
			m_waitingShown = 0;
			ToolSceneManager()->ChangeTextObjectString(Hash("BUTTON_BAR\\WAITING_TEXT"), text);
			ToolSceneManager()->HideObject(Hash("BUTTON_BAR\\COUNTDOWN_TIMER"), true);
			ToolSceneManager()->ShowObject(Hash("BUTTON_BAR\\WAITING_GROUP"), true);
			SceneManager* scenes = ToolSceneManager();
			const unsigned int on = Hash("ON");
			const unsigned int off = Hash("OFF");
			scenes->PlayObjectAnimByHash(Hash("BUTTON_BAR\\WAITING_GROUP"), off, on, PLAYBACK_LINEAR, true);
			ToolSceneManager()->PlayObjectAnimByHash(Hash("BUTTON_BAR\\WAITING_ICON"), Hash("WAITING_LOOP_START"),
				Hash("WAITING_LOOP_START"), Hash("WAITING_LOOP_END"), PLAYBACK_LINEAR, -1, true);
			m_votingWaitShown = 1;
		}
		return kNetFlow_Continue;
	}

	m_votingWaitShown = 0;
	const char* format;
	int value;
	const char* label;
	if (Network_HasCountdownStarted())
	{
		value = Network_GetCountDown();
		if (value < 0)
		{
			memset(m_shoutsPlayed, 0, sizeof(m_shoutsPlayed));
		}
		else
		{
			// one shout per second of the last five, and one at ten seconds
			switch (value)
			{
			case 10:
				if (!Network_IsVoting() && m_shoutsPlayed[0] == 0)
				{
					Announcer::PlayAnnouncerShout(HASH_Seconds_10, 0, 0, 2000);
					m_shoutsPlayed[0] = 1;
				}
				break;
			case 5:
				if (m_shoutsPlayed[1] == 0)
				{
					Announcer::PlayAnnouncerShout(HASH_Countdown_5, 0, 0, 2000);
					m_shoutsPlayed[1] = 1;
				}
				break;
			case 4:
				if (m_shoutsPlayed[2] == 0)
				{
					Announcer::PlayAnnouncerShout(HASH_Countdown_4, 0, 0, 2000);
					m_shoutsPlayed[2] = 1;
				}
				break;
			case 3:
				if (m_shoutsPlayed[3] == 0)
				{
					Announcer::PlayAnnouncerShout(HASH_Countdown_3, 0, 0, 2000);
					m_shoutsPlayed[3] = 1;
				}
				break;
			case 2:
				if (m_shoutsPlayed[4] == 0)
				{
					Announcer::PlayAnnouncerShout(HASH_Countdown_2, 0, 0, 2000);
					m_shoutsPlayed[4] = 1;
				}
				break;
			case 1:
				if (m_shoutsPlayed[5] == 0)
				{
					Announcer::PlayAnnouncerShout(HASH_Countdown_1, 0, 0, 2000);
					m_shoutsPlayed[5] = 1;
				}
				break;
			case 0:
				if (m_shoutsPlayed[6] == 0)
				{
					Announcer::PlayAnnouncerShout(HASH_Countdown_Zero, 0, 0, 2000);
					m_shoutsPlayed[6] = 1;
				}
				break;
			}
		}
		ToolSceneManager()->HideObject(Hash("BUTTON_BAR\\WAITING_GROUP"), true);
		if (static_cast<unsigned char>(m_sceneActive) == 0)
		{
			ToolSceneManager()->ShowObject(Hash("BUTTON_BAR\\COUNTDOWN_TIMER"), true);
		}
		ToolSceneManager()->HideObject(Hash("BUTTON_BAR\\TIMER_TEXT"), true);
		const float frame = 1.0f - static_cast<float>(value) / static_cast<float>(m_countdownLength);
		ToolSceneManager()->SetObjectKeyframeByHash(Hash("BUTTON_BAR\\COUNTDOWN_TIMER"), Hash("TIMER_START"),
			Hash("TIMER_FINISH"), frame, true);
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int textHash = Hash("TIME_LEFT");
		label = scenes->GetTextString(Hash("BUTTON_BAR"), textHash);
		format = "%s %d";
	}
	else if (Network_IsGameStarted())
	{
		// a game is running that this machine is not in: show how far the race is
		value = Network_GetRaceProgress();
		ToolSceneManager()->HideObject(Hash("BUTTON_BAR\\WAITING_GROUP"), true);
		ToolSceneManager()->ShowObject(Hash("BUTTON_BAR\\COUNTDOWN_TIMER"), true);
		ToolSceneManager()->HideObject(Hash("BUTTON_BAR\\TIMER_TEXT"), true);
		SceneManager* const sceneManager = ToolSceneManager();
		const float frame = 1.0f - static_cast<float>(static_cast<unsigned int>(value)) / 100.0f;
		const unsigned int finish = Hash("TIMER_FINISH");
		const unsigned int start = Hash("TIMER_START");
		sceneManager->SetObjectKeyframeByHash(Hash("BUTTON_BAR\\COUNTDOWN_TIMER"), start, finish, frame, true);
		SceneManager* const scenes = ToolSceneManager();
		const unsigned int textHash = Hash("GAME_IN_PROGRESS");
		label = scenes->GetTextString(Hash("BUTTON_BAR"), textHash);
		format = "%s %d%%";
	}
	else
	{
		// waiting for players (the host of a party game is told to press start)
		const unsigned int waiting = Hash("WAITING_PLAYERS");
		if (ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay && !Network_HasCountdownStarted() &&
			Network_GetNumPlayingPeers() >= 2 && Network_AmIHost() && Network_IsLobbyReady() && DoesSceneExist("cLobby"))
		{
			const unsigned int pressStart = Hash("PRESS_START");
			ToolSceneManager()->ChangeTextObjectString(Hash("BUTTON_BAR\\WAITING_TEXT"), pressStart, Hash("MENUSCENE"));
		}
		else
		{
			ToolSceneManager()->ChangeTextObjectString(Hash("BUTTON_BAR\\WAITING_TEXT"), waiting);
		}
		if (m_waitingShown == 0 && showWaiting)
		{
			ToolSceneManager()->HideObject(Hash("BUTTON_BAR\\COUNTDOWN_TIMER"), true);
			ToolSceneManager()->ShowObject(Hash("BUTTON_BAR\\WAITING_GROUP"), true);
			SceneManager* scenes = ToolSceneManager();
			const unsigned int on = Hash("ON");
			const unsigned int off = Hash("OFF");
			scenes->PlayObjectAnimByHash(Hash("BUTTON_BAR\\WAITING_GROUP"), off, on, PLAYBACK_LINEAR, true);
			ToolSceneManager()->PlayObjectAnimByHash(Hash("BUTTON_BAR\\WAITING_ICON"), Hash("WAITING_LOOP_START"),
				Hash("WAITING_LOOP_START"), Hash("WAITING_LOOP_END"), PLAYBACK_LINEAR, -1, true);
			m_waitingShown = 1;
		}
		return kNetFlow_Continue;
	}

	CSizedStringGen* const countdown = m_pCountdownText;
	sprintf_s(countdown->m_pBuffer, 50, format, label, value);
	ToolSceneManager()->ChangeTextObjectString(Hash("BUTTON_BAR\\COUNTDOWN"), countdown);
	m_waitingShown = 0;
	return kNetFlow_Continue;
}

void cFrontEndManager::TurnOff3D()
{
	SePtr<SeWindowNode> node(SeWindowManager::GetDefaultWindow().Get());
	if (node.Get() != 0)
	{
		SeWindowNode* const window = node.Get();
		if (window->m_ssaoFogTask.Get() != 0)
		{
			window->m_ssaoFogTask.Get()->m_enabled = 0;
		}
		if (window->m_unlitModelsTask.Get() != 0)
		{
			window->m_unlitModelsTask.Get()->m_enabled = 0;
		}
		window->m_renderMask = 0x200;
	}
}

void cFrontEndManager::TurnOn3D()
{
	SePtr<SeWindowNode> node(SeWindowManager::GetDefaultWindow().Get());
	if (node.Get() != 0)
	{
		SeWindowNode* const window = node.Get();
		if (window->m_ssaoFogTask.Get() != 0)
		{
			window->m_ssaoFogTask.Get()->m_enabled = 1;
		}
		if (window->m_unlitModelsTask.Get() != 0)
		{
			window->m_unlitModelsTask.Get()->m_enabled = 1;
		}
		window->m_renderMask = 0x1001;
	}
}

// the front end's set-up: its helpers (touch / mouse / menu / button bar / header / network) and the
// text generators made, the pads' repeat delays reset, the leaderboards started, the node flags
// cleared, no scene listed, no music, the shout seed taken from the clock and room for 256 items
cFrontEndManager::cFrontEndManager()
	: m_pCurrentSceneName(0),
	m_fruitTimer(0.0f)
{
	m_cursorCreated = 0;
	m_mode = 0;
	m_introSound = 0;
	m_waitingShown = 0;
	m_votingWaitShown = 0;
	m_saveWarned = 0;
	m_inFrontEnd = 0;
	m_listenerOnCamera = 0;
	m_sceneActive = 0;
	m_inTransition = 0;
	m_firstStart = 1;
	m_fruitMachineActive = 0;
	m_pTouchHelperPtr = new cTouchMenuHelper;
	m_pMouseCursor = new cMouseCursor;
	SumoToolFrame_SetDrawHook(cFrontEndManager_DrawCursor);  // not in the original: the cursor at the frame's time
	m_pTouchAreaList = new cTouchAreaList;
	m_pMouseHelper = new cMouseMenuHelper;
	m_pButtonBar = new cButtonBar;
	m_pMenu = new cMenuHelper;
	m_pVerticalMenu = new cVerticalMenuHelper;
	m_pHeader = new cHeaderHelper;
	m_pNetwork = new cNetwork;
	m_pText1F40 = new CSizedStringGen(10);
	m_pGiftText = new CSizedStringGen(256);
	m_pText1FD8 = new CSizedStringGen(10);
	for (int i = 0; i < 10; ++i)
	{
		m_pTexts1F44[i] = new CSizedStringGen(50);
	}
	for (int i = 0; i < 20; ++i)
	{
		m_pTargetTexts[i] = new CSizedStringGen(50);
	}
	for (int i = 0; i < 5; ++i)
	{
		m_pTexts1FC0[i] = new CSizedStringGen(512);
	}
	for (int i = 0; i < 10; ++i)
	{
		m_pFruitTexts[i] = new CSizedStringGen(64);
	}
	m_pGoalText = new CSizedStringGen(192);
	m_pCountdownText = new CSizedStringGen(50);
	for (int pad = 0; pad < 4; ++pad)
	{
		m_repeatDelay[pad] = 0.32f;
	}
	for (int i = 0; i < 12; ++i)
	{
		m_repeatTimer[i] = 0.0f;
	}
	m_event = -1;
	Leaderboards_Init();
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug);
	m_scenes.clear();
	m_music = FE_Music_None;
	m_jingle = 0;
	m_musicAfterJingle = FE_Music_None;
	const SlSystemTimeFields time = SlClock::GetSystemTime(true);
	m_shoutRandom.Seed(time.m_seconds + time.m_minutes + time.m_hours);
	m_resetPending = 0;
	m_pendingTrigger = 0;
	m_items.Reserve(256);
}

// the front end's teardown: it closes (scenes, cameras), drops the leaderboards, deletes the
// helpers and text generators its constructor made and releases the main camera
cFrontEndManager::~cFrontEndManager()
{
	cFrontEndManager::OnClose();
	Leaderboards_Release();
	delete m_pNetwork;
	delete m_pButtonBar;
	delete m_pVerticalMenu;
	delete m_pMenu;
	delete m_pHeader;
	delete m_p3dManager;
	delete m_pTouchHelperPtr;
	SumoToolFrame_SetDrawHook(0);
	delete m_pMouseCursor;
	delete m_pTouchAreaList;
	delete m_pMouseHelper;
	delete m_pText1F40;
	delete m_pText1FD8;
	for (int i = 0; i < 10; ++i)
	{
		delete m_pTexts1F44[i];
	}
	for (int i = 0; i < 20; ++i)
	{
		delete m_pTargetTexts[i];
	}
	for (int i = 0; i < 5; ++i)
	{
		delete m_pTexts1FC0[i];
	}
	for (int i = 0; i < 10; ++i)
	{
		delete m_pFruitTexts[i];
	}
	delete m_pGiftText;
	delete m_pGoalText;
	delete m_pCountdownText;
	cFrontEndManager::m_MainCamera = 0;
	m_music = FE_Music_None;
	m_jingle = 0;
}

void cFrontEndManager::OnDeleteObjects()
{
}

void cFrontEndManager::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x0050CA90 folded on PC with CameoObjectManager::OnDelete
void cFrontEndManager::OnDelete()
{
	SeNodeBase::OnDelete();
}

// 0x0067F970 folded on PC with DriftZoneMarkerManager::OnOpen
int cFrontEndManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(this, 1);
	SeApp::ms_pSingleton->AddCallback(this, 2);
	// Not in the original: the menus at every tick (SeTickRate.h), driven by the players' presses, read in the
	// tick's input view (SeInput); their timers go by the clock's frame time and their animations and fades are
	// drawn at the frame's time (EmSumoToolNode, stepped at every tick too)
	return 1;
}

SE_RTTI* cFrontEndManager::GetSE_RTTI() const
{
	return &cFrontEndManager::m_SE_RTTI;
}

SE_RTTI* cFrontEndManager::GetSE_RTTIPtr() const
{
	return &cFrontEndManager::m_SE_RTTI;
}

SeManagerBase* cFrontEndManager::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int cFrontEndManager::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int cFrontEndManager::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void cFrontEndManager::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void cFrontEndManager::OnUpdate()
{
	m_p3dManager->Update();
	m_pNetwork->Update();
	UpdateControllers(m_controllerPad, true);
	cFrontEndManager_KeyTapsTaken(*this);  // not in the original: a test run's key taps (SART_KEYTAPS)
	{
		// not in the original: a test run's presses, the master's pad or ("2A") a pad after it
		const unsigned int press = cFrontEndManager_MenuPress(*this, false);
		m_controllerState[(m_MasterPlayerDevice + g_menuScript.m_pad) % 4] |= press;
	}
	m_mouseHelper.Update(1);
	m_touchHelper.Update(true);
	UpdateJingleCheck();

	SceneList::iterator it = m_scenes.begin();
	if (it != m_scenes.end())
	{
		do
		{
			if ((*it)->m_pScene->m_paused == 0)
			{
				m_pCurrentSceneName = (*it)->m_name;
				switch ((*it)->m_pScene->m_state)
				{
				case cFrontEndScene::kSceneState_Start:
					(*it)->m_pScene->NextState();
					(*it)->m_pScene->PreUpdate();
					break;
				case cFrontEndScene::kSceneState_PreUpdate:
					(*it)->m_pScene->PreUpdate();
					break;
				case cFrontEndScene::kSceneState_Update:
					(*it)->m_pScene->Update();
					break;
				case cFrontEndScene::kSceneState_PostUpdate:
					(*it)->m_pScene->PostUpdate();
					break;
				case cFrontEndScene::kSceneState_Finish:
					(*it)->m_pScene->ClearData();
					(*it)->m_pScene->Finish();
					(*it)->m_pScene->NextState();
					delete (*it)->m_pScene;
					::operator delete(*it);
					// (the loop then steps once more, so the scene after a finished one waits a frame)
					it = m_scenes.erase(it);
					break;
				}
			}
		} while (it != m_scenes.end() && ++it != m_scenes.end());
	}
	m_pMouseCursor->Update();
}

void cFrontEndManager::KillScene(const char* name)
{
	const unsigned int hash = Hash(name);
	SceneList::iterator it = m_scenes.begin();
	while (it != m_scenes.end() && (*it)->m_hash != hash)
	{
		++it;
	}
	if (it != m_scenes.end())
	{
		m_pCurrentSceneName = (*it)->m_name;
		(*it)->m_pScene->m_state = cFrontEndScene::kSceneState_Finish;
		(*it)->m_pScene->ClearData();
		(*it)->m_pScene->NextState();
		delete (*it)->m_pScene;
		::operator delete(*it);
		m_scenes.erase(it);
	}
}

void cFrontEndManager::KillAllScenes()
{
	SceneList::iterator it = m_scenes.begin();
	while (it != m_scenes.end())
	{
		m_pCurrentSceneName = (*it)->m_name;
		(*it)->m_pScene->m_state = cFrontEndScene::kSceneState_Finish;
		(*it)->m_pScene->ClearData();
		(*it)->m_pScene->NextState();
		delete (*it)->m_pScene;
		::operator delete(*it);
		it = m_scenes.erase(it);
	}
}

// SetupFruitMachineReelsForSinglePlayer decides one pad's spin and builds its three reel strips
// (20 symbols each, the eight Reel<n>.tga pictures):
// - the user's machine type (0 nothing, 1 a challenge gift, 2 an award) and a prize
// tier: from the player's rank (the user's rank against the tuning bands, modes 1 / 5 / 6), the profile's difficulty (modes 2 / 3) or 0,
// moved by -1 .. +1 at random and kept within 0 .. 3;
// - an award (type 2) of a tier drawn from the tuning weights (per rank in modes 5 / 6, else
// the general weights), a gift (type 1) from the valid challenges; without one the machine
// shows a loss and the profile's luck grows by a step up to a cap;
// - the strips: random symbols except the ones held from the previous spin (per pad,
// per reel three {reel, position, symbol} records, 0xFF = none); a win puts the prize's
// picture on the pay line of each reel, a loss three random symbols that are not
// all the same; then the pay line positions of this spin (spun: the TV / DRC layout tables,
// else the "stopped" ones) are remembered with their symbols for the next spin;
// - the reel pictures are set on the machine's PIC<n> objects (alone: PIC<n>, PIC<n>_0 and
// PIC<n>_99 of the TV or DRC machine; in a party the player's PIC<reel>_<n> objects).
// Several draws use the xorshift seed. The "% 100 == -1" tests can never succeed
// (they are kept as written).
void cFrontEndManager::SetupFruitMachineReelsForSinglePlayer(unsigned int pad, unsigned int spun)
{
	UserManager* const users = GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager;
	m_fruitWinState[pad] = users->GetOrAddUser(pad)->GetFruitMachineType();
	// the pay line positions of this spin, and where the reels stop
	unsigned int lines[9];
	if (IsMainScreenMultiplayer() && m_fruitReelChoice[pad].m_reelSet != 1)
	{
		lines[0] = 19;
		lines[1] = 18;
		lines[2] = 17;
		lines[3] = 19;
		lines[4] = 18;
		lines[5] = 17;
		lines[6] = 19;
		lines[7] = 18;
		lines[8] = 17;
	}
	else
	{
		lines[0] = 19;
		lines[1] = 18;
		lines[2] = 17;
		lines[3] = 16;
		lines[4] = 14;
		lines[5] = 13;
		lines[6] = 16;
		lines[7] = 14;
		lines[8] = 13;
	}
	unsigned int stops[9];
	if (spun != 0)
	{
		memcpy(stops, lines, sizeof(stops));
	}
	else if (IsMainScreenMultiplayer() && m_fruitReelChoice[pad].m_reelSet != 1)
	{
		stops[0] = 15;
		stops[1] = 14;
		stops[2] = 13;
		stops[3] = 14;
		stops[4] = 13;
		stops[5] = 12;
		stops[6] = 14;
		stops[7] = 13;
		stops[8] = 12;
	}
	else
	{
		stops[0] = 14;
		stops[1] = 13;
		stops[2] = 12;
		stops[3] = 8;
		stops[4] = 7;
		stops[5] = 6;
		stops[6] = 7;
		stops[7] = 6;
		stops[8] = 5;
	}
	unsigned int pictures[8];
	pictures[0] = Hash("Reel1.tga");
	pictures[1] = Hash("Reel2.tga");
	pictures[2] = Hash("Reel3.tga");
	pictures[3] = Hash("Reel4.tga");
	pictures[4] = Hash("Reel5.tga");
	pictures[5] = Hash("Reel6.tga");
	pictures[6] = Hash("Reel7.tga");
	pictures[7] = Hash("Reel8.tga");
	m_fruitPadFlags[pad] = 0;
	m_fruitPadDone[pad] = 1;
	if (m_fruitWinState[pad] == ::User::kFruitMachine_None)
	{
		m_fruitPadDone[pad] = 0;
	}

	// the prize tier
	::User* const user = users->GetOrAddUser(pad);
	int tier = 0;
	switch (m_mode)
	{
	case eFrontEndMode_SingleRace:
	case eFrontEndMode_Online:
	case eFrontEndMode_PartyPlay:
		// (NaN: a rating that compares with no threshold gets tier 0)
		if (stFrontEndExposedGlobals::GetInstance()->m_minRatingForExpertChallenges >= user->m_weightedRating)
		{
			tier = 3;
		}
		else if (stFrontEndExposedGlobals::GetInstance()->m_minRatingForHardChallenges >= user->m_weightedRating)
		{
			tier = 2;
		}
		else if (static_cast<float>(user->m_weightedRating) <= stFrontEndExposedGlobals::GetInstance()->m_minRatingForMediumChallenges)
		{
			tier = 1;
		}
		break;
	case eFrontEndMode_WorldTour:
	case eFrontEndMode_GrandPrix:
		tier = static_cast<int>(g_ASNProfile->m_difficulty) + 1;
		if (tier >= 3)
		{
			tier = 3;
		}
		break;
	default:
		break;
	}
	tier += static_cast<int>(m_shoutRandom.genrand_u32() % 3) - 1;
	if (tier >= 3)
	{
		tier = 3;
	}
	else if (tier < 1)
	{
		tier = 0;
	}
	m_fruitGiftValue[pad] = tier;
	user->m_fruitMachineIndex = tier;

	std::vector<FruitMachineChallengeInfo*> challenges = FeGameDatabaseHelpers::GetValidWinFruitMachineChallenges(m_fruitGiftValue[pad]);
	if (m_fruitWinState[pad] == ::User::kFruitMachine_Gift)
	{
		// an award
		g_ASNProfile->m_fruitLuck = stFrontEndExposedGlobals::GetInstance()->m_chanceModifierAfterSomething;
		unsigned int awardTier = 3;
		if ((m_mode == eFrontEndMode_PartyPlay || m_mode == eFrontEndMode_Online) && user->m_fruitMachineIndex != 0xFF)
		{
			const int row = user->m_fruitMachineIndex;
			const float w0 = stFrontEndExposedGlobals::GetInstance()->m_challengeGiftChances[row][0];
			const float w1 = stFrontEndExposedGlobals::GetInstance()->m_challengeGiftChances[row][1];
			const float w2 = stFrontEndExposedGlobals::GetInstance()->m_challengeGiftChances[row][2];
			const float w3 = stFrontEndExposedGlobals::GetInstance()->m_challengeGiftChances[row][3];
			const unsigned int draw = m_shoutRandom.genrand_u32() % static_cast<unsigned int>(w3 + w2 + w1 + w0);
			const float value = static_cast<float>(draw);
			if (value < w3)
			{
				awardTier = 3;
			}
			else if (value < w3 + w2)
			{
				awardTier = 2;
			}
			else
			{
				awardTier = value < w3 + w2 + w1 ? 1u : 0u;
			}
			user->m_fruitMachineIndex = 0xFF;
		}
		else
		{
			const unsigned int draw = m_shoutRandom.genrand_u32() % static_cast<unsigned int>(stFrontEndExposedGlobals::GetInstance()->m_chance0Percentage + stFrontEndExposedGlobals::GetInstance()->m_chance1Percentage + stFrontEndExposedGlobals::GetInstance()->m_chance2Percentage + stFrontEndExposedGlobals::GetInstance()->m_chance3Percentage) + 1;
			if (draw <= static_cast<unsigned int>(stFrontEndExposedGlobals::GetInstance()->m_chance0Percentage))
			{
				awardTier = 0;
			}
			else if (draw <= static_cast<unsigned int>(stFrontEndExposedGlobals::GetInstance()->m_chance0Percentage + stFrontEndExposedGlobals::GetInstance()->m_chance1Percentage))
			{
				awardTier = 1;
			}
			else
			{
				const stFrontEndExposedGlobals* const tuning = stFrontEndExposedGlobals::GetInstance();
				if (draw <= static_cast<unsigned int>(tuning->m_chance2Percentage + (tuning->m_chance0Percentage + tuning->m_chance1Percentage)))
				{
					awardTier = 2;
				}
			}
		}
		std::vector<FruitMachineAwardInfo*> awards = FeGameDatabaseHelpers::GetValidWinFruitMachineAwards(pad, awardTier);
		const unsigned int count = static_cast<unsigned int>(awards.size());
		if (count == 0)
		{
			m_pFruitWinItem[pad] = 0;
			m_pFruitWinGift[pad] = 0;
			m_fruitWinState[pad] = ::User::kFruitMachine_None;
			m_fruitPadDone[pad] = 0;
		}
		else
		{
			m_pFruitWinItem[pad] = awards[m_shoutRandom.genrand_u32() % count];
			m_pFruitWinGift[pad] = 0;
			m_fruitReelTexture[pad] = m_shoutRandom.genrand_u32() & 7;
			if (spun == 0)
			{
				user->m_fruitMachineItem = m_pFruitWinItem[pad]->m_nameHash;
			}
		}
	}
	else if (m_fruitWinState[pad] == ::User::kFruitMachine_Challenge && !challenges.empty())
	{
		// a challenge gift
		g_ASNProfile->m_fruitLuck = stFrontEndExposedGlobals::GetInstance()->m_chanceModifierAfterSomething;
		m_pFruitWinItem[pad] = 0;
		m_pFruitWinGift[pad] = challenges[m_shoutRandom.genrand_u32() % static_cast<unsigned int>(challenges.size())];
		m_fruitReelTexture[pad] = m_shoutRandom.genrand_u32() & 7;
		if (spun == 0)
		{
			user->m_fruitMachineItem = m_pFruitWinGift[pad]->m_nameHash;
		}
		switch (m_fruitGiftValue[pad])
		{
		case 0:
			user->m_fruitMachineChallenge = m_pFruitWinGift[pad]->m_levels[0];
			break;
		case 1:
			user->m_fruitMachineChallenge = m_pFruitWinGift[pad]->m_levels[1];
			break;
		case 2:
			user->m_fruitMachineChallenge = m_pFruitWinGift[pad]->m_levels[2];
			break;
		case 3:
			user->m_fruitMachineChallenge = m_pFruitWinGift[pad]->m_levels[3];
			break;
		}
	}
	else
	{
		// no prize: the player is luckier next time
		m_fruitPadDone[pad] = 0;
		m_fruitWinState[pad] = ::User::kFruitMachine_None;
		float luck = g_ASNProfile->m_fruitLuck + stFrontEndExposedGlobals::GetInstance()->m_chanceModifierChangePerGame;
		if (stFrontEndExposedGlobals::GetInstance()->m_maxChanceModifier < luck)
		{
			luck = stFrontEndExposedGlobals::GetInstance()->m_maxChanceModifier;
		}
		g_ASNProfile->m_fruitLuck = luck;
		m_pFruitWinItem[pad] = 0;
		m_pFruitWinGift[pad] = 0;
		m_fruitReelTexture[pad] = 0;
		user->m_fruitMachineItem = 0;
		user->m_fruitMachineChallenge = 0;
		user->m_fruitMachineMode = ::User::kFruitMachineMode_None;
	}

	// the pay line symbols of a loss
	unsigned int line[3] = { 0, 0, 0 };
	const unsigned int seed = m_shoutRandom.genrand_u32();
	if (m_fruitPadDone[pad] == 0)
	{
		if (seed % 100 == 0xFFFFFFFFu)
		{
			line[0] = m_shoutRandom.genrand_u32() & 7;
			m_fruitPadFlags[pad] |= 1;
			line[1] = line[0];
			line[2] = line[0];
		}
		else
		{
			line[0] = m_shoutRandom.genrand_u32() & 7;
			line[1] = m_shoutRandom.genrand_u32() & 7;
			line[2] = m_shoutRandom.genrand_u32() & 7;
			if (line[0] == line[1] && line[0] == line[2])
			{
				line[2] = line[2] == 0 ? 7 : line[2] - 1;
			}
		}
	}
	else if (seed % 100 == 0xFFFFFFFFu)
	{
		m_fruitPadFlags[pad] |= 5;
	}

	// the strips: random symbols except the ones held from the last spin
	unsigned int strips[3 * kStrip];
	for (unsigned int reel = 0; reel < 3; ++reel)
	{
		for (unsigned int slot = 0; slot < kStrip; ++slot)
		{
			const unsigned int random = m_shoutRandom.genrand_u32();
			unsigned int symbol = random & 7;
			for (unsigned int record = 0; record < 3; ++record)
			{
				const unsigned int position = m_fruitHeld[pad][reel * 9 + record * 3 + 1];
				if (position != 0xFF && position == slot)
				{
					symbol = m_fruitHeld[pad][reel * 9 + record * 3 + 2];
					break;
				}
			}
			strips[reel * kStrip + slot] = symbol;
		}
	}
	if (m_fruitPadDone[pad] == 0)
	{
		if (!IsMainScreenMultiplayer() || m_fruitReelChoice[pad].m_reelSet == 1)
		{
			strips[13] = line[0];
			strips[27] = line[1];
			if ((m_fruitPadFlags[pad] & 1) == 0)
			{
				strips[46] = line[2];
			}
			else
			{
				strips[47] = line[2];
				if (strips[46] == 0)
				{
					strips[46] = 8;
				}
				else
				{
					strips[45] -= 1;
				}
			}
		}
		else
		{
			strips[14] = line[0];
			strips[33] = line[1];
			strips[54] = line[2];
			if (line[2] == strips[53])
			{
				strips[53] = strips[53] == 0 ? 7 : strips[53] - 1;
			}
		}
	}
	else
	{
		const unsigned int picture = m_fruitReelTexture[pad];
		if (!IsMainScreenMultiplayer() || m_fruitReelChoice[pad].m_reelSet == 1)
		{
			strips[13] = picture;
			strips[27] = picture;
			strips[46] = picture;
		}
		else
		{
			strips[14] = picture;
			strips[33] = picture;
			strips[54] = picture;
		}
	}
	// remember where this spin's pay line symbols stop
	for (unsigned int reel = 0; reel < 3; ++reel)
	{
		for (unsigned int slot = 0; slot < kStrip; ++slot)
		{
			for (unsigned int record = 0; record < 3; ++record)
			{
				if (stops[reel * 3 + record] == slot)
				{
					m_fruitHeld[pad][reel * 9 + record * 3 + 0] = reel;
					m_fruitHeld[pad][reel * 9 + record * 3 + 1] = lines[reel * 3 + record];
					m_fruitHeld[pad][reel * 9 + record * 3 + 2] = strips[reel * kStrip + slot];
				}
			}
		}
	}
	// the pictures
	static const char* const s_screens[2] = { "", "_DRC" };
	char name[128];
	for (unsigned int column = 1; column <= kStrip; ++column)
	{
		const int set = m_fruitReelChoice[pad].m_reelSet;
		if (!IsMainScreenMultiplayer() || set == 1)
		{
			const char* const screen = s_screens[set];
			sprintf_s(name, 100, "FRUIT_MACHINE%s\\PIC%d", screen, column);
			ToolSceneManager()->SetNewTexture(Hash(name), pictures[strips[column - 1]]);
			sprintf_s(name, 100, "FRUIT_MACHINE%s\\PIC%d_0", screen, column);
			ToolSceneManager()->SetNewTexture(Hash(name), pictures[strips[kStrip + column - 1]]);
			sprintf_s(name, 100, "FRUIT_MACHINE%s\\PIC%d_99", screen, column);
			ToolSceneManager()->SetNewTexture(Hash(name), pictures[strips[kStrip * 2 + column - 1]]);
		}
		else
		{
			for (unsigned int reel = 0; reel < 3; ++reel)
			{
				sprintf_s(name, 100, "FRUIT_MACHINE\\PIC%d_%d", static_cast<int>(reel - 2) + m_fruitReelChoice[pad].m_player * 3, column);
				ToolSceneManager()->SetNewTexture(Hash(name), pictures[strips[reel * kStrip + column - 1]]);
			}
		}
	}
}

// SetupFruitMachineReels lays the machine out for the party: alone, the single machine (the multiplayer pop ups
// hidden); with two or more players, every player's panel is hidden and the panels of the players on the TV (machine
// set 0) shown again, with the winner pop ups reset. If any pad slot holds a device of type 2 only those devices may
// play the machine (the device's flag). Every member then gets its reels, its coin counter and the button icons of
// its slot texts. SetupFruitMachineScene (re)starts the whole machine when its scene exists: clears every pad's
// machine state, picks each member's player panel (none for a device whose flag says so, or when playing alone),
// hides the name lists, sets the reels and the coin slots up, plays the machine's intro and the loading icon (or, in
// mode 2, the background gradient), and hands the touch / mouse helpers the machine's own area list with one area per
// member (the coin slot), then shows the button bar.
void cFrontEndManager::SetupFruitMachineReels()
{
	const unsigned int count = GetNumFruitmachinePlayers();
	if (IsMainScreenMultiplayer())
	{
		ToolSceneManager()->HideObject(Hash("FRUIT_MACHINE\\PLAYER1"), true);
		ToolSceneManager()->HideObject(Hash("FRUIT_MACHINE\\PLAYER2"), true);
		ToolSceneManager()->HideObject(Hash("FRUIT_MACHINE\\PLAYER3"), true);
		ToolSceneManager()->HideObject(Hash("FRUIT_MACHINE\\PLAYER4"), true);
		for (int player = 0; player < 4; ++player)
		{
			ToolSceneManager()->HideObject(FruitMachineHashes[0][kFruit_LoopGroupP1 + player], true);
			ToolSceneManager()->HideObject(FruitMachineHashes[0][kFruit_NoCoinsGroupP1 + player], true);
			ToolSceneManager()->HideObject(FruitMachineHashes[0][kFruit_YouWonGroupP1 + player], true);
			ToolSceneManager()->HideObject(FruitMachineHashes[0][kFruit_NotActiveP1 + player], true);
		}
		for (unsigned int i = 0; i <PartyManager::CountMemberNum(); ++i)
		{
			const unsigned int pad = PartyManager::GetPadIndexByCount(i);
			if (m_fruitReelChoice[pad].m_reelSet == 0 && m_fruitReelChoice[pad].m_player >= 0)
			{
				ToolSceneManager()->ShowObject(FruitMachineHashes[0][kFruit_Player1 + m_fruitReelChoice[pad].m_player - 1], true);
				ToolSceneManager()->ShowObject(FruitMachineHashes[0][kFruit_NotActive + m_fruitReelChoice[pad].m_player], true);
			}
		}
		ToolSceneManager()->ShowObject(Hash("FRUIT_MACHINE\\MULTIPLAYER_WINNER_POP_UPS"), true);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("FRUIT_MACHINE\\MULTIPLAYER_WINNER_POP_UPS"),
			Hash("WINNERPOPUP_OFF"), Hash("WINNERPOPUP_OFF"), PLAYBACK_LINEAR, true);
		ToolSceneManager()->HideObject(FruitMachineHashes[0][kFruit_WinnerPopup + 1 * 5], true);  // 0x00BC7CD0: the win pop up of each player
		ToolSceneManager()->HideObject(FruitMachineHashes[0][kFruit_WinnerPopup + 2 * 5], true);  // 0x00BC7CE4
		ToolSceneManager()->HideObject(FruitMachineHashes[0][kFruit_WinnerPopup + 3 * 5], true);  // 0x00BC7CF8
		ToolSceneManager()->HideObject(FruitMachineHashes[0][kFruit_WinnerPopup + 4 * 5], true);  // 0x00BC7D0C
	}
	else
	{
		ToolSceneManager()->HideObject(Hash("FRUIT_MACHINE\\MULTIPLAYER_WINNER_POP_UPS"), true);
	}

	// when type 2 devices are plugged in, only they play the machine
	int restricted = 0;
	for (unsigned int slot = 0; slot < 4; ++slot)
	{
		SlInputDevice* const device = g_InputDevicesByPad[slot];
		if (device != 0 && device->GetType() == SlInputDeviceType_Keyboard)
		{
			restricted = 1;
			static_cast<SlGamepadMenu_Platform*>(device)->m_subPadActive[1] = 1;
		}
	}
	if (restricted)
	{
		for (unsigned int slot = 0; slot < 4; ++slot)
		{
			SlInputDevice* const device = g_InputDevicesByPad[slot];
			if (device != 0 && device->GetType() != SlInputDeviceType_Keyboard)
			{
				static_cast<SlGamepadMenu_Platform*>(device)->m_subPadActive[1] = 0;
			}
		}
	}

	for (unsigned int i = 0; i < count; ++i)
	{
		const unsigned int pad = PartyManager::GetPadIndexByCount(i);
		SetupFruitMachineReelsForSinglePlayer(pad, 1);
		sprintf_s(m_pFruitTexts[pad * 2]->m_pBuffer, 64, "%02d", g_ASNProfile->m_experience);
		ToolSceneManager()->ChangeTextObjectString(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_SpCoinCountText +
			(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], m_pFruitTexts[pad * 2]);
		SlGamepad* const gamepad = static_cast<SlGamepad*>(SlInput::GetInputDevice(pad));
		if (gamepad != 0)
		{
			// the player's hash row read once, before both remaps; name guessed
			const unsigned int* const hashes = &FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player];
			ms_pSE_RTTI_SINGLETON->m_pButtonBar->RemapTextObjButtons(hashes[kFruit_SpButton], 0, gamepad, 0, false);
			ms_pSE_RTTI_SINGLETON->m_pButtonBar->RemapTextObjButtons(hashes[kFruit_LoopPressString], 0, gamepad, 0, false);
		}
	}
}

int cFrontEndManager::SetupFruitMachineScene()
{
	for (unsigned int pad = 0; pad < 5; ++pad)
	{
		m_fruitWinState[pad] = ::User::kFruitMachine_None;
	}
	if (ToolSceneManager()->IsSceneCreated(Hash("FRUIT_MACHINE")) == 0)
	{
		return 0;
	}
	for (unsigned int pad = 0; pad < 5; ++pad)
	{
		m_fruitPadState[pad] = kFruitPad_Intro;
		m_fruitPadDone[pad] = 0;
		m_fruitReelTexture[pad] = 0;
		m_fruitPadFlags[pad] = 0;
		m_fruitReelMotion[pad].m_position = 0.0f;
		m_fruitReelMotion[pad].m_speed = stFrontEndExposedGlobals::GetInstance()->m_startSpeed;
		float* const hold = m_fruitReelHold[pad].m_v;
		hold[2] = 0.0f;
		hold[0] = 0.0f;
		hold[1] = 0.0f;
		m_fruitReelChoice[pad].m_reelSet = 0;
		m_fruitReelChoice[pad].m_player = -1;
		for (unsigned int i = 0; i < 27; ++i)
		{
			m_fruitHeld[pad][i] = 0xFF;
		}
	}
	const unsigned int count = GetNumFruitmachinePlayers();
	SecondaryScreenManager* const secondary = SecondaryScreenManager::ms_pSE_RTTI_SINGLETON;
	secondary->SetClone(1);
	if (IsMainScreenMultiplayer())
	{
		ToolSceneManager()->HideObject(FruitMachineHashes[0][kFruit_SinglePlayer], true);
		ToolSceneManager()->ShowObject(FruitMachineHashes[0][kFruit_MultiPlayer], true);
		ToolSceneManager()->HideObject(Hash("MULTIPLAYER_WINNER_POP_UPS"), true);
		ToolSceneManager()->HideObject(Hash("MULTIPLAYER_WARNING_POP_UPS"), true);
	}
	else
	{
		ToolSceneManager()->ShowObject(FruitMachineHashes[0][kFruit_SinglePlayer], true);
		ToolSceneManager()->HideObject(FruitMachineHashes[0][kFruit_MultiPlayer], true);
	}
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetClone(1);
	for (unsigned int i = 0; i < count; ++i)
	{
		const unsigned int pad = PartyManager::GetPadIndexByCount(i);
		SlInputDevice* const device = SlInput::GetInputDevice(pad);
		if (device == 0 || static_cast<SlGamepad*>(device)->IsViewport() == 0)
		{
			m_fruitReelChoice[pad].m_player = IsMainScreenMultiplayer() ? static_cast<int>(pad + 1) : -1;
		}
		else
		{
			m_fruitReelChoice[pad].m_player = -1;
		}
		m_fruitReelChoice[pad].m_reelSet = 0;
	}
	ToolSceneManager()->HideObject(FruitMachineHashes[1][kFruit_MainGroup], true);
	char name[50];
	for (unsigned int i = 1; i < 11; ++i)
	{
		sprintf_s(name, sizeof(name), "FRUIT_MACHINE\\NAMETEXT%d", i);
		ToolSceneManager()->HideObject(Hash(name), true);
		sprintf_s(name, sizeof(name), "FRUIT_MACHINE\\LISTNAME%d", i);
		ToolSceneManager()->HideObject(Hash(name), true);
		sprintf_s(name, sizeof(name), "FRUIT_MACHINE\\LISTNAME%d_ICON", i);
		ToolSceneManager()->HideObject(Hash(name), true);
	}
	SetupFruitMachineReels();
	m_fruitTimer = 0.0f;
	for (unsigned int i = 0; i < count; ++i)
	{
		OverrideFruitMachineDetails(PartyManager::GetPadIndexByCount(i), false);
	}
	cFrontEndScene::PlaySound(cFrontEndScene::kSound_FruitMachineAppear, OutputRouting_Main);
	ToolSceneManager()->PlayObjectAnimByHash(FruitMachineHashes[0][kFruit_MainGroup], Hash("OFF"), Hash("ON"),
		PLAYBACK_LINEAR, true);
	if (m_mode != eFrontEndMode_WorldTour)
	{
		ToolSceneManager()->ShowObject(Hash("FRUIT_MACHINE_LOADING_ICON\\MAINGROUP"), true);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("FRUIT_MACHINE_LOADING_ICON\\MAINGROUP"), Hash("OFF"),
			Hash("ON"), PLAYBACK_LINEAR, false);
		ToolSceneManager()->HideObject(FruitMachineHashes[0][kFruit_LoadingIconGroupMulti - (IsMainScreenMultiplayer() ? 2 : 0)], true);
		ToolSceneManager()->ShowObject(FruitMachineHashes[0][kFruit_LoadingIconGroup + (IsMainScreenMultiplayer() ? 2 : 0)], true);
		ToolSceneManager()->HideObject(FruitMachineHashes[0][kFruit_LoadingSearchingTextMulti - (IsMainScreenMultiplayer() ? 2 : 0)], true);
		ToolSceneManager()->ShowObject(FruitMachineHashes[0][kFruit_LoadingSearchingText + (IsMainScreenMultiplayer() ? 2 : 0)], true);
		const unsigned int loading = kFruit_LoadingIconGroup + (IsMainScreenMultiplayer() ? 2 : 0);
		ToolSceneManager()->PlayObjectAnimByHash(FruitMachineHashes[0][loading], Hash("LOOP_START"),
			Hash("LOOP_START"), Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
	}
	else
	{
		ToolSceneManager()->HideObject(Hash("FRUIT_MACHINE_LOADING_ICON\\MAINGROUP"), true);
		ToolSceneManager()->HideObject(Hash("FRUIT_MACHINE_LOADING_ICON_DRC\\MAINGROUP"), true);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("FRUIT_MACHINE\\GRAD_BKG"), Hash("KEYFRAME_0"),
			Hash("KEYFRAME_4"), PLAYBACK_LINEAR, true);
	}

	// the machine's own touch / mouse areas: one per member (its coin slot)
	SlInput::SetFocusChannel(1);
	cTouchAreaList* const areas = &m_fruitAreaList;
	g_UsePadSlots = 1;
	areas->Clear();
	for (unsigned int i = 0; i < GetNumFruitmachinePlayers(); ++i)
	{
		const unsigned int pad = PartyManager::GetPadIndexByCount(i);
		areas->AddArea(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_PointerSingle +
			(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], pad, ::cTouchMenuArea::AreaType_Touch,
			TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	}
	m_mouseHelper.m_pListener = &m_fruitCallback;
	m_mouseHelper.m_pAreas = areas;
	m_mouseHelper.SetDefaultMouse();
	m_touchHelper.m_pListener = &m_fruitCallback;
	m_touchHelper.SetDefaultPadAndTracker();
	m_touchHelper.m_pAreas = areas;
	m_touchHelper.m_pTracker = &m_touchTracker;
	m_touchHelper.Start();
	m_pButtonBar->TriggerOn(false, false, true, true, 0, areas);
	m_fruitMachineActive = 1;
	return 1;
}

// the per frame update of the token fruit machine shown after a race (or in the front end's mode 2,
// the attract / party machine with announcer shouts). Each party member's pad has a machine state:
// 0  waiting for the machine's intro and coin counter animations, then shows its details (1)
// 1  waiting for a coin (button bit 0x20): with enough tokens one is paid (all players' counters update, players who can
// no longer pay are greyed) and the reels start (2); without, the counter shakes. After 10 s (or without tokens) outside
// mode 2 it ends (7); in mode 2 bit 0x40 ends every machine once all are idle.
// 2  waiting for the coin animation, then sets the reels up and spins them (3)
// 3  the reels spin; the third reel of a two-reel machine (flag 8) is animated by hand: a spring that bounces between two
// limits (flags 0x10 / 0x20 = moving down / up, 0x40 = settling, 0x80 = holding for a while), using the exposed tuning
// globals; when the three reel animations have finished, the result is shown (4)
// 4  shows the prize (a reel item, win state 2, or a gift with a value), the winner pop up and its loop; without a result
// the machine goes back to 0 (5)
// 5  waits 5 s (mode 2) or 3 s / a button, or restarts while more coins can be played (6, 7, 0)
// 6  waits for the pop ups to finish and hides them (7 or 0)
// 7  done: stops the touch / mouse menu helpers
// The machine's scene objects are hashes in a table: 0x1E8 bytes per machine set (0 the TV, 1 the DRC screen), with per
// player entries (player 1 .. 4, -1 single player) at fixed offsets. Many paths of state 3 leave the whole update at
// once (the other pads wait a frame). The random shouts use a xorshift seed.
void cFrontEndManager::FruitMachineHandler()
{
	m_fruitTimer += SeClockManager::ms_pSE_RTTI_SINGLETON->m_time;
	const unsigned int count = PartyManager::IsInitialised() ? PartyManager::CountMemberNum() : 0;
	const int mode = m_mode;
	if (mode != eFrontEndMode_WorldTour)
	{
		UpdateControllers(m_controllerPad, true);
		m_mouseHelper.Update(1);
		m_touchHelper.Update(true);
		m_pMouseCursor->Update();
	}

	for (unsigned int member = 0; member < count; ++member)
	{
		const unsigned int pad = PartyManager::GetPadIndexByCount(member);
		switch (m_fruitPadState[pad])
		{
		case kFruitPad_Intro:
			if (ToolSceneManager()->IsObjectAnimFinished(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_MainGroup]) != 0)
			{
				if (ToolSceneManager()->IsObjectAnimFinished(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_SpCoinSlot +
					(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)]) != 0)
				{
					m_fruitPadState[pad] = kFruitPad_Ready;
					OverrideFruitMachineDetails(pad, true);
				}
			}
			break;

		case kFruitPad_Ready:
		{
			cASNProfile* const profile = g_ASNProfile;
			if (m_mode != eFrontEndMode_WorldTour && GameDataLoader::IsLoadingFinished() != 0 && (m_fruitTimer >= 10.0f || g_ASNProfile == 0 || g_ASNProfile->m_experience < stFrontEndExposedGlobals::GetInstance()->m_tokenCost))
			{
				m_fruitPadState[pad] = kFruitPad_Leave;
				break;
			}
			const unsigned int buttons = m_controllerState[pad];
			if ((buttons & Button_Cancel) != 0 && m_mode == eFrontEndMode_WorldTour)
			{
				// ends every machine once none is playing
				bool allIdle = true;
				for (unsigned int i = 0; i < count; ++i)
				{
					const int state = static_cast<int>(m_fruitPadState[PartyManager::GetPadIndexByCount(i)]);
					if (state < kFruitPad_Intro || (state > kFruitPad_Ready && state != kFruitPad_Leave))
					{
						allIdle = false;
					}
				}
				if (allIdle == true)
				{
					for (unsigned int i = 0; i < count; ++i)
					{
						m_fruitPadState[PartyManager::GetPadIndexByCount(i)] = kFruitPad_Leave;
					}
				}
				break;
			}
			if ((buttons & Button_Accept) == 0)
			{
				break;
			}
			const unsigned int cost = stFrontEndExposedGlobals::GetInstance()->m_tokenCost;
			if (profile->m_experience >= cost)
			{
				ToolSceneManager()->HideObject(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_LoopGroup +
					(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], true);
				ToolSceneManager()->ShowObject(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_NotActive +
					(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], true);
				ToolSceneManager()->ShowObject(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_SpButton +
					(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], true);
				cASNProfile* const payer = g_ASNProfile;
				payer->m_experience -= stFrontEndExposedGlobals::GetInstance()->m_tokenCost;
				for (unsigned int i = 0; i <PartyManager::CountMemberNum(); ++i)
				{
					const unsigned int other = PartyManager::GetPadIndexByCount(i);
					CSizedStringGen* const text = m_pFruitTexts[other * 2];
					sprintf_s(text->m_pBuffer, 64, "%02d", g_ASNProfile->m_experience);
					ToolSceneManager()->ChangeTextObjectString(FruitMachineHashes[m_fruitReelChoice[other].m_reelSet][kFruit_SpCoinCountText + (m_fruitReelChoice[other].m_player <= 0 ? 0 : m_fruitReelChoice[other].m_player)], m_pFruitTexts[other * 2]);
					if (g_ASNProfile->m_experience < stFrontEndExposedGlobals::GetInstance()->m_tokenCost &&
						static_cast<int>(m_fruitPadState[other]) <= kFruitPad_Ready && other != pad)
					{
						// this player can no longer pay
						ToolSceneManager()->ShowObject(FruitMachineHashes[m_fruitReelChoice[other].m_reelSet][kFruit_NoCoinsGroup +
							(m_fruitReelChoice[other].m_player <= 0 ? 0 : m_fruitReelChoice[other].m_player)], true);
						ToolSceneManager()->HideObject(FruitMachineHashes[m_fruitReelChoice[other].m_reelSet][kFruit_LoopGroup +
							(m_fruitReelChoice[other].m_player <= 0 ? 0 : m_fruitReelChoice[other].m_player)], true);
						ToolSceneManager()->PlayObjectAnimByHash(FruitMachineHashes[m_fruitReelChoice[other].m_reelSet][kFruit_SpCoinSlot +
							(m_fruitReelChoice[other].m_player <= 0 ? 0 : m_fruitReelChoice[other].m_player)],
							Hash("COIN_COUNT_ANIM_START"), Hash("COIN_COUNT_ANIM_START"), PLAYBACK_LINEAR, true);
						ToolSceneManager()->HideObject(FruitMachineHashes[m_fruitReelChoice[other].m_reelSet][kFruit_SpButton +
							(m_fruitReelChoice[other].m_player <= 0 ? 0 : m_fruitReelChoice[other].m_player)], true);
						ToolSceneManager()->HideObject(FruitMachineHashes[m_fruitReelChoice[other].m_reelSet][kFruit_SpCoinPlaceholderLarge + (m_fruitReelChoice[other].m_player <= 0 ? 0 : m_fruitReelChoice[other].m_player)], true);
					}
				}
				ToolSceneManager()->HideObject(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_YouWonText +
					(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], true);
				ToolSceneManager()->PlayObjectAnimByHash(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_SpCoinSlot +
					(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], Hash("COIN_ANIM_START"),
					Hash("COIN_COUNT_ANIM_START"), PLAYBACK_LINEAR, true);
				m_fruitPadState[pad] = kFruitPad_Coin;
				cFrontEndScene::PlaySound(cFrontEndScene::kSound_Coin, OutputRouting_Main);
			}
			else
			{
				// no tokens: the counter shakes
				cFrontEndScene::PlaySound(cFrontEndScene::kSound_FruitMachineLose, OutputRouting_Main);
				if (m_mode == eFrontEndMode_WorldTour)
				{
					switch (static_cast<char>(static_cast<char>(m_shoutRandom.genrand_u32()) % 3))
					{
					case 0:
						Announcer::PlayAnnouncerShout(HASH_TooBad_NoCoins, 0, 250, 2000);
						break;
					case 1:
						Announcer::PlayAnnouncerShout(HASH_Coins_Prizes, 0, 250, 2000);
						break;
					default:
						Announcer::PlayAnnouncerShout(HASH_CollectCoins, 0, 250, 2000);
						break;
					}
				}
				ToolSceneManager()->PlayObjectAnimByHash(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_SpCoinSlot +
					(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], Hash("COIN_COUNT_ANIM_START"),
					Hash("COIN_COUNT_ANIM_END"), PLAYBACK_LINEAR, true);
				m_fruitPadState[pad] = kFruitPad_Intro;
			}
			break;
		}

		case kFruitPad_Coin:
			if (ToolSceneManager()->IsObjectAnimFinished(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_SpCoinSlot +
				(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)]) != 0)
			{
				cFrontEndScene::PlaySound(cFrontEndScene::kSound_FruitMachineSpin, OutputRouting_Main);
				if (m_mode == eFrontEndMode_WorldTour)
				{
					Announcer::PlayAnnouncerShout(HASH_Spin, 0, 250, 2000);
				}
				SetupFruitMachineReelsForSinglePlayer(pad, 0);
				SpinReels(pad);
				m_fruitPadState[pad] = kFruitPad_Spin;
			}
			break;

		case kFruitPad_Spin:
		{
			static const char* const s_screens[2] = { "", "_DRC" };
			static const char* const s_players[5] = { "", "P1_", "P2_", "P3_", "P4_" };
			const bool single = count == 1 || m_fruitReelChoice[pad].m_player == -1;
			const char* const player = s_players[single ? 0 : m_fruitReelChoice[pad].m_player];
			const char* const screen = s_screens[m_fruitReelChoice[pad].m_reelSet];
			char name[64];
			sprintf_s(name, sizeof(name), "FRUIT_MACHINE%s\\%sREEL_3", screen, player);
			const unsigned int reel3 = Hash(name);
			sprintf_s(name, sizeof(name), "FRUIT_MACHINE%s\\%sREEL_2", screen, player);
			const unsigned int reel2 = Hash(name);
			sprintf_s(name, sizeof(name), "FRUIT_MACHINE%s\\%sREEL_1", screen, player);
			const unsigned int reel1 = Hash(name);
			const char* const animPlayer = single ? "SP1_" : player;
			sprintf_s(name, sizeof(name), "%sREEL3_ON_START", animPlayer);
			const unsigned int start = Hash(name);
			sprintf_s(name, sizeof(name), "%sREEL3_ON_END", animPlayer);
			const unsigned int end = Hash(name);

			float dt = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
			m_fruitReelHold[pad].m_v[1] += dt;
			stFrontEndExposedGlobals* const globals = stFrontEndExposedGlobals::GetInstance();
			const float minSpeed = static_cast<float>(pow(static_cast<double>(globals->m_speedLossPercentPerBounce),
				static_cast<double>(static_cast<float>(globals->m_amountOfBounces)))) *
				globals->m_speed + 9e-07f;
			unsigned char& flags = m_fruitPadFlags[pad];
			float& position = m_fruitReelMotion[pad].m_position;
			float& speed = m_fruitReelMotion[pad].m_speed;

			if ((flags & 8) != 0 && (flags & 0x80) == 0)
			{
				// the hand animated third reel (not in the original: held by the draw group between the ticks, ST_FramePositions.h)
				SumoToolFrame_HoldBetween(reel3, start, end, position);
				const float next = dt * speed + position;
				position = next;
				if ((flags & 0x30) != 0)
				{
					if ((flags & 0x10) != 0)
					{
						// moving down
						float limit = (flags & 4) != 0 ? 1.0f - globals->m_shakeAmount * 2.0f : kReelRest - globals->m_shakeAmount;
						if (globals->m_enableJump != 0)
						{
							limit = (flags & 4) != 0 ? globals->m_shakeAmount + globals->m_percentOfAnimationToJumpFromWin : 1.0f - globals->m_shakeAmount * 2.0f;
						}
						if (next <= limit)
						{
							// bounce off the limit
							position = limit;
							speed = -globals->m_speedLossPercentPerBounce * speed;
							if (!(SlAbs(speed) >= minSpeed))
							{
								flags |= 0x40;
								if (globals->m_enableJump != 0)
								{
									flags |= 0x80;
									float* const hold = m_fruitReelHold[pad].m_v;
									const float wait = globals->m_timeToWaitBeforeJump;
									hold[2] = wait;
									hold[0] = wait;
									hold[1] = 0.0f;
								}
								SumoToolFrame_HoldBetween(reel3, start, end, position);
								flags ^= 0x10;
							}
							else
							{
								flags |= 0x20;
								flags ^= 0x10;
							}
						}
					}
					else
					{
						// moving up
						float limit = (flags & 4) != 0 ? 1.0f : globals->m_shakeAmount + kReelRest;
						if (globals->m_enableJump != 0)
						{
							limit = (flags & 4) != 0 ? globals->m_shakeAmount + globals->m_percentOfAnimationToJumpFromWin : 1.0f;
						}
						if (limit <= next)
						{
							// bounce off the limit
							position = limit;
							speed = -globals->m_speedLossPercentPerBounce * speed;
							if (SlAbs(speed) >= minSpeed)
							{
								flags |= 0x10;
								flags ^= 0x20;
							}
							else
							{
								flags |= 0x40;
								if (globals->m_enableJump != 0)
								{
									flags |= 0x80;
									float* const hold = m_fruitReelHold[pad].m_v;
									const float wait = globals->m_timeToWaitBeforeJump;
									hold[2] = wait;
									hold[0] = wait;
									hold[1] = 0.0f;
								}
								SumoToolFrame_HoldBetween(reel3, start, end, position);
								flags ^= 0x20;
							}
						}
					}
					return;
				}
				if ((flags & 0x40) != 0)
				{
					// settling on the rest position
					float target;
					if ((flags & 4) != 0)
					{
						if (!((speed > 0.0f && next >= 1.0f) || (speed < 0.0f && next <= 1.0f)))
						{
							return;
						}
						target = 1.0f;
					}
					else
					{
						if (globals->m_enableJump != 0)
						{
							if (!(next <= globals->m_percentOfAnimationToJumpToOnLose || (speed < 0.0f && position <= kReelRest)))
							{
								return;
							}
							target = globals->m_percentOfAnimationToJumpToOnLose;
						}
						else
						{
							if (!((speed > 0.0f && next >= kReelRest) || (speed < 0.0f && position <= kReelRest)))
							{
								return;
							}
							target = kReelRest;
						}
					}
					position = target;
					speed = 0.0f;
					flags = static_cast<unsigned char>((flags ^ 8) | 0x80);
					float* const hold = m_fruitReelHold[pad].m_v;
					const float delay = globals->m_postAnimationDelay;
					hold[2] = delay;
					hold[0] = delay;
					hold[1] = 0.0f;
					SumoToolFrame_HoldBetween(reel3, start, end, position);
					return;
				}
				// still spinning: slow down until the reel reaches its stop
				const unsigned char threeReels = static_cast<unsigned char>(flags & 4);
				const int jump = globals->m_enableJump;
				float stop;
				if (threeReels != 0 && jump != 0 && next >= globals->m_percentOfAnimationToJumpFromWin)
				{
					stop = globals->m_percentOfAnimationToJumpFromWin;
				}
				else if (threeReels != 0 && jump == 0 && next >= 1.0f)
				{
					stop = 1.0f;
				}
				else if (threeReels == 0 && next >= 1.0f && jump != 0)
				{
					stop = 1.0f;
				}
				else if (threeReels == 0 && next >= kReelRest && jump == 0)
				{
					stop = kReelRest;
				}
				else
				{
					if (dt == 0.0f)
					{
						dt = 9e-07f;
					}
					const float drag = threeReels != 0 ? globals->m_fallOffOnWin : globals->m_fallOffOnLose;
					speed = speed - drag * dt * speed;
					if (speed > 0.0f)
					{
						speed = SlMax(globals->m_minFallOff, speed);
					}
					else
					{
						const float least = -globals->m_minFallOff;
						speed = SlMax(least, speed);
					}
					return;
				}
				position = stop;
				speed = -globals->m_speed;
				flags |= 0x10;
				return;
			}
			if ((flags & 0x80) != 0)
			{
				// holding on the result
				const float* const hold = m_fruitReelHold[pad].m_v;
				if (hold[1] >= hold[2])
				{
					flags ^= 0x80;
					if (globals->m_enableJump != 0)
					{
						speed = (flags & 4) != 0 ? globals->m_speedOfJumpOnWin : globals->m_speedOfJumpOnLose;
					}
				}
				return;
			}
			if (ToolSceneManager()->IsObjectAnimFinished(reel3) != 0)
			{
				if (ToolSceneManager()->IsObjectAnimFinished(reel2) != 0)
				{
					if (ToolSceneManager()->IsObjectAnimFinished(reel1) != 0)
					{
						cFrontEndScene::StopSound(cFrontEndScene::kSound_FruitMachineSpin, OutputRouting_Main);
						cFrontEndScene::PlaySound(cFrontEndScene::kSound_FruitMachineStop01, OutputRouting_Main);
						if (m_mode == eFrontEndMode_WorldTour)
						{
							Announcer::PlayAnnouncerShout(HASH_Stop_Reels, 0, 0, 2000);
						}
						m_fruitPadState[pad] = kFruitPad_Stopped;
					}
				}
			}
			break;
		}

		case kFruitPad_Stopped:
			if (m_fruitPadDone[pad] != 0)
			{
				::User* const user = GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetOrAddUser(pad);
				user->m_fruitMachineMode = m_mode;
				ToolSceneManager()->ChangeTextObjectString(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_WinnerText +
					(m_fruitReelChoice[pad].m_player != -1 ? m_fruitReelChoice[pad].m_player * 5 : 0)], Hash("TITLE_YOU_WON"));
				if (m_fruitWinState[pad] == ::User::kFruitMachine_Gift)
				{
					// a reel item
					Hash("Reel1.tga");
					Hash("Reel2.tga");
					Hash("Reel3.tga");
					Hash("Reel4.tga");
					Hash("Reel5.tga");
					Hash("Reel6.tga");
					Hash("Reel7.tga");
					Hash("Reel8.tga");
					const FruitMachineAwardInfo* const item = m_pFruitWinItem[pad];
					ToolSceneManager()->ChangeTextObjectString(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_WinnerText +
						(m_fruitReelChoice[pad].m_player != -1 ? m_fruitReelChoice[pad].m_player * 5 : 0)], item->m_titleHash);
					ToolSceneManager()->SetNewTexture(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_WinnerPopupIcon +
						(m_fruitReelChoice[pad].m_player != -1 ? m_fruitReelChoice[pad].m_player * 5 : 0)],
						m_pFruitWinItem[pad]->m_iconHash);
					ToolSceneManager()->ChangeTextObjectString(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_WinnerPopupText +
						(m_fruitReelChoice[pad].m_player != -1 ? m_fruitReelChoice[pad].m_player * 5 : 0)],
						m_pFruitWinItem[pad]->m_nameHash);
					if (m_mode == eFrontEndMode_WorldTour)
					{
						switch (m_pFruitWinItem[pad]->m_chance)
						{
						case 0:
							Announcer::PlayAnnouncerShout(HASH_NotBad, 0, 750, 2000);
							break;
						case 1:
							Announcer::PlayAnnouncerShout(HASH_Prize, 0, 750, 2000);
							break;
						case 2:
							Announcer::PlayAnnouncerShout(HASH_Reels_Fortune, 0, 750, 2000);
							break;
						case 3:
							Announcer::PlayAnnouncerShout(HASH_Star_Prize, 0, 750, 2000);
							break;
						}
					}
				}
				else if (m_pFruitWinGift[pad] != 0)
				{
					// a gift: its text with the value put in for {n}
					SceneManager* const scenes = ToolSceneManager();
					const FruitMachineChallengeInfo* const gift = m_pFruitWinGift[pad];
					const unsigned int textId = gift->m_nameHash;
					SlStringT<char> text(scenes->GetTextString(Hash("FRUIT_MACHINE"), textId));
					char value[8];  // (left unset for other values)
					switch (m_fruitGiftValue[pad])
					{
					case 0:
						sprintf_s(value, sizeof(value), "%d", m_pFruitWinGift[pad]->m_levels[0]);
						break;
					case 1:
						sprintf_s(value, sizeof(value), "%d", m_pFruitWinGift[pad]->m_levels[1]);
						break;
					case 2:
						sprintf_s(value, sizeof(value), "%d", m_pFruitWinGift[pad]->m_levels[2]);
						break;
					case 3:
						sprintf_s(value, sizeof(value), "%d", m_pFruitWinGift[pad]->m_levels[3]);
						break;
					}
					text.Replace("{n}", value);
					strcpy_s(m_pGiftText->m_pBuffer, 256, text.AsChar());
					unsigned int reels[8];
					reels[0] = Hash("Reel1.tga");
					reels[1] = Hash("Reel2.tga");
					reels[2] = Hash("Reel3.tga");
					reels[3] = Hash("Reel4.tga");
					reels[4] = Hash("Reel5.tga");
					reels[5] = Hash("Reel6.tga");
					reels[6] = Hash("Reel7.tga");
					reels[7] = Hash("Reel8.tga");
					ToolSceneManager()->SetNewTexture(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_WinnerPopupIcon +
						(m_fruitReelChoice[pad].m_player != -1 ? m_fruitReelChoice[pad].m_player * 5 : 0)], reels[m_fruitReelTexture[pad]]);
					ToolSceneManager()->ChangeTextObjectString(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_WinnerPopupText +
						(m_fruitReelChoice[pad].m_player != -1 ? m_fruitReelChoice[pad].m_player * 5 : 0)], m_pGiftText);
					if (m_mode == eFrontEndMode_WorldTour)
					{
						Announcer::PlayAnnouncerShout(HASH_Challenge, 0, 750, 2000);
					}
				}
				ToolSceneManager()->ShowObject(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_WinnerPopup +
					(m_fruitReelChoice[pad].m_player != -1 ? m_fruitReelChoice[pad].m_player * 5 : 0)], true);
				ToolSceneManager()->ChangeTextObjectString(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_YouWonText +
					(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], Hash("WINNER"));
				ToolSceneManager()->PlayObjectAnimByHash(Hash("FRUIT_MACHINE\\MULTIPLAYER_WINNER_POP_UPS"),
					Hash("WINNERPOPUP_OFF"), Hash("WINNERPOPUP_OFF"), PLAYBACK_LINEAR, false);
				ToolSceneManager()->PlayObjectAnimByHash(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_WinnerPopup +
					(m_fruitReelChoice[pad].m_player != -1 ? m_fruitReelChoice[pad].m_player * 5 : 0)], Hash("WINNERPOPUP_OFF"),
					Hash("WINNERPOPUP_ON"), PLAYBACK_LINEAR, true);
				ToolSceneManager()->HideObject(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_NotActive +
					(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], true);
				ToolSceneManager()->ShowObject(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_YouWonGroup +
					(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], true);
				ToolSceneManager()->PlayObjectAnimByHash(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_YouWonGroup +
					(m_fruitReelChoice[pad].m_player <= 0 ? 0 : m_fruitReelChoice[pad].m_player)], Hash("LOOP_START"), Hash("LOOP_START"),
					Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
				m_fruitPadState[pad] = kFruitPad_Prize;
				cFrontEndScene::PlaySound(cFrontEndScene::kSound_FruitMachineWin, OutputRouting_Main);
				if (m_mode == eFrontEndMode_WorldTour)
				{
					unsigned int shout;
					switch (static_cast<char>(static_cast<char>(m_shoutRandom.genrand_u32()) % 3))
					{
					case 0:
						shout = HASH_YouWin;
						break;
					case 1:
						shout = HASH_Winner;
						break;
					default:
						shout = HASH_Spin_Win;
						break;
					}
					Announcer::PlayAnnouncerShout(shout, 0, 250, 2000);
				}
			}
			else
			{
				m_fruitPadState[pad] = kFruitPad_Intro;
				cFrontEndScene::PlaySound(cFrontEndScene::kSound_FruitMachineLose, OutputRouting_Main);
				if (m_mode == eFrontEndMode_WorldTour)
				{
					Announcer::PlayAnnouncerShout(g_ASNProfile->m_experience > 0 ? HASH_Spin_Again : HASH_CollectCoins, 0, 250, 2000);
				}
			}
			m_fruitStateTimer = 0.0f;
			break;

		case kFruitPad_Prize:
		{
			const float timer = SeClockManager::ms_pSE_RTTI_SINGLETON->m_time + m_fruitStateTimer;
			m_fruitStateTimer = timer;
			const unsigned int pressed = m_controllerState[pad] >> 5;
			if (m_mode == eFrontEndMode_WorldTour)
			{
				if ((pressed & 1) != 0 || timer >= 5.0f)
				{
					m_fruitPadState[pad] = kFruitPad_Popup;
				}
			}
			else if ((GameDataLoader::IsLoadingFinished() == 0 || !(m_fruitTimer >= 10.0f || g_ASNProfile == 0 || g_ASNProfile->m_experience < stFrontEndExposedGlobals::GetInstance()->m_tokenCost)) && m_fruitPadDone[pad] == 0)
			{
				m_fruitPadState[pad] = kFruitPad_Intro;
			}
			else if (m_fruitStateTimer >= 3.0f || (pressed & 1) != 0)
			{
				m_fruitPadState[pad] = kFruitPad_Leave;
			}
			break;
		}

		case kFruitPad_Popup:
			if (ToolSceneManager()->IsObjectAnimFinished(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_WarningPopup +
				(m_fruitReelChoice[pad].m_player != -1 ? m_fruitReelChoice[pad].m_player : 0)]) != 0)
			{
				if (ToolSceneManager()->IsObjectAnimFinished(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_WinnerPopup +
					(m_fruitReelChoice[pad].m_player != -1 ? m_fruitReelChoice[pad].m_player * 3 : 0)]) != 0)
				{
					ToolSceneManager()->HideObject(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_WarningPopup +
						(m_fruitReelChoice[pad].m_player != -1 ? m_fruitReelChoice[pad].m_player : 0)], true);
					ToolSceneManager()->HideObject(FruitMachineHashes[m_fruitReelChoice[pad].m_reelSet][kFruit_WinnerPopup +
						(m_fruitReelChoice[pad].m_player != -1 ? m_fruitReelChoice[pad].m_player * 3 : 0)], true);
					if ((m_mode == eFrontEndMode_WorldTour || GameDataLoader::IsLoadingFinished() == 0) &&
						m_fruitPadDone[pad] == 0)
					{
						m_fruitPadState[pad] = kFruitPad_Intro;
					}
					else
					{
						m_fruitPadState[pad] = kFruitPad_Leave;
					}
				}
			}
			break;

		case kFruitPad_Leave:
			m_pTouchHelperPtr->Stop(true);
			ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->ResetAreaStates();
			ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
			break;
		}
	}
}

void cFrontEndManager::OnClose()
{
	SoftResetManager::ms_pSE_RTTI_SINGLETON->RemoveListener(this);
	if (cFrontEndManager::m_pDefaultViewportCamera != 0)
	{
		SePtr<SeWindowNode> node(SeWindowManager::GetDefaultWindow().Get());
		if (node.Get() != 0)
		{
			const SePtr<SeInstanceCameraNode> camera(cFrontEndManager::m_pDefaultViewportCamera);
			node.Get()->m_pCamera = camera;
		}
	}
	if (m_MainCamera.Get() != 0)
	{
		m_MainCamera->RemoveFromGraph(1);
	}
	m_MainCamera = 0;
	KillAllScenes();
}

// refused while a scene is still being set up (its state is 1); otherwise the popup and all the
// scenes go, the network resets, the island camera is switched off and the licence / friends / LAN choices are forgotten.
int cFrontEndManager::SoftReset()
{
	for (SceneList::iterator it = m_scenes.begin(); it != m_scenes.end(); ++it)
	{
		if ((*it)->m_pScene->m_state == cFrontEndScene::kSceneState_PreUpdate)
		{
			return 0;
		}
	}
	PopupHelper::KillPopupScene();
	KillAllScenes();
	m_pNetwork->Reset(true);
	m_p3dManager->EnableIslandCamera(false);
	cLicence::m_bTriggeredLicence = false;
	cFriendsMenu::m_bTriggeredFriends = false;
	cPartyPlayChooseNetType::m_bIsLAN = false;
	return 1;
}

// adds a scene in priority order unless one of that name runs already; returns the scene
// that runs under the name
cFrontEndScene* cFrontEndManager::AddScene(const char* name, cFrontEndScene* scene, unsigned int priority)
{
	cFrontEndScene* const existing = FindScene(name);
	if (existing != 0)
	{
		return existing;
	}
	FeSceneEntry* const entry = static_cast<FeSceneEntry*>(::operator new(sizeof(FeSceneEntry)));
	entry->m_pScene = scene;
	entry->m_priority = priority;
	entry->m_hash = Hash(name);
	sprintf_s(entry->m_name, 50, "%s", name);

	if (m_scenes.empty())
	{
		m_scenes.push_back(entry);
	}
	else
	{
		SceneList::iterator it = m_scenes.begin();
		while (it != m_scenes.end() && (*it)->m_priority <= priority)
		{
			++it;
		}
		m_scenes.insert(it, entry);
	}
	return scene;
}

// back to the title screen after a soft reset (SignIn also resets the player's game options)
void cFrontEndManager::SoftResetCallBack(SoftResetType type)
{
	cLicence::m_bTriggeredLicence = false;
	if (type == SoftResetType_SignIn)
	{
		g_ASNProfile->InitialisePlayerGameOptions(0);
	}
	cTitleScreen* const title = new cTitleScreen();
	ms_pSE_RTTI_SINGLETON->AddScene("cTitleScreen", title, 3);
}

// OnTrigger starts the front end: the DRC mirrors the TV, a render task is queued, and on the
// first start the 3D manager and the main camera (near 0.5, far 12000) are
// created. The controller pad is reset to 1, the default viewport camera is taken from the main
// render node, the camera set up, the input focus moved to channel 1 (or kept for an open pop
// up) and the node's low flags set. The first scene is the "back from game" scene; on the first
// start it is the startup scene, unless an attract demo is due (the game manager's attract flag):
// then a ten car grand prix with the characters following that index (the 33 entry name table)
// is set up and its podium scene shown.
void cFrontEndManager::OnTrigger()
{
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetClone(1);
	SlRenderer::QueueFunctionTask(&FrontEndRenderTask, 0, 0);
	if (m_firstStart != 0)
	{
		m_bGoneThroughFrontEnd = true;
		m_p3dManager = new c3dManager();
		m_MainCamera = SeCreateNode<SeInstanceCameraNode>();
		m_MainCamera->m_nearPlane = 0.5f;
		m_MainCamera->m_farPlane = 12000.0f;
	}
	memset(m_randomCharacter, 0, sizeof(m_randomCharacter));
	m_controllerPad = 1;
	m_pDefaultViewportCamera = SeWindowManager::GetDefaultWindow()->m_pCamera.Get();
	SetCamera();
	m_MainCamera->OnUpdate();
	if (PopUpManager::ms_pSE_RTTI_SINGLETON->IsPopUpDisplayed() != 0)
	{
		PopUpManager::ms_pSE_RTTI_SINGLETON->SetReturnFocus(1);
	}
	else
	{
		SlInput::SetFocusChannel(1);
	}
	ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug, 0);

	if (m_firstStart != 0)
	{
		const int attract = GameManager::ms_pSE_RTTI_SINGLETON->m_tournamentRound;
		if (attract >= 0)
		{
			g_GameConfig.Reset();
			g_GameConfig.SetEventInfo(SlStringT<char>("GrandPrix"));
			for (int i = 0; i < 10; ++i)
			{
				g_GameConfig.AddCar(Hash(g_FrontEndAttractCharacters[(i + attract) % 33]), EControlType_AI, 0);
			}
			GrandPrixTournament::Init(&g_GameConfig);
			ms_pSE_RTTI_SINGLETON->AddScene("cGrandPrixPodium", new ::cGrandPrixPodium(), 0);
		}
		else
		{
			ms_pSE_RTTI_SINGLETON->AddScene("cStartup", new ::cStartup(), 0);
			m_firstStart = 0;
		}
	}
	else
	{
		ms_pSE_RTTI_SINGLETON->AddScene("cBackFromGame", new ::cBackFromGame(), 0);
	}
}

bool AnimationState::UpdateAnimWeights(float)
{
	return true;
}

// The PC build has no timed DLC characters: always unlocked.
bool cFrontEndManager::IsTimedDLCCharUnlocked(RacerInfo*)
{
	return true;
}

void cFrontEndManager::AddListener()
{
	SoftResetManager::ms_pSE_RTTI_SINGLETON->SetSoftResetCallbackFunc(SoftResetCallBack);
	SoftResetManager::ms_pSE_RTTI_SINGLETON->AddListener(this);
}
