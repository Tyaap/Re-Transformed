#pragma once

class SlBarrelRollRamp
{
public:
	float m_offset; // +0x0
	int m_active; // +0x4
	int m_invalid[2]; // +0x8
	int m_started; // +0x10
	float m_value; // +0x14
	float m_scale; // +0x18
	float m_amount; // +0x1C
	float m_completeFraction; // +0x20
	float m_alternate; // +0x24
	float m_time; // +0x28
	float m_duration; // +0x2C
	float m_angle; // +0x30
	int m_type; // +0x34
	// Not in the original: the direction pressed; a drifting plane turns m_type from it (SlAeroplane::TriggerBarrelRoll)
	int m_pressedType;
};
