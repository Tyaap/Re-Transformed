#pragma once
#include "Libraries/Race/Source/Frontend/cTouchMenuHelper.h"
#include "SlInput/Common/SlSingleTouchTracker.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"

// base IMouseMenu at +0x4
namespace PopupHelper {
class PopupTouch : public ITouchMenu, public IMouseMenu
{
public:
    virtual ~PopupTouch(); // 0x00752810
    virtual void TouchMenu_AreaPressed(unsigned int) override; // 0x00752290
    virtual void TouchMenu_AreaReleased(unsigned int) override; // 0x007522B0

    void Update();
    virtual void MouseMenu_AreaRollOver(unsigned int) override;  // 0x007522D0
    virtual void MouseMenu_AreaClicked(unsigned int) override;  // 0x007522F0

    void Setup();  // 0x007521D0
    // Update();  // 0x00752270
    void Start();  // 0x007528B0

    ::cTouchMenuHelper m_touchHelper; // +0x8
    SlSingleTouchTracker m_tracker; // +0x1C
    ITouchMenu * m_pListener; // +0x54
    IMouseMenu * m_pMouseListener; // +0x58
};

PopupTouch* GetPopupTouch();  // 0x00752310
}
