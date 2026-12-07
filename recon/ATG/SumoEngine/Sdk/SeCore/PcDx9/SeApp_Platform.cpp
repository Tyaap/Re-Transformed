// The application's platform layer on the PC (Windows): the SeAppPlatform object embedded in SeApp, its
// settings, the main window and its message procedure, and the entry points WinMain runs
// (SeApp_Initialise / SeApp_Run / SeApp_Shutdown). A file of its own, so SeApp.cpp sees
// only the declarations.
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeAppPlatform.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeMemoryManager.h"

#include "SeCore/Common/SeMessageManager.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "SlRender/PcDx9/SlDisplay_Platform.h"
#include "SlInput/Common/SlGamepad.h"
#include "SlInput/PcDx9/SlInput_Platform.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlInput/Common/SlTouchPad_Platform.h"
#include "SlSimpleMemoryLayer/Common/SlSimpleMemoryLayer.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "SlCore/Common/SlDebug.h"
#include "Libraries/SumoPlatform/Common/SumoPlatformSupport.h"

// The platform layer embedded in SeApp (the PC's Windows side; SeApp::OpenPlatform, ClosePlatform and
// ExitPlatform forward to it):
// Guessed: the class name SeAppPlatform, the member names, the meaning of the main window member and of the
// member set while it exists, and of the flag (COM was initialised).
int g_SeAppPlatform_ComInitialised;                                          // 0x00BC3E04

SeAppWindowTitle g_SeAppPlatform_WindowTitle;                             // 0x00BC3E10

// The main window: a popup of the application's size (not windowed), a captioned window centred
// on the desktop (windowed) or a popup covering the desktop (windowed + desktop full screen, the
// size is written back). Outside tool mode it is shown and kept by the platform; touch input is
// registered when user32 has it and COM is initialised. 0 when the window could not be made.
typedef BOOL(WINAPI* SeAppPlatform_RegisterTouchWindowFn)(HWND window, ULONG flags);

int g_SeAppPlatform_ResizePending;                                           // 0x00BC3E1C (a resize seen while the window was being dragged)
bool g_SeAppPlatform_InSizeMove;                                             // 0x00BC3E20 (between WM_ENTERSIZEMOVE and WM_EXITSIZEMOVE)

// the debug heap's exhausted-report flag (SlDebugHeap.h; gFastRun is in SlMemoryManager_FasterList.cpp)
int g_SlDebugHeap_ExhaustedReported;                                        // 0x00BC3E18

// SeMemoryManager::CreateMemoryManager: once only (under its lock), the CPU memory is made and the engine memory manager's
// alloc / free become the global allocator's and the allocation hooks.
// SeApp_Run, the engine loop: a 12-byte guard object around a SeApp function until it returns 0; 1 when the guard fails.
// Sl_SML::SetSlGlobalFree (the hook, its lock made on first use): at shutdown frees go to the shared empty function.
int SeApp_Run();                                        // 0x00502F30

int SeAppPlatform::Open()
{
	SlDebugPrintfNoLevel("-----------------------------------------------------------------------------------------------------------------------------------------------\n");
	SlDebugPrintfNoLevel(" Opening Plugins...\n");
	SlDebugPrintfNoLevel("-----------------------------------------------------------------------------------------------------------------------------------------------\n");
	SlDebugPrintfNoLevel("-----------------------------------------------------------------------------------------------------------------------------------------------\n");
	SlDebugPrintfNoLevel(" Opening Plugins...OK\n");
	SlDebugPrintfNoLevel("-----------------------------------------------------------------------------------------------------------------------------------------------\n");
	return 1;
}

int SeAppPlatform::Exit()
{
	abort();
	return 1;
}

void* SeAppPlatform::GetWindow() const
{
	return m_hWnd;
}

// the window the device renders to (out of line in the original: 0x0060C9F0, folded)
void* SeAppPlatform::GetRenderWindow() const
{
	return m_hWndRender;
}

// whether messages are polled without waiting (out of line in the original: 0x007FB5C0, folded)
int SeAppPlatform::GetPollWithoutWait() const
{
	return m_pollWithoutWait;
}

