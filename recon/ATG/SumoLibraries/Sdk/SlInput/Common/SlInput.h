#pragma once
#include "SlInputDevices.h"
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

	static void Update();  // 0x0060F400
	static unsigned int ms_uCurrentFocusChannel;  // 0x00BC5E80
	static unsigned int ms_uMasterPowerMask;  // 0x00BC5E74
	static SlInputDeviceVector* m_Device;  // 0x00BC5E6C
	static SlInputCallback* ms_pCallbackHandler;  // 0x00BC5E8C
	static SlInputEventHandler* ms_pEventHandler;  // 0x00BC5E88
	static unsigned int ms_uNumberOfFocusChannels;  // 0x00BC5E7C
	static SlInputDevice* GetInputDevice(unsigned int index)  // 0x00402680 (a device by index, none past the end)
	{
		const unsigned int count = static_cast<unsigned int>(g_pInputDevices->size());
		if (count == 0 || index >= count)
		{
			return 0;
		}
		return static_cast<SlInputDevice*>((*g_pInputDevices)[index]);
	}
	static unsigned int GetNumInputDevices();  // 0x00415340
	static void SetEventHandler(SlInputEventHandler*);  // 0x0060F3C0
	static void SendEvent(const SlInputDevice& device, SlInputEvent::SlEventType event, const SlStringT<char>& text);  // 0x0060F3D0
	static void RefreshPower();  // 0x0060F440
	static void SetFocusChannel(unsigned int);  // 0x0060F470
	static void Init();  // 0x0060F4B0
	static void Shutdown();  // 0x0060F5E0
};

void SlUserDefaultMaterial_QueueRegister();  // 0x0060F380
void SlUserDefaultMaterial_QueueUnregister();  // 0x0060F3A0
void SlGamepadVirtual_SetGamepadDefaults(SlGamepadVirtual_Platform* pad, SlInputDevice* device);  // 0x0060FD10
int IsTouchScreenAvailable();  // 0x0060FF30

int SlInput_IsPhysicalGamepad(SlInputDevice* device);  // 0x0060FFB0
SlInputDevice* SlInput_GetMotionDevice(unsigned int index);  // 0x00415360
void SlGamepadVirtual_SetKeyboardDefaults(SlGamepadVirtual_Platform* pad, SlInputDevice* device);  // 0x0060FBE0

// Not in the original: the input read at every fast tick (SeTickRate.h: the whole update at the fast rate). A device's
// (the device list's, and the pads' menu pads, g_InputDevicesByPad, which the menus read)
// state (its focus channel's pad record or keyboard record) is then shown in one of two views: the fast view, the last
// read's (its presses and releases those since the read before), and the base view for what still runs once a 60 Hz
// tick: the state at the read that began the tick, its presses and releases all those since the base view before (a
// press and release between two 60 Hz ticks is not lost), as a 60 Hz read would have shown them. After each read:
// SlInput_EndRead (baseRead: the read that begins a 60 Hz tick, whose base view is then made); SlInput_UseView swaps
// the views (1 fast, 0 base; the state starts in the fast view, which the reads run in). Neither does anything while
// views are off (rate 60, one view).
void SlInput_SetViewsOn(unsigned int on);
void SlInput_EndRead(unsigned int baseRead);
void SlInput_UseView(unsigned int fast);
// the device's state was reset (all its channels, or its focus moved): its views are dropped (both are the reset state)
void SlInput_ViewReset(SlInputDevice* device);
