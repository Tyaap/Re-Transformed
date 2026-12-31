#pragma once
// What a control mapping reads (ControlInputChannel::m_kind, ControlInputChannel_ReadInput): a gamepad button or keyboard key (1
// or 0), a gamepad analog value, a touch coordinate (or whether there is a touch), or one of the three touch controls
// of the gamepad screen. Guessed: the enumerator names.
enum eControlType
{
	eControlType_Button = 0,
	eControlType_Analog = 1,
	eControlType_Touch = 2,
	eControlType_TouchButton = 3,
	eControlType_TouchSlider = 4,
	eControlType_TouchDial = 5,
};
