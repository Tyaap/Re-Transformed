#pragma once
// The cursors of a cMouseCursor (PC only; names are descriptive).

// one cursor animation: the frames played (start .. end) and how (1 loops)
class MouseCursorAnim
{
public:
	unsigned int m_start;           // +0x0
	unsigned int m_end;             // +0x4
	unsigned int m_mode;            // +0x8

	MouseCursorAnim() : m_start(0), m_end(0), m_mode(0) {}
};

// one cursor (0x2C bytes): its id, the scene object shown and three animations
class MouseCursorRecord
{
public:
	unsigned int m_id;              // +0x0
	unsigned int m_object;          // +0x4 object hash
	MouseCursorAnim m_anims[3];     // +0x8
};
