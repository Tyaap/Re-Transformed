#pragma once
#include "SePointerArray.h"
#include "SlParticleSystem.h"

class SlInstanceParticleEmitter;

// the system's emitter list without this one (the last takes its place)
inline void SlInstanceParticleSystem::RemoveEmitter(SlInstanceParticleEmitter* emitter)
{
	void** item = m_emitters.m_ppData;
	if (item == 0)
	{
		return;
	}
	void** const end = item + m_emitters.m_uCount;
	int index = 0;
	if (item == end)
	{
		return;
	}
	while (*item != emitter)
	{
		++item;
		++index;
		if (item == end)
		{
			return;
		}
	}
	if (index != -1)
	{
		m_emitters.m_ppData[index] = m_emitters.m_ppData[m_emitters.m_uCount - 1];
		--m_emitters.m_uCount;
	}
}
