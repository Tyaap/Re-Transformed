// A user's presence: the data (an id string, two text strings, a wide text and the fields around them)
// and the presence that asks its callback for new data at each update.
#include "Libraries/SumoPlatform/Common/SumoUser.h"
#include <stddef.h>

SumoPresenceData::SumoPresenceData(const SumoPresenceData& other)
	: m_id(other.m_id),
	m_unknown20(other.m_unknown20),
	m_unknown24(other.m_unknown24),
	m_text28(other.m_text28),
	m_text48(other.m_text48),
	m_unknown68(other.m_unknown68),
	m_unknown6C(other.m_unknown6C),
	m_wideText70(other.m_wideText70),
	m_unknown90(other.m_unknown90),
	m_unknown94(other.m_unknown94),
	m_unknown98(other.m_unknown98)
{
}

SumoPresenceData::~SumoPresenceData()
{
}

bool SumoPresenceData::operator==(const SumoPresenceData& other) const
{
	bool equal = false;
	if (m_id == other.m_id
		&& m_unknown20 == other.m_unknown20
		&& m_unknown24 == other.m_unknown24
		&& m_text28 == other.m_text28
		&& m_text48 == other.m_text48
		&& m_unknown68 == other.m_unknown68
		&& m_unknown6C == other.m_unknown6C
		&& m_wideText70 == other.m_wideText70
		&& m_unknown90 == other.m_unknown90
		&& m_unknown94 == other.m_unknown94
		&& m_unknown98 == other.m_unknown98)
	{
		equal = true;
	}
	return equal;
}

SumoPresence::SumoPresence() : m_callback(0)
{
	m_info.m_id = "NOT_SET";
}

SumoPresence::~SumoPresence()
{
}

void SumoPresence::Update(SumoUser* user)
{
	m_lock.Lock();
	if (m_callback != 0)
	{
		const SumoPresenceData info = m_callback(user);
		info == m_info;
	}
	m_lock.Unlock();
}
