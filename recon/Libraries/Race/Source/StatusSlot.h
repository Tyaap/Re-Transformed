#pragma once
// One of StatusController's 32 timed statuses (8 bytes each). Guessed: the names.
#include "status_type.h"

struct StatusSlot
{
	StatusSlot() : m_timeLeft(0.0f), m_status(status_None) {}

	float m_timeLeft; // +0x0 -1 in a free slot
	status_type m_status; // +0x4 0 in a free slot
};
