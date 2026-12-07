#pragma once
#include "SlSingleTouchTracker.h"
#include "SlTouchPadTypes.h"

class SlTouchPad /* public  */
{
public:
    virtual ~SlTouchPad() {} // 0x00612AF0
    virtual void SetPowered(unsigned int, unsigned int); // 0x0079C370
    virtual void SetTransform(float, float, float, float, unsigned int); // 0x00613F60
    virtual void FillInXFormConfig(float*) const {} // 0x0068CB30
    virtual const SlTouch* GetTouch(unsigned int, int) const = 0;
    virtual void ClearAllTouches(int); // 0x006139C0
    virtual void ClearTouch(short, int); // 0x00613A60
    virtual void UpdateTouchDatabase() = 0;

    int GetEndedRange(int index) const;  // 0x0065BAF0 inline (SlInput/Common/SlTouchPad.inl)
    unsigned short GetMovedRange(int index) const;  // 0x0075A8A0 inline (SlInput/Common/SlTouchPad.inl)
    int GetDragRange(int index) const;  // 0x00618900 inline (SlInput/Common/SlTouchPad.inl)

    // ~SlTouchPad();  // 0x006128D0
    void Transform(float*, float, float);  // 0x006138F0
    void ProcessState();  // 0x006139A0
    int OutDragRange(float, float) const;  // 0x00613BA0
    void SetTransformHelper(const float*, unsigned int);  // 0x00613C20
    SlTouchPad();  // 0x00613FD0
    // GetDragRange(int) const;  // 0x00618900
    // GetEndedRange(int) const;  // 0x0065BAF0
    // GetMovedRange(int) const;  // 0x0075A8A0

    SlSingleTouchTracker m_tracker; // +0x4
    float m_xFromX; // +0x3C
    float m_xFromY; // +0x40
    float m_xOffset; // +0x44
    float m_yFromX; // +0x48
    float m_yFromY; // +0x4C
    float m_yOffset; // +0x50
    float m_minX; // +0x54
    float m_minY; // +0x58
    float m_maxX; // +0x5C
    float m_maxY; // +0x60
    unsigned int m_hasTransform; // +0x64
    float m_dragDelay; // +0x68
    float m_dragRangeFactor; // +0x6C
    unsigned int m_doubleTapTicks; // +0x70
    float m_rangeScale; // +0x74
    float m_repeatDelay; // +0x78
    float m_repeatInterval; // +0x7C
    float m_pickupSeconds; // +0x80
    unsigned short m_frame; // +0x84
    unsigned char m_eventCounts[4]; // +0x86
    unsigned short m_events[4][10]; // +0x8A
};

class SlMouseTouchPad : public SlTouchPad
{
public:
    virtual void FillInXFormConfig(float*) const override; // 0x00619B40
    virtual const SlTouch* GetTouch(unsigned int, int) const override; // 0x00619ED0
    virtual void ClearAllTouches(int) override; // 0x00619F10
    virtual void ClearTouch(short, int) override; // 0x00619F70
    virtual void UpdateTouchDatabase() override; // 0x00619B80

    SlMouseTouchPad();  // 0x0061A000

    float m_cursorX; // +0xDC
    float m_cursorY; // +0xE0
    unsigned int m_buttonDown; // +0xE4
    unsigned int m_skipPress; // +0xE8
    unsigned short m_touchId; // +0xEC
    unsigned char m_touching; // +0xEE
    SlTouchRecord m_record; // +0xF0
    SlTouchRecord m_lastRecord; // +0x128
    char m_unknown160[0x1D8];
    unsigned short m_pendingRelease; // +0x338
    char m_pad33A[0x2];
    char m_unknown33C[0x214]; // up to the class size 0x550
};
