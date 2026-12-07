#pragma once
// Hand-written (docs/Overrides.csv: hand). The parameters an AI behaviour's aim target message
// (0x2A, payload word 2) points at while the racer's controls are flipped: the range of the
// sideways wobble it adds to the steering, the factor on its throttle and the range of the time
// between wobbles. Read by the car, boat and plane track behaviours (BehaviourAIBase).
// Known: the offsets read. Assumed: the names; the first 0x38 bytes are not read by the AI code.
// Not verified against the running game.

struct AIWobbleParams
{
	unsigned char m_unread[0x38];   // +0x00 not read by the AI behaviours
	float m_wobbleMin;              // +0x38
	float m_wobbleMax;              // +0x3C
	float m_throttleScale;          // +0x40
	float m_periodMin;              // +0x44
	float m_periodMax;              // +0x48
};
