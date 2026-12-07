// Identifiers that are not from the matched symbols are
// descriptive guesses: StatusSlot, m_slots, m_timeLeft, m_status, m_activeStatusMask,
// kNumStatusSlots, kNoTimeLeft, ::status_None and all locals.
//
// Layout of StatusController (0x104 bytes), as used by all five functions:
//   0x000  32 slots of { float time left; status_type status }   (8 bytes each)
//   0x100  OR of the status_type values currently held in the slots
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Race/Source/StatusEffect.h"

namespace
{
	const int kNumStatusSlots = 0x20;
	const float kNoTimeLeft = -1.0f;                       // 0xBF800000, stored in a free slot
}

// the slot holding this status, or -1 (no PC copy: in line in ClearStatus, GetTimeLeft and SetStatus)
int StatusController::FindStatus(status_type status)
{
	for (int i = 0; i < kNumStatusSlots; ++i)
	{
		if (m_slots[i].m_status == status)
		{
			return i;
		}
	}
	return -1;
}

// the first free slot, or -1 (no PC copy: in line in SetStatus)
int StatusController::FindClear()
{
	for (int i = 0; i < kNumStatusSlots; ++i)
	{
		if (m_slots[i].m_status == ::status_None)
		{
			return i;
		}
	}
	return -1;
}

// UpdateStatus: each of the 32 timed statuses ({time left, flag}, 8 bytes each) that is set counts
// down; when it runs out its flag leaves the status mask and the slot is freed.
void StatusController::UpdateStatus(float dt)
{
	for (unsigned int i = 0; i < 32; ++i)
	{
		float& time = m_slots[i].m_timeLeft;
		::status_type& flag = m_slots[i].m_status;
		if (static_cast<int>(flag) > 0)
		{
			time = time - dt;
			if (time <= 0.0f)
			{
				m_activeStatusMask &= ~static_cast<unsigned int>(flag);
				flag = ::status_None;
			}
		}
	}
}

void StatusController::ClearAllStatus()
{
	m_activeStatusMask = 0;
	for (int i = 0; i < kNumStatusSlots; ++i)
	{
		m_slots[i].m_timeLeft = kNoTimeLeft;
		m_slots[i].m_status = ::status_None;
	}
}

StatusController::StatusController()
{
	ClearAllStatus();
}

void StatusController::ClearStatus(status_type status)
{
	const int slot = FindStatus(status);
	if (slot >= 0)
	{
		m_activeStatusMask &= ~static_cast<unsigned int>(status);
		m_slots[slot].m_timeLeft = kNoTimeLeft;
		m_slots[slot].m_status = ::status_None;
	}
}

float StatusController::GetTimeLeft(status_type status)
{
	const int slot = FindStatus(status);
	if (slot >= 0)
	{
		return m_slots[slot].m_timeLeft;
	}
	return 0.0f;
}

void StatusController::SetStatus(status_type status, float time)
{
	const int slot = FindStatus(status);
	if (slot >= 0)
	{
		// already active: only the time is replaced
		m_slots[slot].m_timeLeft = time;
		return;
	}

	const int freeSlot = FindClear();
	if (freeSlot >= 0)
	{
		m_slots[freeSlot].m_status = status;
		m_slots[freeSlot].m_timeLeft = time;
		m_activeStatusMask |= static_cast<unsigned int>(status);
	}
}
