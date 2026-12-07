#include "SeCore/Common/SeApp.h"
#include "SeCore/PcDx9/SeAppPlatform.h"
#include "SeInputManager_Platform.h"
#include <windows.h>

class SeInputManager;

extern HWND g_SlInput_Platform_window;  // 0x00B14838

SeInputManager_Platform::SeInputManager_Platform(SeInputManager* owner)
	: m_pOwner(owner)
{
}

SeInputManager_Platform::~SeInputManager_Platform()
{
}

// the application's window taken for input once (it starts as an invalid handle)
void SeInputManager_Platform::CacheWindow()
{
	if (g_SlInput_Platform_window == INVALID_HANDLE_VALUE)
	{
		g_SlInput_Platform_window = static_cast<HWND>(SeApp::ms_pSingleton->m_platform.GetWindow());
	}
}
