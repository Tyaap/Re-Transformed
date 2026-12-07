#pragma once
// One of the three start line boost windows (BoostTypeDataStartLine +0x14, the XML groups
// "TriggerCondition1..3" with TriggerTimeRemaining_N / TriggerThreshold_N / BoostLevel_N). Known: the
// offsets and the XML names. Assumed: the struct name.
struct BoostTriggerCondition
{
	float m_triggerTimeRemaining;   // +0x0 the countdown time the window is centred on
	float m_triggerThreshold;       // +0x4 its half width
	unsigned int m_boostLevel;      // +0x8
};
