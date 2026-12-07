// Triggering a queue entry sets its triggered flag and clears the byte
// after it (one 16-bit store).
#include "SlMemory/Common/SlMemory.h"

#include "iSQueuePriTTL.h"

void iSQueueEntryPriTTL::Trigger()
{
	m_triggered = 1;
	m_dead = 0;
}

int iSQueueEntryPriTTL::Update(unsigned int elapsed)
{
	m_age += elapsed;
	if (m_triggered != 0)
	{
		if (m_dead == 0)
		{
			m_playTime -= elapsed;
			if (static_cast<int>(m_playTime) <= 0)
			{
				m_dead = 1;
			}
		}
	}
	else if (m_wait != 0xFFFFFFFF && m_age > m_wait)
	{
		return 0;
	}
	return m_dead != 1;
}

void iSQueueEntryPriTTL::MarkAsDead()
{
	m_dead = 1;
}

iSQueuePriTTL::iSQueuePriTTL()
{
	m_unknown10 = 0;
	m_pCurrent = 0;
	m_drawDebug = 0;
	m_killMatches = 0;
}

iSQueuePriTTL::~iSQueuePriTTL()
{
}

void iSQueuePriTTL::Update(unsigned int elapsed)
{
	for (::std::list< ::iSQueueEntryPriTTL*>::iterator it = m_entries.begin(); it != m_entries.end();)
	{
		::iSQueueEntryPriTTL* const entry = *it;
		if (entry->Update(elapsed) == 0)
		{
			if (entry == m_pCurrent)
			{
				m_pCurrent = 0;
			}
			it = m_entries.erase(it);
			delete entry;
		}
		else
		{
			++it;
		}
	}
	::iSQueueEntryPriTTL* current = m_pCurrent;
	if (current == 0 || (current->m_delay != 0 && current->m_triggered == 0))
	{
		if (m_entries.size() != 0)
		{
			m_pCurrent = m_entries.front();
		}
		else if (current != 0 && current->m_triggered == 0)
		{
			m_pCurrent = 0;
		}
		current = m_pCurrent;
		if (current != 0 && current->m_age > current->m_delay)
		{
			current->Trigger();
		}
	}
	if (m_drawDebug != 0)
	{
		int x = 0x32;
		int y = 0x1E;
		for (::std::list< ::iSQueueEntryPriTTL*>::const_iterator it = m_entries.begin(); it != m_entries.end(); ++it)
		{
			(*it)->DrawDebug(x, y);
		}
	}
}

int iSQueuePriTTL::AddEntry(::iSQueueEntryPriTTL* entry)
{
	for (::std::list< ::iSQueueEntryPriTTL*>::const_iterator it = m_entries.begin(); it != m_entries.end(); ++it)
	{
		::iSQueueEntryPriTTL* const queued = *it;
		if (queued == 0 || !entry->IsMatch(queued))
		{
			continue;
		}
		if (entry->m_dropDuplicate != 0)
		{
			delete entry;
			return 1;
		}
		if (m_killMatches == 1)
		{
			queued->MarkAsDead();
		}
	}
	::std::list< ::iSQueueEntryPriTTL*>::iterator before = m_entries.begin();
	for (; before != m_entries.end(); ++before)
	{
		if (entry->m_priority < (*before)->m_priority)
		{
			break;
		}
	}
	m_entries.insert(before, entry);
	return 1;
}

int iSQueuePriTTL::ClearAllEntries()
{
	for (::std::list< ::iSQueueEntryPriTTL*>::iterator it = m_entries.begin(); it != m_entries.end();)
	{
		::iSQueueEntryPriTTL* const entry = *it;
		it = m_entries.erase(it);
		if (entry != 0)
		{
			delete entry;
		}
	}
	m_pCurrent = 0;
	return 1;
}
