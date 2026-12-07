#pragma once
// Hand-written. A window's viewport rectangle (SeWindowNode +0x88), in the 0..1000 viewport units.
// The readers copy it whole, then use a part of it.
struct SeWindowRect
{
	float m_left;
	float m_top;
	float m_width;
	float m_height;
};
