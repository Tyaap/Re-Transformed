#pragma once
// The race's stop watches, RaceHandler::m_RaceTime and RaceHandler::m_PostRaceTimer: started with a time limit and no
// time run; the update adds the frame time until it reaches the limit. Guessed: the member names.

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

	float m_fStartTime; // +0x00 the time it was started with
	float m_fTime; // +0x04 the time run so far
	float m_fEndTime; // +0x08 the time it runs to
};
