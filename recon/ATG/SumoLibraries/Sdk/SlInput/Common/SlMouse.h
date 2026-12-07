#pragma once
#include "SlMousePosition.h"
#include "SlGamepad.h"

// Base class given by hand (docs/Overrides.csv).
class SlMouse : public SlGamepad
{
public:
    virtual unsigned int GetType() { return SlInputDeviceType_Mouse; }  // slot 8, 0x0052CCC0 (folded: return 1)
    virtual void SetChannelPosition(unsigned int, float, float); // 0x00616D10
    // SetChannelPosition(unsigned int, float, float);  // 0x00616D10
    void Close();  // 0x00619830
    ~SlMouse();  // 0x00619840
    void SetFocusChannel(unsigned int);  // 0x00619880
    // ~SlMouse();  // 0x00619900
    void ResetStates();  // 0x006199B0
    SlMouse();  // 0x00619A00
    void Remove(bool);  // 0x00619AA0
    void Add();  // 0x00619B00

    SlMousePosition * m_pMousePositions; // +0x598
};
