#pragma once
#include "SlDirectInput.h"
#include "SlGamepad.h"
#ifdef GetClassName
#undef GetClassName  // a <windows.h> A/W macro; here a member name
#endif

// Base class given by hand (docs/Overrides.csv).
class SlGamepad_Platform : public SlGamepad
{
public:
    void Open();  // 0x006177D0 [log-string]
    void Close();  // 0x00617810
    void ProcessState();  // 0x00617840
    void ResetStates();  // 0x006179E0
    SlGamepad_Platform();  // 0x00617A10
    const char* GetClassName() const;  // 0x00617A50
    void Update();  // 0x00617A60
    int Init(const void*);  // 0x00617B30
    void SetDefaultRemapTable();  // 0x00617CE0

    unsigned int m_hatUp; // +0x598
    unsigned int m_hatDown; // +0x59C
    unsigned int m_hatLeft; // +0x5A0
    unsigned int m_hatRight; // +0x5A4
    IDirectInputDevice8A * m_pDevice; // +0x5A8
    DIJOYSTATE2 m_joyState; // +0x5AC
    GUID m_productGuid; // +0x6BC
};
