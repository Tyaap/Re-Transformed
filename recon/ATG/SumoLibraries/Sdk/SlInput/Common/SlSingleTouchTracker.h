#pragma once

class SlTouchPad;

class SlSingleTouchTracker
{
public:
    // Guessed: the names (the old file-local consts). The touch, in m_state; FirstActive the first state of a touch in progress.
    enum
    {
        kState_None = 0,
        kState_Idle = 1,
        kState_Ended = 2,
        kState_FirstActive = 4,
        kState_Pressed = 4,
        kState_Dragging = 5,
        kState_Held = 6,
        kState_Cancelled = 7
    };
    // the m_events bits of the frame (Guessed: the names, the old file-local consts)
    enum
    {
        kEvent_Pressed = 0x1,
        kEvent_Repeat = 0x2,
        kEvent_DragStarted = 0x4,
        kEvent_Tapped = 0x8,
        kEvent_Released = 0x10,
        kEvent_Reset = 0x20,
        kEvent_Repeating = 0x40,
        kEvent_DoubleTap = 0x80,
        kEvent_SingleTap = 0x100,
        kEvent_MultiTap = 0x200,
        kEvent_TapsOver = 0x400,
        kEvent_Dragging = 0x2000,
        kEvent_Down = 0x4000,
        kEvent_TapPending = 0x8000
    };

    ~SlSingleTouchTracker() {}
    void Reset();  // 0x006188C0 [callgraph2]
    SlSingleTouchTracker();  // 0x00618930
    void EndTouch(unsigned int);  // 0x00618970
    void SetEnabled(unsigned int);  // 0x006189A0
    void Update(SlTouchPad*);  // 0x006189E0
    void Update(SlTouchPad*, unsigned int);  // 0x0075B460

    unsigned short m_repeatCount; // +0x0
    unsigned short m_touchId; // +0x2
    unsigned short m_lastFrame; // +0x4
    unsigned short m_events; // +0x6
    unsigned char m_state; // +0x8
    unsigned char m_enabled; // +0x9
    unsigned char m_tapCount; // +0xA
    unsigned char m_suppress; // +0xB
    unsigned long m_tapTicks; // +0xC
    float m_startX; // +0x10
    float m_startY; // +0x14
    float m_x; // +0x18
    float m_y; // +0x1C
    float m_dragX; // +0x20
    float m_dragY; // +0x24
    float m_lastDragX; // +0x28
    float m_lastDragY; // +0x2C
    float m_deltaX; // +0x30
    float m_deltaY; // +0x34
};
