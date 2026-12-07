#pragma once
// SePerformanceTimer::Tick (SeClockManagerTypes.h), kept apart so that only the timer users see
// <windows.h> and its A/W macros.
#include "SeClockManagerTypes.h"
#include <windows.h>

inline float SePerformanceTimer::Tick()
{
	if (m_requeryIn < 0.0f)
	{
		QueryPerformanceFrequency(reinterpret_cast<LARGE_INTEGER*>(&m_frequency));
		if (m_frequency != 0)
		{
			m_reciprocal = 1.0 / static_cast<double>(m_frequency);
		}
		m_requeryIn = 10.0f;
	}
	unsigned long long now = 0;
	QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER*>(&now));
	const unsigned long long elapsed = now - m_counter;
	m_counter = now;
	const float step = static_cast<float>(static_cast<double>(elapsed) * m_reciprocal);
	m_requeryIn -= step;
	m_step = step;
	return step;
}