// the render thread titles the window (the import is tail-called)
void SeAppPlatform::SetWindowTitle_RT_Task(SlRenderContext&, void* data)
{
	const SeAppWindowTitle* const title = static_cast<const SeAppWindowTitle*>(data);
	SetWindowTextA(static_cast<HWND>(title->m_hWnd), title->m_pTitle);
}

int SeAppPlatform::Close()
{
	if (g_SeAppPlatform_ComInitialised != 0)
	{
		CoUninitialize();
	}
	if (m_hasWindow != 0)
	{
		DestroyWindow(static_cast<HWND>(m_hWnd));
	}
	return 1;
}

// the application prepared (PreExecute), the arrow cursor shown, the module handle and command line
// (and parsed) kept, then started (ExecuteStart)
int SeApp_Initialise()
{
	SeApp::ms_pSingleton->PreExecute();
	SetCursor(LoadCursorA(0, IDC_ARROW));
	while (ShowCursor(TRUE) < 0)
	{
	}
	SeApp::ms_pSingleton->m_platform.m_hInstance = GetModuleHandleA(0);
	SeApp::ms_pSingleton->m_platform.m_pCommandLine = GetCommandLineA();
	SeApp::ms_pSingleton->SetCommandLine(GetCommandLineA());
	return SeApp::ms_pSingleton->ExecuteStart() != 0;
}

// the application finishes (ExecuteFinish); when it asked for a restart (its state is 2) the game starts
// itself again with the same command line.
void SeApp_Shutdown()
{
	SeApp::ms_pSingleton->ExecuteFinish();
	if (static_cast<int>(SeApp::ms_pSingleton->m_state) == 2)
	{
		STARTUPINFOA startup;
		memset(&startup, 0, sizeof(startup));
		startup.cb = sizeof(startup);
		PROCESS_INFORMATION process;
		CreateProcessA(0, GetCommandLineA(), 0, 0, FALSE, NORMAL_PRIORITY_CLASS, 0, 0, &startup, &process);
		CloseHandle(process.hProcess);
		CloseHandle(process.hThread);
	}
}

int SeAppPlatform_CreateMainWindow(void* instance)
{
	int height = SeApp::ms_pSingleton->m_settings.m_height;
	int width = SeApp::ms_pSingleton->m_settings.m_width;
	int x = 0;
	int y = 0;
	DWORD style;
	if (SeApp::ms_pSingleton->m_settings.m_windowed == 0)
	{
		style = WS_POPUP | 8;
	}
	else if (SeApp::ms_pSingleton->m_settings.m_desktopFullScreen == 0)
	{
		width += GetSystemMetrics(SM_CXFRAME) + GetSystemMetrics(SM_CXFRAME);
		height += GetSystemMetrics(SM_CYCAPTION) + GetSystemMetrics(SM_CXFRAME) + GetSystemMetrics(SM_CXFRAME);
		x = (GetSystemMetrics(SM_CXSCREEN) >> 1) - (static_cast<unsigned int>(width) >> 1);
		y = (GetSystemMetrics(SM_CYSCREEN) >> 1) - (static_cast<unsigned int>(height) >> 1) - GetSystemMetrics(SM_CYMENU);
		style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX;
	}
	else
	{
		style = WS_POPUP | 8;
		width = GetSystemMetrics(SM_CXSCREEN);
		height = GetSystemMetrics(SM_CYSCREEN);
		SeApp::ms_pSingleton->m_settings.m_width = width;
		SeApp::ms_pSingleton->m_settings.m_height = height;
	}
	const char* name = SeApp::ms_pSingleton->GetName();
	HWND window = CreateWindowExA(0, name, name, style, x, y, width, height, 0, 0, static_cast<HINSTANCE>(instance), 0);
	RECT client;
	GetClientRect(window, &client);
	if (window == 0)
	{
		return 0;
	}
	if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
	{
		ShowWindow(window, SW_HIDE);
	}
	else
	{
		ShowWindow(window, SW_SHOW);
		UpdateWindow(window);
		SeApp::ms_pSingleton->m_platform.m_hWnd = window;
		SeApp::ms_pSingleton->m_platform.m_hWndRender = window;
	}
	HMODULE user32 = GetModuleHandleA("user32.dll");
	if (user32 != 0)
	{
		SeAppPlatform_RegisterTouchWindowFn registerTouchWindow =
			reinterpret_cast<SeAppPlatform_RegisterTouchWindowFn>(GetProcAddress(user32, "RegisterTouchWindow"));
		if (registerTouchWindow != 0)
		{
			registerTouchWindow(window, 3);
		}
	}
	const HRESULT result = CoInitialize(0);
	if (result == S_OK || result == S_FALSE)
	{
		g_SeAppPlatform_ComInitialised = 1;
	}
	return 1;
}

