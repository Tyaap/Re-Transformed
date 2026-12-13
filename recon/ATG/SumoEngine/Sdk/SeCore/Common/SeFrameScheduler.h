#pragma once
// Not from the original game: the uncapped frame rate work (docs/UncappedFrameRate_Status.md).
//
// Decides, once per pass of the loop (SeApp::RunTickGroupFrame), how many simulation ticks are due. Ticks sit on an
// absolute timeline, tick k due at t0 + k / rate (in performance counter units, computed exactly, so the spacing
// does not drift however long the game runs). A pass that falls behind by more than the catch-up limit drops the
// backlog and starts the timeline again from now, as the clock's 0.066 s clamp did for a slow frame. Real time only:
// pause and slow motion are the clock's business, the update still has to run for the menus.
//
// Header only and free of engine types, so the tests can build it on its own.

class SeFrameScheduler
{
public:
	SeFrameScheduler()
		: m_frequency(1), m_rate(60), m_maxCatchUp(4), m_start(0), m_next(1), m_lastDue(0), m_started(0), m_restarted(0)
	{
	}

	// rate: ticks per second. frequency: counter units per second. maxCatchUp: the most ticks one
	// pass may owe before the backlog is dropped.
	void Configure(__int64 frequency, unsigned int rate, unsigned int maxCatchUp)
	{
		m_frequency = frequency > 0 ? frequency : 1;
		m_rate = rate != 0 ? rate : 60;
		m_maxCatchUp = maxCatchUp != 0 ? maxCatchUp : 1;
		m_started = 0;
	}

	// The timeline restarted at now: tick 1 falls one period later. Used on start, after a load or
	// a long stall, and when the rate changes.
	void Restart(__int64 now)
	{
		m_start = now;
		m_next = 1;
		m_lastDue = now;
		m_started = 1;
	}

	// The number of ticks due at now (at most maxCatchUp); they count as consumed. The first call starts the
	// timeline and owes one tick, so the game updates at once as the original did.
	unsigned int TakeDue(__int64 now)
	{
		m_restarted = 0;
		if (m_started == 0)
		{
			Restart(now);
			return 1;
		}
		unsigned int due = 0;
		while (Deadline(m_next) <= now)
		{
			++due;
			++m_next;
			if (due > m_maxCatchUp)
			{
				// too far behind: the backlog dropped, the timeline started again from now
				Restart(now);
				m_restarted = 1;
				return m_maxCatchUp;
			}
		}
		if (due != 0)
		{
			m_lastDue = Deadline(m_next - 1);
		}
		return due;
	}

	// How far now is between the last tick consumed and the next, 0 to 1 (render interpolation).
	float Alpha(__int64 now) const
	{
		const __int64 next = Deadline(m_next);
		const __int64 span = next - m_lastDue;
		if (span <= 0 || now <= m_lastDue)
		{
			return 0.0f;
		}
		if (now >= next)
		{
			return 1.0f;
		}
		return static_cast<float>(static_cast<double>(now - m_lastDue) / static_cast<double>(span));
	}

	// When the last tick consumed fell due.
	__int64 LastDeadline() const
	{
		return m_lastDue;
	}

	// When the next tick falls due (for a paced wait).
	__int64 NextDeadline() const
	{
		return Deadline(m_next);
	}

	unsigned int Rate() const
	{
		return m_rate;
	}

	// Nonzero when the last TakeDue dropped a backlog: the ticks it gave are owed from before the restart, not due
	// one period apart before LastDeadline.
	unsigned int Restarted() const
	{
		return m_restarted;
	}

private:
	// tick k's deadline: t0 + k * frequency / rate, split so that k * frequency cannot overflow
	__int64 Deadline(unsigned __int64 k) const
	{
		const unsigned __int64 seconds = k / m_rate;
		const unsigned __int64 rest = k % m_rate;
		return m_start + static_cast<__int64>(seconds) * m_frequency + (static_cast<__int64>(rest) * m_frequency) / m_rate;
	}

	__int64 m_frequency;
	unsigned int m_rate;
	unsigned int m_maxCatchUp;
	__int64 m_start;
	unsigned __int64 m_next;  // the first tick not yet consumed
	__int64 m_lastDue;        // the deadline of the last tick consumed
	unsigned int m_started;
	unsigned int m_restarted;
};
