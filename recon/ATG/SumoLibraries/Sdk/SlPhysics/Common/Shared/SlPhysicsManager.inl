#pragma once
// Hand-written. A listener taken out: it swaps with the last one and the list ends a place earlier. A
// header function; out of line on the PC at 0x006F5E90, with its one user World.cpp.
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"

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