// the right button does nothing in this build
static void SeAppPlatform_OnRightButtonDown(HWND)
{
}

// Tells the user another copy of the application is running.
void SeAppPlatform::ShowAlreadyRunning()
{
	char text[512];
	const char* name = m_pApp->GetName();
	sprintf_s(text, sizeof(text), "SumoEngine Application:%s is Already Running", name);
	MessageBoxA(0, text, "SumoEngine Information", MB_ICONINFORMATION);
}

// Outside tool mode: waits up to 10 ms for input (unless the platform polls), then handles every
// queued message, the active windows' accelerators first; WM_QUIT makes the application quit
// (state 9).
void SeAppPlatform::PumpMessages()
{
	if (m_pApp->m_settings.m_toolMode != 0)
	{
		return;
	}
	if (SeApp::ms_pSingleton->m_platform.m_pollWithoutWait == 0 &&
		MsgWaitForMultipleObjects(0, 0, FALSE, 10, QS_ALLINPUT) == WAIT_TIMEOUT)
	{
		return;
	}
	MSG message;
	while (PeekMessageA(&message, 0, 0, 0, PM_REMOVE) != 0)
	{
		if (message.message == WM_QUIT)
		{
			SeApp::ms_pSingleton->SetAppState(SeApp::SeAppState_Quit);
			return;
		}
		bool translated = false;
		for (unsigned int i = 0; i < m_accelerators.GetSize(); ++i)
		{
			const SeAppAccelerator& accelerator = m_accelerators[i];
			if (accelerator.m_active != 0 &&
				TranslateAcceleratorA(static_cast<HWND>(accelerator.m_hWnd), static_cast<HACCEL>(accelerator.m_hAccel), &message) != 0)
			{
				translated = true;
				break;
			}
		}
		if (!translated)
		{
			TranslateMessage(&message);
			DispatchMessageA(&message);
		}
	}
}

// the application started, ticked until it stops (ExecuteTick) and shut down
int SeApp_Run()
{
	if (SeApp_Initialise() == 0)
	{
		return 1;
	}
	while (SeApp::ms_pSingleton->ExecuteTick())
	{
	}
	SeApp_Shutdown();
	return 0;
}

// The settings' defaults (the owners set the 1280 x 720 size): no tool mode or split screen,
// motion blur and screen splashes on, empty strings and a black opaque colour.
SeAppSettings::SeAppSettings()
{
	m_unknown74 = 0.0f;
	m_unknown78 = 0.0f;
	m_unknown7C = 3;
	m_unknown80 = 3;
	m_width = 0;
	m_height = 0;
	m_noAudio = 0;
	m_toolMode = 0;
	m_unknown2C = 0;
	m_unknown70 = 0;
	m_splitScreen = 0;
	m_ambientOcclusion = 1;
	m_antiAliasing = 1;
	m_motionBlurEnabled = 1;
	m_motionBlur = 1;
	m_screenSplashes = 1;
	m_defaultWindowColour = SlColourf<0, 1, 2, 3>(0.0f, 0.0f, 0.0f, 1.0f);
	m_shadowLevel = 2;
}

// The platform of the application: a 1280 x 720 window wanted, windowed, the application's icon.
SeAppPlatform::SeAppPlatform(SeApp* app)
{
	m_pApp = app;
	m_unknown8 = 0;
	m_unknownC = 0;
	m_hWnd = 0;
	m_hWndRender = 0;
	m_hasWindow = 1;
	m_pollWithoutWait = 0;
	m_pauseWhenInactive = 0;
	m_escapeQuits = 1;
	m_unknown20 = 0;
	m_hIcon = LoadIconA(GetModuleHandleA(0), IDI_APPLICATION);
}

