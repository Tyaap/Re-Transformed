#pragma once
#include "SlCore/Common/SlStringT.h"
#include "SlDirectInput.h"
#include "SlKeyboard.h"
#ifdef GetClassName
#undef GetClassName  // a <windows.h> A/W macro; here a member name
#endif

// Base class given by hand (docs/Overrides.csv).
class SlKeyboard_Platform : public SlKeyboard
{
public:
    SlStringT<char> GetKeyFriendlyName(unsigned int) const;
    SlKeyboard_Platform();  // 0x00617060
    void Open();  // 0x00617210 [log-string]
    void Close();  // 0x00617250
    void ResetStates();  // 0x00617280
    const char* GetClassName() const;  // 0x00617290
    // ~SlKeyboard_Platform();  // 0x006172A0
    void ProcessKeys();  // 0x006172E0
    int Init(const void*);  // 0x00617380
    void Update();  // 0x00617530
    // GetKeyFriendlyName(unsigned int) const;  // 0x006175E0

    IDirectInputDevice8A * m_pDevice; // +0x980
    unsigned char m_keyState[256]; // +0x984
};
