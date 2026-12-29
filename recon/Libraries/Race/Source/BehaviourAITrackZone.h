#pragma once
// The flags of the AI speed zone and catch-up messages (Message::m_payload[1], sent by the track's AI trigger zones). Guessed: the
// names.
enum
{
	AIZoneFlag_Boost = 1,
	AIZoneFlag_CanDrift = 2,
	AIZoneFlag_NoOvertake = 0x20
};
