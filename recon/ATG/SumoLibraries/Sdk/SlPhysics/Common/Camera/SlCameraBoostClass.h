#pragma once
// Hand-written (docs/Overrides.csv: hand). One kick of the boost camera
// (SlCameraComponentBoostInstance keeps ten): while its time is within the definition's field of
// view curve the curve (times its magnitude) gives the offset, then a spring takes the offset back
// to 0; its weight fades while it is not the newest kick.
// Known: the layout (UpdateBoost steps them 0x14 bytes apart). Assumed: the names.

class SlCameraBoost
{
public:
	float m_offset;                         // +0x00 added to the field of view (weighted)
	float m_speed;                          // +0x04 the spring's
	float m_time;                           // +0x08 since the kick
	float m_weight;                         // +0x0C
	float m_magnitude;                      // +0x10 from the boost level
};
