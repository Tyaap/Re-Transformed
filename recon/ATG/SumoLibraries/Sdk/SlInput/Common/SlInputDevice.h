#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SlPadChannelState.h"
#include "SlGuid.h"
#include "SlInputMappings.h"
#include "SlKeyboardRecord.h"
#ifdef GetClassName
#undef GetClassName  // a <windows.h> A/W macro; here a member name
#endif

// what GetType() returns (guessed type and names, from the classes that return each value)
enum SlInputDeviceType
{
	SlInputDeviceType_Mouse = 1,     // SlMouse
	SlInputDeviceType_Keyboard = 2,  // SlKeyboard (and a menu pad driven by the keyboard)
	SlInputDeviceType_Gamepad = 3,   // SlGamepad
	SlInputDeviceType_Touch = 5      // the menu pad's m_lastUsed after touch pad events
};

class SlInputDevice
{
public:
	virtual ~SlInputDevice();
	virtual void Add();  // 0x0060FBA0
	virtual void Remove(bool);  // 0x0060FB60
	virtual void Open() = 0;
	virtual void Update() = 0;
	virtual void Close() = 0;
	virtual void RefreshPower() {}
	virtual void ResetStates();  // 0x0075B850 (empty body; called by SlGamepad::ResetStates)
	virtual unsigned int GetType() = 0;
	virtual const char* GetClassName() const = 0;
	virtual void SetDefaultRemapTable() = 0;
	virtual void SetDefaultAnalogConfig();  // 0x0060F8F0
	virtual void SetFocusChannel(unsigned int channel);  // 0x0060F900
	int IsChannelDown(unsigned int channel, unsigned int buttons) const;  // 0x00402620
	int IsChannelPressed(unsigned int channel, unsigned int buttons) const;  // 0x00402650
	void SetRemapTable(unsigned int buttonCount, const SlInputRemap* buttonPairs, unsigned int analogCount, const SlInputRemap* analogPairs);  // 0x0060F7B0
	unsigned int GetCleanedFocusChannelRead(unsigned int channel) const;  // 0x0060F830
	unsigned int GetCleanedFocusChannelWrite(unsigned int channel) const;  // 0x0060F860
	void SetAnalogConfig(unsigned int count, const SlInputAnalogConfig* configs);  // 0x0060F910
	SlInputDevice();  // 0x0060F9C0
	int IsChannelRepeating(unsigned int channel, unsigned int buttons) const;  // 0x0065C230
	bool IsChannelReleased(unsigned int channel, unsigned int buttons) const;  // 0x0065C260
	unsigned int GetChannelHeld(unsigned int channel) const;  // 0x007472B0

	unsigned int m_channelMasks[35]; // +0x4
	unsigned int m_analogRemap[32]; // +0x90
	float m_analogScale[32]; // +0x110
	unsigned int m_deviceIndex; // +0x190
	unsigned int m_typeIndex; // +0x194
	SlStringT<char> m_name; // +0x198
	unsigned int m_present; // +0x1B8
	unsigned int m_unknown1BC; // +0x1BC
	unsigned int m_enabled; // +0x1C0
	unsigned int m_inUse; // +0x1C4
	unsigned int m_numChannels; // +0x1C8
	unsigned int m_focusChannel; // +0x1CC
	unsigned int m_numButtonPairs; // +0x1D0
	SlInputRemap m_buttonPairs[18]; // +0x1D4
	unsigned int m_numAnalogPairs; // +0x264
	SlInputRemap m_analogPairs[32]; // +0x268
	unsigned int m_numAnalogConfigs; // +0x368
	SlInputAnalogConfig m_analogConfigs[32]; // +0x36C
	SlGuid m_instanceGuid; // +0x56C
	union
	{
		char* m_pChannelStates;
		SlPadChannelState* m_pPadChannels;
		SlKeyboardRecord* m_pKeyboardRecords;
	}; // +0x57C
};