// the free hook left once the game has finished: frees are ignored
static void IgnoreFree(void*)
{
}

// WinMain: the application entry point that the CRT's WinMainCRTStartup calls with hInstance. Its prototype is the Windows
// SDK's (winbase.h, stdcall); the body is the game's: no CRT abort message box or fault report, the engine start-up, then
// either the application's own main loop (SeApp Main) when it asks for one (UserControledMain) or the engine loop, and
// finally a shutdown hook. hInstance, the command line and nCmdShow are not used (the engine reads the command line itself).
// The helpers (descriptive names):
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
	_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
	SeMemoryManager::CreateMemoryManager();
	if (SeApp::ms_pSingleton->UserControledMain() != 0)
	{
		SeApp::ms_pSingleton->Main();
	}
	else
	{
		SeApp_Run();
	}
	Sl_SML::SetSlGlobalFree(reinterpret_cast<void*>(&IgnoreFree));
	return 0;
}

// the switches the engine knows: "noaudio" (the settings' flag and the audio layer's), "norumble",
// "resolution <width> <height>" (a value that does not parse as a number, or 0, keeps the size) and
// "fullscreen" (alone or "true": full screen; "false": windowed)
void SeAppPlatform::ProcessCommandLineArgs()
{
	if (SeApp::ms_pSingleton->FindCommandLineArg("noaudio") != 0)
	{
		SeApp::ms_pSingleton->m_settings.m_noAudio = 1;
		SlAudio_Wwise::ms_DisableAudio = 1;
	}
	if (SeApp::ms_pSingleton->FindCommandLineArg("norumble") != 0)
	{
		SlGamepad::ms_bDisableRumble = 1;
	}
	const SeAppCmdLineArg* const resolution = SeApp::ms_pSingleton->FindCommandLineArg("resolution");
	if (resolution != 0)
	{
		if (resolution->GetValueCount() >= 1)
		{
			const int width = SumoPlatform_ParseInt(resolution->GetValue(0).AsChar());
			if (width != 0)
			{
				SeApp::ms_pSingleton->m_settings.m_width = width;
			}
		}
		if (resolution->GetValueCount() >= 2)
		{
			const int height = SumoPlatform_ParseInt(resolution->GetValue(1).AsChar());
			if (height != 0)
			{
				SeApp::ms_pSingleton->m_settings.m_height = height;
			}
		}
	}
	const SeAppCmdLineArg* const fullScreen = SeApp::ms_pSingleton->FindCommandLineArg("fullscreen");
	if (fullScreen != 0)
	{
		if (fullScreen->GetValueCount() == 0)
		{
			SeApp::ms_pSingleton->m_settings.m_windowed = 0;
		}
		else if (fullScreen->GetValue(0) == "true")
		{
			SeApp::ms_pSingleton->m_settings.m_windowed = 0;
		}
		else if (fullScreen->GetValue(0) == "false")
		{
			SeApp::ms_pSingleton->m_settings.m_windowed = 1;
		}
	}
}

// outside the editor the window is titled with the application's name (on the render thread)
void SeAppPlatform::QueueWindowTitle()
{
	if (m_pApp->m_settings.m_toolMode == 0)
	{
		g_SeAppPlatform_WindowTitle.m_hWnd = m_hWnd;
		g_SeAppPlatform_WindowTitle.m_pTitle = m_pApp->GetName();
		SlRenderer::AddRenderTask(this, &SeAppPlatform::SetWindowTitle_RT_Task, &g_SeAppPlatform_WindowTitle, 0);
	}
}

