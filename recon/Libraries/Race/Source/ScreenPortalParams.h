#pragma once
// Hand-written. The animated values of a screen portal (ScreenPortalSgNode keeps them at +0x8C and
// the copy the render side reads at +0xA0; sent to the render thread as one 20-byte block).
// Not verified against the running game. The names are assumed.

struct ScreenPortalParams
{
	float m_alpha;                  // +0x00
	float m_sine;                   // +0x04 of the rotation angle
	float m_cosine;                 // +0x08
	float m_angle;                  // +0x0C
	unsigned int m_unknown10;      // +0x10
};
