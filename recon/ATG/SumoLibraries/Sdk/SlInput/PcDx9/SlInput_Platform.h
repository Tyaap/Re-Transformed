#pragma once
#include "guiddef.h"

class SlInputDevice;
struct _GUID;

class SlInput_Platform
{
public:
    static void Update();  // 0x0060FEC0
    static void Shutdown();  // 0x0060FEF0
    static int SetTouchTiltSensorB(_GUID);  // 0x00610040
    static int SetTouchTiltSensorA(_GUID);  // 0x00610080
    static SlInputDevice* FindDevice(_GUID);  // 0x006100C0
    static void CreateMenuGamepads();  // 0x00610190
    static int __stdcall EnumDevicesCallback(const void*, void*);  // 0x00610230
    static void Init();  // 0x00610510
    static void EnumerateDevices();  // 0x006107F0
};

int IsTiltSensorAvailable();  // 0x00610020
