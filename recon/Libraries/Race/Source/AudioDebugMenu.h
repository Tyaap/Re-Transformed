#pragma once
#include "SlCore/Common/SlColour.h"

class AudioDebugMenu
{
public:
    // UpdateControls' action (A, B, left / right a step on the value, up / down the page), m_request (opened by
    // the pause handler, back to the pause menu, exit) and the page ids (the page table's titles). Guessed: the names.
    enum
    {
        kAction_None = 0,
        kAction_Select = 1,
        kAction_Back = 2,
        kAction_Decrease = 3,
        kAction_Increase = 4,
        kAction_Up = 5,
        kAction_Down = 6,

        kRequest_None = 0,
        kRequest_Open = 1,
        kRequest_PauseMenu = 2,
        kRequest_Exit = 3,

        kPage_Main = 0,
        kPage_PauseMenu = 1,
        kPage_Volumes = 2,
        kPage_Tweaks = 3,
        kPage_Listener = 4,
        kPage_Doppler = 5,
        kPage_Additional = 6,
        kPage_Exit = 7
    };

    ~AudioDebugMenu();
    static int m_ResponseTime;
    void PrintText(SlColourRGBA colour, float x, float y, const char* text);  // no PC copy (in line in the render pages)
    void RenderMenu();  // 0x00858120
    void Reset();  // 0x00858140
    AudioDebugMenu();  // 0x00858720
    int UpdateControls();  // 0x00858CE0
    void UpdateMenu(float);  // 0x00859350

    unsigned int m_selectedPage; // +0x0
    unsigned int m_pad; // +0x4
    unsigned int m_page; // +0x8
    unsigned int m_request; // +0xC
    char m_unknown10[0x4];
    float m_volumes[9]; // +0x14
    unsigned int m_enabled[9]; // +0x38
    int m_line; // +0x5C
};

extern int g_AudioDistanceMixing_DrawOn;                                      // 0x00C4E838
