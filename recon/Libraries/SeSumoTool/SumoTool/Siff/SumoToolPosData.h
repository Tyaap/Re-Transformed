#pragma once

// A vertex of what the Sumo Tool draws, as it hands it to a callback: on the screen in 0..1, in
// colour channels of 0..255.
struct PosData
{
	float m_x;          // +0x00
	float m_y;          // +0x04
	float m_z;    // +0x08
	float m_u;          // +0x0C
	float m_v;          // +0x10
	float m_red;        // +0x14
	float m_green;      // +0x18
	float m_blue;       // +0x1C
	float m_alpha;      // +0x20
};
