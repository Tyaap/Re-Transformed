#pragma once
// Not from the original game: the uncapped frame rate work (docs/UncappedFrameRatePlanC_240Hz.docx 5.4).
//
// Waits until a performance counter deadline to within a fraction of a millisecond: a waitable timer
// wakes the thread shortly before it (a high resolution timer on Windows 10 1803 and later, 0.5 ms
// early; else an ordinary one at the 1 ms timer period, 1.5 ms early) and the rest is spun. An event
// can end the wait early. One per thread: the timer is the waiter's own.
#include <windows.h>

class SlPreciseWait
{
public:
	SlPreciseWait()
		: m_timer(0), m_frequency(0), m_margin(0), m_highResolution(0)
	{
	}

	~SlPreciseWait()
	{
		if (m_timer != 0)
		{
			CloseHandle(m_timer);
		}
	}

	// Waits until the counter reaches deadline, or until event (0: none) is signalled. Nonzero when the
	// event ended the wait (an auto-reset event is then reset).
	unsigned int Until(__int64 deadline, HANDLE event)
	{
		Init();
		for (;;)
		{
			LARGE_INTEGER now;
			QueryPerformanceCounter(&now);
			__int64 remaining = deadline - now.QuadPart;
			if (remaining <= 0)
			{
				return 0;
			}
			if (remaining > m_margin && m_timer != 0)
			{
				__int64 sleep = remaining - m_margin;
				if (sleep > m_frequency)
				{
					sleep = m_frequency;  // a second at most; the loop comes back for the rest
				}
				LARGE_INTEGER due;
				due.QuadPart = -(sleep * 10000000 / m_frequency);  // relative, in 100 ns units
				if (due.QuadPart == 0)
				{
					due.QuadPart = -1;
				}
				SetWaitableTimer(m_timer, &due, 0, 0, 0, FALSE);
				HANDLE handles[2] = { m_timer, event };
				const DWORD woke = WaitForMultipleObjects(event != 0 ? 2u : 1u, handles, FALSE, INFINITE);
				if (woke == WAIT_OBJECT_0 + 1)
				{
					CancelWaitableTimer(m_timer);
					return 1;
				}
			}
			else
			{
				if (event != 0 && WaitForSingleObject(event, 0) == WAIT_OBJECT_0)
				{
					return 1;
				}
				YieldProcessor();
			}
		}
	}

	// nonzero with a high resolution timer
	unsigned int HighResolution()
	{
		Init();
		return m_highResolution;
	}

private:
	void Init()
	{
		if (m_frequency != 0)
		{
			return;
		}
		LARGE_INTEGER frequency;
		QueryPerformanceFrequency(&frequency);
		m_frequency = frequency.QuadPart > 0 ? frequency.QuadPart : 1;
		typedef HANDLE (WINAPI* CreateTimerEx)(LPSECURITY_ATTRIBUTES, LPCWSTR, DWORD, DWORD);
		const CreateTimerEx create = reinterpret_cast<CreateTimerEx>(GetProcAddress(GetModuleHandleA("kernel32.dll"), "CreateWaitableTimerExW"));
		if (create != 0)
		{
			// CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS
			m_timer = create(0, 0, 0x00000002, 0x001F0003);
		}
		if (m_timer != 0)
		{
			m_highResolution = 1;
			m_margin = m_frequency / 2000;
		}
		else
		{
			m_timer = CreateWaitableTimerA(0, FALSE, 0);
			m_margin = m_frequency * 3 / 2000;
		}
	}

	HANDLE m_timer;
	__int64 m_frequency;
	__int64 m_margin;  // woken this long before the deadline, then spun
	unsigned int m_highResolution;
};
