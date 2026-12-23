// The CRI sample timer for the PC: the time since its start, in milliseconds.
//
// Not in the original, which added up the game's frame time at each reading. The readings are on the render thread, where
// the frame time seen is a 60 Hz tick's or a faster tick's as it happens (SeClockManager.h), so the movies ran fast. The
// movies' sound plays in real time.
#include "CriSmpTimer.h"
#include "CriSmpTimerLoc.h"
#include "SlMemory/Common/SlMemory.h"
#include <new>
#include <stdio.h>

// a timer from the game's allocator, started
CriSmpTimerLoc* criSmpTimerLoc_Create()
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	CriSmpTimerLoc* const self = new (g_pGlobalAllocator->Alloc(sizeof(CriSmpTimerLoc), 4, 0, 0)) CriSmpTimerLoc;
	QueryPerformanceFrequency(&self->m_frequency);
	QueryPerformanceCounter(&self->m_startCount);
	self->m_running = 0;
	self->Start();
	return self;
}

void CriSmpTimerLoc::Destroy()
{
	if (this != 0)
	{
		delete this;
	}
}

void CriSmpTimerLoc::Start()
{
	QueryPerformanceCounter(&m_startCount);
	m_running = 1;
}

void CriSmpTimerLoc::Stop()
{
	QueryPerformanceCounter(&m_stopCount);
	m_running = 0;
}

// the seconds from the start, to the stop when stopped
float CriSmpTimerLoc::GetElapsed()
{
	unsigned __int64 time;
	unsigned __int64 unit;
	GetTime(&time, &unit);
	return static_cast<float>(static_cast<double>(time) / static_cast<double>(unit));
}

void CriSmpTimerLoc::Print()
{
	const float elapsed = GetElapsed();
	printf("Elapse Time = %f\n", static_cast<double>(elapsed));
}

// the start moved later: the time goes back by that much (at most to 0)
void CriSmpTimerLoc::Delay(unsigned __int64 ms)
{
	LARGE_INTEGER now;
	QueryPerformanceCounter(&now);
	m_startCount.QuadPart += static_cast<__int64>(ms) * m_frequency.QuadPart / 1000;
	if (m_startCount.QuadPart > now.QuadPart)
	{
		m_startCount = now;
	}
}

void CriSmpTimerLoc::GetTime(unsigned __int64* time, unsigned __int64* unit)
{
	LARGE_INTEGER now = m_stopCount;
	if (m_running != 0)
	{
		QueryPerformanceCounter(&now);
	}
	*unit = 1000;
	*time = static_cast<unsigned __int64>((now.QuadPart - m_startCount.QuadPart) * 1000 / m_frequency.QuadPart);
}
