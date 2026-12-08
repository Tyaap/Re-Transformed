#pragma once
// a listener taken out: it swaps with the last one and the list ends a place earlier
#include "SlPhysics/Common/SlPhysicsManagerClass.h"

class SlPhysicsListener;

inline void SlPhysicsManager::RemoveListener(SlPhysicsListener* listener)
{
	for (unsigned int i = 0; i < m_listeners.m_count; ++i)
	{
		if (m_listeners[i] == listener)
		{
			SlPhysicsListener* const found = m_listeners[i];
			m_listeners[i] = m_listeners[m_listeners.m_count - 1];
			m_listeners[m_listeners.m_count - 1] = found;
			--m_listeners.m_count;
			return;
		}
	}
}
