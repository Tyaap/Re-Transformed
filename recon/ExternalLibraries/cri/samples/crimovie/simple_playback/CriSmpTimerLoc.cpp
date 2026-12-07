// with the timer's creation beside them in the image (decomp/_unsorted/sub_004D0000.cpp).
// The CRI sample timer for the PC: the game's frame time added up.
//
// Names other than the classes' are descriptive guesses.
//
// Its time is the game's frame time added up (0x00E9A9D0), in milliseconds.
#include "CriSmpTimer.h"
#include "CriSmpTimerLoc.h"
#include "SlMemory/Common/SlMemory.h"
#include <new>
#include <stdio.h>

extern "C"
{
	float g_criSmpTimer_Elapsed;                                    // 0x00E9A9D0
}

float CriSmpTimer_GetGameTime();   // the game's frame time (MoviePlayer2.cpp)

// a timer from the game's allocator, started
CriSmpTimerLoc* criSmpTimerLoc_Create()
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	CriSmpTimerLoc* const self = new (g_pGlobalAllocator->Alloc(0x28, 4, 0, 0)) CriSmpTimerLoc;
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
	g_criSmpTimer_Elapsed = 0.0f;
	QueryPerformanceCounter(&m_startCount);
	m_running = 1;
}

void CriSmpTimerLoc::Stop()
{
	QueryPerformanceCounter(&m_stopCount);
	m_running = 0;
}

float CriSmpTimerLoc::GetElapsed()
{
	return CriSmpTimer_GetGameTime();
}

void CriSmpTimerLoc::Print()
{
	const float elapsed = GetElapsed();
	printf("Elapse Time = %f\n", static_cast<double>(elapsed));
}

// the frame time added to the time; the time in milliseconds
void CriSmpTimerLoc::GetTime(unsigned __int64* time, unsigned __int64* unit)
{
	const float frame = CriSmpTimer_GetGameTime();
	*unit = 1000;
	g_criSmpTimer_Elapsed = frame + g_criSmpTimer_Elapsed;
	*time = static_cast<__int64>(g_criSmpTimer_Elapsed * 1000.0);
}