LRESULT CALLBACK SeAppPlatform_WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
	case WM_ACTIVATEAPP:
		if (SeApp::ms_pSingleton->m_platform.m_pauseWhenInactive != 0)
		{
			SeApp::ms_pSingleton->m_platform.m_pollWithoutWait = wParam != 0;
			if (wParam == 0)
			{
				InvalidateRect(window, 0, FALSE);
			}
		}
		else
		{
			SeApp::ms_pSingleton->m_platform.m_pollWithoutWait = 1;
		}
		break;
	case WM_ERASEBKGND:
		return 1;
	case WM_SIZE:
		if (g_SeAppPlatform_InSizeMove)
		{
			g_SeAppPlatform_ResizePending = 1;
		}
		else if (wParam == SIZE_MAXIMIZED || wParam == SIZE_RESTORED || wParam == SIZE_MINIMIZED)
		{
			RECT client;
			GetClientRect(window, &client);
			unsigned int size[2];
			size[0] = client.right;
			size[1] = client.bottom;
			if (g_SlRenderer_Initialised != 0)
			{
				SlRenderer::QueueFunctionTask(&SlDisplay_Platform::ResizeTask, size, sizeof(size));
			}
			SlTouchPad_Platform::SetScreenSize(size[0], size[1]);
			if (g_SlInput_Platform_touchPad != 0)
			{
				g_SlInput_Platform_touchPad->SetTransform(0.0f, 0.0f, 1000.0f, 1000.0f, 0);
			}
		}
		break;
	case WM_PAINT:
	{
		PAINTSTRUCT paint;
		const HDC dc = BeginPaint(window, &paint);
		RECT client;
		GetClientRect(window, &client);
		FillRect(dc, &client, static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
		SetBkColor(dc, RGB(255, 255, 255));
		SetTextColor(dc, RGB(0, 0, 0));
		EndPaint(window, &paint);
		return 0;
	}
	case WM_SETCURSOR:
		if (SeApp::ms_pSingleton->m_platform.m_pollWithoutWait != 0 && LOWORD(lParam) == HTCLIENT
			&& GetFocus() == SeApp::ms_pSingleton->m_platform.m_hWnd)
		{
			SetCursor(0);
			return 0;
		}
		break;
	case WM_KEYDOWN:
		if (wParam == VK_ESCAPE && SeApp::ms_pSingleton->m_platform.m_escapeQuits != 0
			&& SeApp::ms_pSingleton->m_settings.m_toolMode == 0)
		{
			SeApp::ms_pSingleton->SetAppState(SeApp::SeAppState_Close);
			// (in tool mode) The empty function called here is left out; its name is unknown.
		}
		break;
	case WM_KILLFOCUS:
		ClipCursor(0);
		if (SeApp::ms_pSingleton->m_settings.m_windowed == 0)
		{
			ShowWindow(window, SW_MINIMIZE);
		}
		if (SeApp::ms_pSingleton->m_platform.m_pauseWhenInactive != 0)
		{
			SeApp::ms_pSingleton->SetAppState(SeApp::SeAppState_Inactive);
			SeClockManager::ms_pSE_RTTI_SINGLETON->Pause();
		}
		return 0;
	case WM_CLOSE:
		g_SlDisplay_Platform_WindowClosed = 1;
		SeApp::ms_pSingleton->SetAppState(SeApp::SeAppState_Quit);
		break;
	case WM_DESTROY:
		g_SlDisplay_Platform_WindowClosed = 1;
		PostQuitMessage(0);
		break;
	case WM_COPYDATA:
	{
		const COPYDATASTRUCT* const data = reinterpret_cast<const COPYDATASTRUCT*>(lParam);
		if (data->dwData != 0xAFC75B4C)
		{
			break;
		}
		SeManagerBase* const viewer = SeApp::ms_pSingleton->FindManager("SeOS_ViewerManager");
		if (viewer == 0)
		{
			break;
		}
		// the second string is read from wParam as if it were a COPYDATASTRUCT too
		const COPYDATASTRUCT* const second = reinterpret_cast<const COPYDATASTRUCT*>(wParam);
		SlStringT<char> asset(static_cast<const char*>(data->lpData));
		SlStringT<char> parameter(second != 0 ? static_cast<const char*>(second->lpData) : "");
		SeMessageBase* const load = static_cast<SeMessageBase*>(SeMessageManager::ms_pSE_RTTI_SINGLETON->AllocMessage(0, 0));
		load->m_kind = static_cast<int>(HashName("LoadAssetIntoViewer", kFnvOffsetBasis));
		load->m_pSender = viewer;
		load->m_name = asset;
		load->m_parameter = parameter;
		SeMessageManager::ms_pSE_RTTI_SINGLETON->QueueTimed(load);
		break;
	}
	case WM_SYSKEYDOWN:
		if (wParam == VK_F10 || wParam == VK_LMENU || wParam == VK_RMENU || wParam == VK_LCONTROL || wParam == VK_RCONTROL)
		{
			return 0;
		}
		break;
	case WM_LBUTTONDOWN:
		if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
		{
			SetCapture(window);
		}
		return 0;
	case WM_LBUTTONUP:
		if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
		{
			ReleaseCapture();
		}
		return 0;
	case WM_RBUTTONDOWN:
		SeAppPlatform_OnRightButtonDown(window);
		break;
	case WM_SYSCOMMAND:
		if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0)
		{
			if (wParam == SC_CLOSE)
			{
				if (IsIconic(window))
				{
					ShowWindow(window, SW_RESTORE);
				}
			}
			else if (wParam == SC_KEYMENU)
			{
				return 0;
			}
		}
		break;
	case WM_DEVICECHANGE:
		SlInput_Platform::EnumerateDevices();
		break;
	case WM_TOUCH:
		SlTouchPad_Platform::QueueTouchInput(LOWORD(wParam), reinterpret_cast<void*>(lParam));
		return 0;
	case WM_EXITSIZEMOVE:
		g_SeAppPlatform_InSizeMove = false;
		if (g_SeAppPlatform_ResizePending != 0)
		{
			g_SeAppPlatform_ResizePending = 0;
			// as WM_SIZE (the compiler shares the code)
			RECT client;
			GetClientRect(window, &client);
			unsigned int size[2];
			size[0] = client.right;
			size[1] = client.bottom;
			if (g_SlRenderer_Initialised != 0)
			{
				SlRenderer::QueueFunctionTask(&SlDisplay_Platform::ResizeTask, size, sizeof(size));
			}
			SlTouchPad_Platform::SetScreenSize(size[0], size[1]);
			if (g_SlInput_Platform_touchPad != 0)
			{
				g_SlInput_Platform_touchPad->SetTransform(0.0f, 0.0f, 1000.0f, 1000.0f, 0);
			}
		}
		break;
	case WM_ENTERSIZEMOVE:
		g_SeAppPlatform_InSizeMove = true;
		break;
	}
	return DefWindowProcA(window, message, wParam, lParam);
}

