#pragma once
// Which button state a control function reads (ControlScheme::GetInputAmount, ControlInputChannel_ReadInput): a gamepad
// channel / keyboard key / touch is read as just pressed (IsChannelPressed, GetKeyPressed, the drag range), held down
// (IsChannelDown, GetKeyWord, the moved range) or just released (IsChannelReleased, GetKeyReleased, the ended range).
// Guessed: the enumerator names.
enum eControlButtonType
{
	eControlButtonType_Pressed = 0,
	eControlButtonType_Down = 1,
	eControlButtonType_Released = 2,
};
