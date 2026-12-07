#pragma once
#include "SlCore/Common/SlStringT.h"
#include "windows.h"
#include "xinput.h"
#include "SlGamepad.h"
#ifdef GetClassName
#undef GetClassName  // a <windows.h> A/W macro; here a member name
#endif

// Base class given by hand (docs/Overrides.csv).
class SlGamepadXbox_Platform : public SlGamepad
{
public:
    void Close();
    SlGamepadXbox_Platform();  // 0x00617FB0
    void Open();  // 0x00617FD0
    void ProcessState();  // 0x00617FE0
    void ResetStates();  // 0x00618100
    void SetDefaultRemapTable();  // 0x00618120
    const char* GetClassName() const;  // 0x00618150
    void Update();  // 0x00618160
    // Close();  // 0x006181F0
    int Init(const void*, int);  // 0x00618210
    void SetRumble(float, int);  // 0x00618590
    void SetRumbleEX(float, float);  // 0x00618640
    SlStringT<char> GetDeviceFriendlyName() const;  // 0x006186D0
    SlStringT<char> GetButtonFriendlyName(unsigned int) const;  // 0x00618790
    SlStringT<char> GetAnalogFriendlyName(unsigned int, bool) const;  // 0x00618820

    DWORD m_userIndex; // +0x598
    XINPUT_STATE m_state; // +0x59C
};

int SlInput_IsXInputDevice(const GUID* productIn);  // 0x00618280

extern int g_SlInput_xinputAvailable;                                       // 0x00B147B0 (input on)