// The main window's class: redrawn on resize, double clicks, the platform's icon, the arrow cursor and a
// black background, named after the application (SeApp's name, else "NoName").
void SeAppPlatform_RegisterWindowClass(void* instance)
{
	WNDCLASSA windowClass;
	windowClass.hInstance = static_cast<HINSTANCE>(instance);
	windowClass.style = CS_VREDRAW | CS_HREDRAW | CS_DBLCLKS;
	windowClass.lpfnWndProc = SeAppPlatform_WindowProc;
	windowClass.cbClsExtra = 0;
	windowClass.cbWndExtra = 0;
	SeAppPlatform* const platform = &SeApp::ms_pSingleton->m_platform;
	windowClass.hIcon = static_cast<HICON>(platform->GetIcon());
	windowClass.hCursor = LoadCursorA(0, IDC_ARROW);
	windowClass.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
	windowClass.lpszMenuName = 0;
	if (SeApp::ms_pSingleton->m_pName != 0)
	{
		windowClass.lpszClassName = SeApp::ms_pSingleton->m_pName;
		RegisterClassA(&windowClass);
		return;
	}
	windowClass.lpszClassName = "NoName";
	RegisterClassA(&windowClass);
}

// When the application wants a window, its class is registered and the main window made
// with the module instance; 0 when the window could not be made.
int SeAppPlatform::InitWindow()
{
	if (m_hasWindow != 0)
	{
		SeAppPlatform_RegisterWindowClass(m_hInstance);
		if (SeAppPlatform_CreateMainWindow(m_hInstance) == 0)
		{
			return 0;
		}
	}
	return 1;
}

// nothing to do on PC once a node has re-read its definition
void SeNodeBase::SyncDataFromDefinitionPlatform()
{
}
