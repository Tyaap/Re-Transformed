#pragma once
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include "SlInputCallback.h"
#include "SlInputEvent.h"
#include "SlCore/Common/SlStringT.h"

class SlInputDevice;

class SlGamepadVirtual_Platform;
class SlInputEventHandler;

class SlInput
{
public:
    // ms_uMasterPowerMask (Guessed: the names, after what sets the bits; no PC device reads the mask, every
    // RefreshPower is empty)
    enum
    {
        kPower_Default = 0x1,      // RaceApp start-up
        kPower_Tilt = 0x2,         // a human racer steering by tilt
        kPower_Touch = 0x4,        // the touch menus
        kPower_Unknown8 = 0x8,     // a human racer (with 0x20)
        kPower_Unknown20 = 0x20
    };

    static void Update();
    static unsigned int ms_uCurrentFocusChannel;  // 0x00BC5E80
    static unsigned int ms_uMasterPowerMask;  // 0x00BC5E74
    static SlInputDeviceVector *m_Device;  // 0x00BC5E6C
    static SlInputCallback *ms_pCallbackHandler;  // 0x00BC5E8C
    static SlInputEventHandler *ms_pEventHandler;  // 0x00BC5E88
    static unsigned int ms_uNumberOfFocusChannels;  // 0x00BC5E7C
    static SlInputDevice *GetInputDevice(unsigned int index) { const unsigned int count = static_cast<unsigned int>(g_pInputDevices->size()); if (count == 0 || index >= count) { return 0; } return static_cast<SlInputDevice*>((*g_pInputDevices)[index]); }  // 0x00402680 (inline: a device by index, none past the end; the original inlines it per site, its COMDAT copy at 0x00402680)
    // GetInputDevice(unsigned int) static;  // 0x00402680
    static unsigned int GetNumInputDevices();  // 0x00415340
    static void SetEventHandler(SlInputEventHandler*);  // 0x0060F3C0
    static void SendEvent(const SlInputDevice& device, SlInputEvent::SlEventType event, const SlStringT<char>& text);  // 0x0060F3D0
    // Update() static;  // 0x0060F400
    static void RefreshPower();  // 0x0060F440 [callgraph2]
    static void SetFocusChannel(unsigned int);  // 0x0060F470 [callgraph3]
    static void Init();  // 0x0060F4B0
    static void Shutdown();  // 0x0060F5E0
};

void SlUserDefaultMaterial_QueueRegister();    // 0x0060F380
void SlUserDefaultMaterial_QueueUnregister();  // 0x0060F3A0
void SlGamepadVirtual_SetGamepadDefaults(SlGamepadVirtual_Platform* pad, SlInputDevice* device);  // 0x0060FD10
int IsTouchScreenAvailable();                  // 0x0060FF30

int SlInput_IsPhysicalGamepad(SlInputDevice* device);        // 0x0060FFB0
SlInputDevice* SlInput_GetMotionDevice(unsigned int index);  // 0x00415360
void SlGamepadVirtual_SetKeyboardDefaults(SlGamepadVirtual_Platform* pad, SlInputDevice* device);  // 0x0060FBE0
