#pragma once
// One touch the Windows touch pad tracks (ten of them, and their last-frame copies). Guessed: the names.

// SlTouch::m_flags (the high bits are the trackers'). Guessed: the names.
enum
{
	kTouch_New = 1,  // began this frame
	kTouch_Down = 2,
	kTouch_WasDown = 4,  // down the frame before too
	kTouch_Moved = 8,
	kTouch_Claimed = 0x10,
	kTouch_PadBits = 0xF  // the pad's own ones
};

// A touch as a touch pad hands it out (SlTouchPad::GetTouch): the part of the touch record after
// its raw coordinates. Flags: 2 down (cleared once it ends), 0x10 claimed by a tracker's tap, the
// low bits the platform pad's own bookkeeping.
struct SlTouch
{
	float m_x; // +0x00 through the pad's transform
	float m_y; // +0x04
	float m_startX; // +0x08
	float m_startY; // +0x0C
	float m_heldSeconds; // +0x10
	unsigned short m_frame; // +0x14 the pad's frame number when it began
	unsigned short m_startId; // +0x16
	unsigned char m_touchState; // +0x18 (record +0x34)  Guessed: the name.
	unsigned char m_flags; // +0x19
	unsigned char m_pad1A[2];
};

// SlTouchRecord::m_id. Guessed: the names.
enum
{
	kTouchId_SlotMask = 0xF,
	kTouchId_CountStep = 0x10,
	kTouchId_CountMask = 0xFFF0  // 0: the record is free
};

struct SlTouchRecord
{
	unsigned long m_startTicks; // +0x00 GetTickCount when the touch began
	unsigned long m_lastTicks; // +0x04 and when it last moved
	float m_x; // +0x08 client coordinates
	float m_y; // +0x0C
	float m_startX; // +0x10
	float m_startY; // +0x14
	unsigned short m_id; // +0x18 slot in the low four bits, a use count above
	unsigned char m_state; // +0x1A 0 none, 1 began, 2 held, 3 ending
	unsigned char m_pad1B;
	SlTouch m_touch; // +0x1C what GetTouch hands out
};
