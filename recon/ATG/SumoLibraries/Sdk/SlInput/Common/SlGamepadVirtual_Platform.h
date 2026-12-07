#pragma once
#include "SlGamepadMapping.h"
#include "SlGamepad.h"

class SlTouchPad;
#ifdef GetClassName
#undef GetClassName  // a <windows.h> A/W macro; here a member name
#endif

// Base class given by hand (docs/Overrides.csv).
class SlGamepadVirtual_Platform : public SlGamepad
{
public:
    SlTouchPad* GetTouchPad(int index) const { if (index >= 0 && index < static_cast<int>(m_touchConnected)) { return m_pTouchPads[index]; } return 0; }  // 0x00611130 (inline: in line in ControlMapping_ReadInput 0x0075B8C2, the COMDAT copy at its other sites)
    int Init(int);  // 0x006110D0
    void SetDefaultRemapTable();  // 0x00611100
    // GetTouchPad(int) const;  // 0x00611130
    void Update();  // 0x00611160
    int IsMappedButtonDown(int);  // 0x00611200
    float GetMappedAnalog(int);  // 0x006112C0
    void ProcessState();  // 0x006113C0
    int UsesDevice(SlInputDevice*) const;  // 0x00611630
    void ClearMappings();  // 0x00611830
    SlGamepadVirtual_Platform();  // 0x00611940
    const char* GetClassName() const;  // 0x006119E0
    // ~SlGamepadVirtual_Platform();  // 0x006119F0
    // ~SlGamepadVirtual_Platform();  // 0x00611AE0
    int MapButton(SlInputDevice*, unsigned int, unsigned int, unsigned int, int);  // 0x00611B20
    int MapAnalog(SlInputDevice*, unsigned int, unsigned int, unsigned int, int);  // 0x00611C80

    ::std::vector<SlGamepadMapping > m_analogMappings; // +0x598
    ::std::vector<SlGamepadMapping > m_buttonMappings; // +0x5A8
    int m_index; // +0x5B8
    SlInputDevice * m_pLastUsed; // +0x5BC
    int m_lastUsedIsTouch; // +0x5C0
};

#ifdef GetClassName
#undef GetClassName  // a <windows.h> A/W macro; here a member name
#endif

// Base class given by hand (docs/Overrides.csv).
class SlGamepadMenu_Platform : public SlGamepad
{
public:
    SlGamepadMenu_Platform();  // 0x00610820
    void Close();  // 0x00610860
    void SetDefaultRemapTable();  // 0x006108B0
    void SetKeyboard(SlInputDevice*);  // 0x006108E0
    void SetGamepad(SlInputDevice*);  // 0x00610B00
    int HasSubPads() const;  // 0x00610C00
    const char* GetClassName() const;  // 0x00610C60
    unsigned int GetType();  // 0x00610C70
    // ~SlGamepadMenu_Platform();  // 0x00610C80
    void Open();  // 0x00610CC0
    void Update();  // 0x00610CF0
    void ProcessState();  // 0x00610D80

    SlGamepadVirtual_Platform * m_pSubPads[2]; // +0x598
    unsigned int m_subPadActive[2]; // +0x5A0
    unsigned int m_lastUsed; // +0x5A8
    unsigned int m_type; // +0x5AC
};
