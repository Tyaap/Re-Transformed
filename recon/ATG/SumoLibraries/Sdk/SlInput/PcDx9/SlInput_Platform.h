#pragma once
#include "guiddef.h"
#include <basetsd.h>

class SlInputDevice;
struct _GUID;
struct HWND__;
struct IDirectInput8A;
struct DIDEVICEINSTANCEA;

class SlInput_Platform
{
public:
	static void Update();  // 0x0060FEC0
	static void Shutdown();  // 0x0060FEF0
	static int SetTouchTiltSensorB(_GUID);  // 0x00610040
	static int SetTouchTiltSensorA(_GUID);  // 0x00610080
	static SlInputDevice* FindDevice(_GUID);  // 0x006100C0
	static void CreateMenuGamepads();  // 0x00610190
	static int __stdcall EnumDevicesCallback(const DIDEVICEINSTANCEA* instance, void*);  // 0x00610230
	static void Init();  // 0x00610510
	static void EnumerateDevices();  // 0x006107F0

	// Not in the original: the window procedure's notes for the main thread (it runs on the render thread, and the main
	// thread walks the device lists). The next Update acts on them.
	static void NoteDeviceChange();
	static void NoteScreenSize(unsigned int width, unsigned int height);
	static void ApplyScreenSize();
};

int IsTiltSensorAvailable();  // 0x00610020

extern HWND__* g_SlInput_Platform_window;  // 0x00B14838
extern IDirectInput8A* g_SlInput_Platform_directInput;  // 0x00BC5E90
extern INT_PTR (__stdcall* g_SlInput_Platform_GetTouchInputInfo)();  // 0x00BC5EB8
extern INT_PTR (__stdcall* g_SlInput_Platform_CloseTouchInputHandle)();  // 0x00BC5EBC
