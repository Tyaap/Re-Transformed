#pragma once
#include "SlDirectInput.h"
#include "SlMouse.h"
#ifdef GetClassName
#undef GetClassName  // a <windows.h> A/W macro; here a member name
#endif

// Base class given by hand (docs/Overrides.csv).
class SlMouse_Platform : public SlMouse
{
public:
    virtual void SetPosition(float, float); // 0x00616F80
    virtual void ToClient(float, float, int *, int *); // 0x00616BA0
    virtual void ToNormalised(int, int, float *, float *); // 0x00616C30
    SlMouse_Platform();  // 0x006165D0
    ~SlMouse_Platform();  // 0x006165F0
    void Close();  // 0x00616680
    void SetDefaultRemapTable();  // 0x006166B0
    const char* GetClassName() const;  // 0x006166E0
    // ~SlMouse_Platform();  // 0x006166F0
    void Open();  // 0x00616730
    void ProcessState();  // 0x00616800
    int Init(const void*);  // 0x00616A20
    // ToClient(float, float, int*, int*);  // 0x00616BA0
    // ToNormalised(int, int, float*, float*);  // 0x00616C30
    void GetPosition(unsigned int, float*, float*) const;  // 0x00616CD0
    void Update();  // 0x00616D50
    // SetPosition(float, float);  // 0x00616F80

    DIMOUSESTATE2 m_mouseState; // +0x59C
    IDirectInputDevice8A * m_pDevice; // +0x5B0
};

extern float g_SlInput_screenWidth;                                          // 0x00B15450

extern float g_SlInput_screenHeight;                                         // 0x00B15454
