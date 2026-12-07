#pragma once
// Hand-written: a mouse's position on one input channel (SlMouse +0x598 points at m_numChannels
// of them), in screen units (centred by ResetStates). Known from SlMouse::SetFocusChannel
// and SlMouse_Platform::GetPosition. Guessed: the names. Not verified against the
// running game.

struct SlMousePosition
{
	float m_x;      // +0x0
	float m_y;      // +0x4
};
