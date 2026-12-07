#pragma once
#include "cMouseMenuHelper.h"
#include "cTouchMenuHelper.h"
#include "cTouchAreaList.h"
#include "SlInput/Common/SlSingleTouchTracker.h"
#include "cFrontEndScene.h"

class cLicenceStickerAssign : public ::cFrontEndScene
{
public:
    virtual ~cLicenceStickerAssign(); // 0x008CF7A0
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x008CF6B0
    virtual void PreUpdate() override; // 0x008CF280
    virtual void Update() override; // 0x008CF580
    virtual void PostUpdate() override; // 0x008CEF60
    virtual void ClearData() override; // 0x0086C790
    virtual void Finish() override; // 0x008CF190

    static unsigned int m_uiSelectedPos;  // 0x00BB3C50

    void HandleMovement(unsigned int);  // 0x008CEEA0 [callgraph2]
    void OverrideStickers();  // 0x008CF010
    cLicenceStickerAssign();  // 0x008CF700 [file-fp]

    unsigned char m_goBack; // +0x1C
    ::cMouseMenuHelper m_mouseHelper; // +0x20
    ::cTouchMenuHelper m_touchHelper; // +0x40
    ::cTouchAreaList m_areas; // +0x54
    SlSingleTouchTracker m_tracker; // +0x1D58
};
