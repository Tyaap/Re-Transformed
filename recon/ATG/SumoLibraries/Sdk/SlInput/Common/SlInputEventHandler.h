#pragma once
// SlInputEventHandler: the SlInput event interface (SlInput::SetEventHandler). File name Guessed.
#include "SlCore/Common/SlStringT.h"
#include "SlInputEvent.h"

class SlInputDevice;

class SlInputEventHandler
{
public:
	virtual ~SlInputEventHandler(); // 0x00675900
	virtual void OnEvent(const SlInputDevice&, SlInputEvent::SlEventType, const SlStringT<char>&) {} // 0x004EFBF0
};
