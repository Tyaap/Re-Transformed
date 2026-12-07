#pragma once
#include "SlCore/Common/SlStringT.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlPadChannelState.h"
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
    virtual void Add();
    virtual void Remove(bool);
    virtual void Open() = 0;
    virtual void Update() = 0;
    virtual void Close() = 0;
    virtual void RefreshPower() {}
    virtual void ResetStates();  // 0x0075B850 (folded empty body; called by SlGamepad::ResetStates)
    virtual unsigned int GetType() = 0;
    virtual const char *GetClassName() const = 0;
    virtual void SetDefaultRemapTable() = 0;
    virtual void SetDefaultAnalogConfig();
    virtual void SetFocusChannel(unsigned int);
    bool IsChannelDown(unsigned int, unsigned int) const;  // 0x00402620
    bool IsChannelPressed(unsigned int, unsigned int) const;  // 0x00402650
    void SetChannelMappings(unsigned int, const unsigned int*, unsigned int, const unsigned int*);  // 0x0060F7B0
    unsigned int GetCleanedFocusChannelRead(unsigned int) const;  // 0x0060F830
    unsigned int GetCleanedFocusChannel(unsigned int) const;  // 0x0060F860
    // ~SlInputDevice();  // 0x0060F880
    // SetDefaultAnalogConfig();  // 0x0060F8F0
    // SetFocusChannel(unsigned int);  // 0x0060F900
    void SetButtonMappings(unsigned int, const unsigned int*);  // 0x0060F910
    SlInputDevice();  // 0x0060F9C0
    // ~SlInputDevice();  // 0x0060FAC0
    // Remove(bool);  // 0x0060FB60
    // Add();  // 0x0060FBA0
    bool IsChannelRepeating(unsigned int, unsigned int) const;  // 0x0065C230
    bool IsChannelReleased(unsigned int, unsigned int) const;  // 0x0065C260
    unsigned int GetChannelHeld(unsigned int) const;  // 0x007472B0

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
    SlInputChannelPair m_buttonPairs[18]; // +0x1D4
    unsigned int m_numAnalogPairs; // +0x264
    SlInputChannelPair m_analogPairs[32]; // +0x268
    unsigned int m_numButtonMappings; // +0x368
    SlInputAnalogMapping m_buttonMappings[32]; // +0x36C
    SlGuid m_instanceGuid; // +0x56C
    union { char * m_pChannelStates; SlPadChannelState * m_pPadChannels; SlKeyboardRecord * m_pKeyboardRecords; }; // +0x57C
};
