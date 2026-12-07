#pragma once
// Hand-written. One touch the Windows touch pad tracks (SlTouchPad_Platform +0x124, ten of them,
// 0x38 bytes; their last-frame copies at +0x354).
// Known: the size and the members SlTouchPad_Platform's constructor, QueueTouchInput,
// UpdateTouchDatabase, GetTouch and ClearTouch use. Guessed: the names; +0x34 (cleared with each
// new position). Not verified against the running game.

// A touch as a touch pad hands it out (SlTouchPad::GetTouch): the part of the touch record after
// its raw coordinates. Flags: 2 down (cleared once it ends), 0x10 claimed by a tracker's tap, the
// low bits the platform pad's own bookkeeping.
struct SlTouch
{
	float m_x;                              // +0x00 through the pad's transform
	float m_y;                              // +0x04
	float m_startX;                         // +0x08
	float m_startY;                         // +0x0C
	float m_heldSeconds;                    // +0x10
	unsigned short m_frame;                 // +0x14 the pad's frame number when it began
	unsigned short m_startId;               // +0x16
	unsigned char m_touchState;                 // +0x18 (record +0x34)  Guessed: the name.
	unsigned char m_flags;                  // +0x19
	unsigned char m_pad1A[2];
};

struct SlTouchRecord
{
	unsigned long m_startTicks;             // +0x00 GetTickCount when the touch began
	unsigned long m_lastTicks;              // +0x04 and when it last moved
	float m_x;                              // +0x08 client coordinates
	float m_y;                              // +0x0C
	float m_startX;                         // +0x10
	float m_startY;                         // +0x14
	unsigned short m_id;                    // +0x18 slot in the low four bits, a use count above
	unsigned char m_state;                  // +0x1A 0 none, 1 began, 2 held, 3 ending
	unsigned char m_pad1B;
	SlTouch m_touch;                      // +0x1C what GetTouch hands out
};
