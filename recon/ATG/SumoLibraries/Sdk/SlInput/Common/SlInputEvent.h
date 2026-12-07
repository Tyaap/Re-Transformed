#pragma once
// Hand-written. The device events SlInput::SendEvent hands to the event handler (SlInputEventHandler::OnEvent),
// each with its text. The type and namespace are the original's (Wii U symbol
// SendEvent__7SlInputSFRC13SlInputDeviceQ2_12SlInputEvent11SlEventTypeRC18SlStringT__tm__2_c); the enumerator names
// are guessed from the texts the platform devices send with them; 1 is never sent.
namespace SlInputEvent
{
	enum SlEventType
	{
		SlEventType_Disconnected = 0,	// " ... device has been removed. "
		SlEventType_Connected = 2,		// " ... device has been re-inserted. "
		SlEventType_Lost = 3,			// " ... device lost focus, attempting acquire. "
		SlEventType_Acquired = 4		// " ... device had lost focus, focus re-acquired. "
	};
}
