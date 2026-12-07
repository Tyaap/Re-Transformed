#pragma once
// The pieces SeClockManager is built from (SeClockManager.cpp):
// SePerformanceTimer  the performance counter step timer (0x20 bytes; held by SeClockManager and
// SecondaryScreenManager). Each Tick returns the seconds since the last one; the counter frequency is
// queried again whenever ten seconds have passed (the countdown starts at -1, so the first Tick
// queries it)
// SeClockTime         the game time as whole seconds and a fraction (held by SeClockManager);
// Normalise moves whole seconds out of the fraction
// The names are descriptive (no counterpart in the original build).

struct SePerformanceTimer
{
	unsigned long long m_counter;              // +0x00 the counter at the last tick
	unsigned long long m_frequency;              // +0x08
	double m_reciprocal;                    // +0x10 seconds per count
	float m_requeryIn;                      // +0x18 seconds until the frequency is queried again
	float m_step;                           // +0x1C the last tick's seconds

	SePerformanceTimer() : m_counter(0), m_frequency(0), m_reciprocal(0.0), m_requeryIn(-1.0f), m_step(0.0f)
	{
	}

	inline float Tick();                    // the seconds since the last tick (SePerformanceTimerTick.h)
};

struct SeClockTime
{
	unsigned int m_seconds;                 // +0x00
	float m_fraction;                       // +0x04

	SeClockTime() : m_seconds(0), m_fraction(0.0f)
	{
	}
	SeClockTime(unsigned int seconds, float fraction) : m_seconds(seconds), m_fraction(fraction)
	{
		Normalise();
	}

	void Normalise();                       // 0x0050BB60
};
