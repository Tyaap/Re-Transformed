#pragma once
// Hand-written: the mapping tables of an input device (SlInputDevice). A channel pair maps raw
// button bits or a raw analog value onto the device's own (SlInputDevice::SetChannelMappings,
// +0x1D4 buttons, +0x268 analogs); an analog mapping shapes one analog channel
// (SlInputDevice::SetButtonMappings, at +0x36C; SlGamepad::UpdateState applies them).
// The platform tables hand both in as words, the dead zone as float bits.
// Guessed: the names (from how SlGamepad::UpdateState uses the entries). Not verified against
// the running game.

struct SlInputChannelPair
{
	unsigned int m_from;    // +0x0 the raw bits / raw analog index
	unsigned int m_to;      // +0x4 the device's bits / analog channel
};

struct SlInputAnalogMapping
{
	// m_kind: Negate flips; DeadZone keeps the part above the dead zone (scaled); Centre maps 0 .. 1 to -1 .. 1;
	// Round a two axis dead zone with m_otherChannel; Half keeps one half of 2v - 1; Button the held bits in
	// m_otherChannel as 0 / 1.
	enum
	{
		kShape_Direct = 0,
		kShape_Negate = 1,
		kShape_DeadZone = 2,
		kShape_DeadZoneNegate = 3,
		kShape_Centre = 4,
		kShape_CentreDeadZone = 5,
		kShape_Round = 6,
		kShape_CentreNegate = 7,
		kShape_CentreDeadZoneNegate = 8,
		kShape_RoundNegate = 9,
		kShape_HalfPositive = 10,
		kShape_HalfNegative = 11,
		kShape_Button = 12
	};

	unsigned int m_channel;         // +0x0 the analog channel shaped
	unsigned int m_kind;            // +0x4 kShape_
	union
	{
		float m_deadZone;           // +0x8
		unsigned int m_deadZoneBits;
	};
	unsigned int m_otherChannel;    // +0xC the second axis of a round dead zone (Round / RoundNegate), else 0xFFFFFFFF
};
