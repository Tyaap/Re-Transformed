#pragma once
// Hand-written (docs/Overrides.csv: include;RaceHandler;StopWatchTimer.h): the race's stop watches, RaceHandler::m_RaceTime and
// RaceHandler::m_PostRaceTimer, 0x0C bytes each (the constructor zeroes the three floats).
// Known (PC): SetInitialRaceState starts the race watch at the time limit with no time run; the race update adds the frame time
// and ends the race when it reaches the limit; the post-race watch is started the same way with the results countdown. The
// dynamic initializers of the two only register their (empty) destructors: the constructor leaves no code.
// Guessed: the member names.

struct StopWatchTimer
{
	StopWatchTimer()
		: m_fStartTime(0.0f),
		m_fTime(0.0f),
		m_fEndTime(0.0f)
	{
	}

	~StopWatchTimer()
	{
	}

	float m_fStartTime;     // +0x00 the time it was started with
	float m_fTime;          // +0x04 the time run so far
	float m_fEndTime;       // +0x08 the time it runs to
};
