#pragma once

class IMouseMenu;
class SlInputDevice;
class TouchArea;
class cTouchAreaList;

class cMouseMenuHelper
{
public:
    ~cMouseMenuHelper();
    cMouseMenuHelper();
    void Start();  // 0x00747260
    void Stop();  // 0x00747270
    int UpdateArea(TouchArea*, unsigned int, float, float, unsigned int, unsigned int, int*);  // 0x007472E0
    void SetDefaultMouse();  // 0x00747750
    // cMouseMenuHelper();  // 0x00747790
    void Update(unsigned int);  // 0x007477E0

    IMouseMenu * m_pListener; // +0x0
    ::cTouchAreaList * m_pAreas; // +0x4
    SlInputDevice * m_pMouse; // +0x8
    unsigned int m_lastHeld; // +0xC
    int m_hovering; // +0x10
    float m_x; // +0x14
    float m_y; // +0x18
    int m_hideCursor; // +0x1C
};
