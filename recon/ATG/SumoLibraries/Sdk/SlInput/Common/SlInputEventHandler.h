#pragma once
// SlInputEventHandler: the SlInput event interface (SlInput::SetEventHandler). Split out of Race/Source/GameManager.h (f898);
// header-inline on the Wii U (weak copies in GameManager.cpp's run). File name Guessed.
#include "SlCore/Common/SlStringT.h"
#include "SlInput/Common/SlInputEvent.h"

class SlInputDevice;

class SlInputEventHandler
{
public:
    virtual ~SlInputEventHandler(); // 0x00675900
    virtual void OnEvent(const SlInputDevice&, SlInputEvent::SlEventType, const SlStringT<char>&) {} // 0x004EFBF0
};
