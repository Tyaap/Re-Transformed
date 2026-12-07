#pragma once
// Hand-written. The system's emitter removal: a header function; out of line on the
// PC at 0x0061E170, with its first user SlParticleEmitter.cpp.
#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SePointerArray.h"
#include "SlParticle/Common/SlParticleSystem.h"

class SlInstanceParticleEmitter;

// the system's emitter list without this one (the last takes its place)
inline void SlInstanceParticleSystem::RemoveEmitter(SlInstanceParticleEmitter* emitter)
{
	SePointerArray& emitters = m_emitters;
	void** item = emitters.m_ppData;
	if (item == 0)
	{
		return;
	}
	void** const end = item + emitters.m_uCount;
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
		emitters.m_ppData[index] = emitters.m_ppData[emitters.m_uCount - 1];
		--emitters.m_uCount;
	}
}
