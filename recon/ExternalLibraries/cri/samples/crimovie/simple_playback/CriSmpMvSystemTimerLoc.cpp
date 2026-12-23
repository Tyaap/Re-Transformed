// The CRI Movie sample system timer for the PC: a CriSmpTimer that can be paused.
//
// Names other than the class's are descriptive guesses.
#include "CriSmpMvSystemTimerLoc.h"
#include "CriSmpTimerLoc.h"
#include "SlMemory/Common/SlMemory.h"
#include <stddef.h>

CriSmpTimerLoc* criSmpTimerLoc_Create();  // 0x004DE890

CriSmpMvSystemTimerLoc::~CriSmpMvSystemTimerLoc()
{
}

void CriSmpMvSystemTimerLoc::Destroy()
{
	m_heap = 0;
	if (m_pTimer != 0)
	{
		m_pTimer->Destroy();
	}
	delete this;
}

void CriSmpMvSystemTimerLoc::Start()
{
	if (m_pTimer == 0)
	{
		m_pTimer = criSmpTimerLoc_Create();
	}
	if (m_pTimer != 0)
	{
		m_pausedTime = 0;
		m_pTimer->Start();
	}
}

void CriSmpMvSystemTimerLoc::Stop()
{
	if (m_pTimer != 0)
	{
		m_pTimer->Stop();
		m_pausedTime = 0;
	}
}

// paused: the timer stopped and its time kept; resumed: the timer started again
void CriSmpMvSystemTimerLoc::Pause(int paused)
{
	if (m_pTimer != 0 && m_paused != paused)
	{
		if (paused == 1)
		{
			m_pTimer->Stop();
			m_pTimer->GetTime(&m_lastTime, &m_unit);
			m_pausedTime += m_lastTime;
			m_paused = 1;
			return;
		}
		m_pTimer->Start();
		m_paused = paused;
	}
}

// the time: the timer's since it started again, after the time before the pause
void CriSmpMvSystemTimerLoc::GetTime(unsigned __int64* time, unsigned __int64* unit)
{
	if (m_pTimer == 0)
	{
		*time = 0;
		*unit = 1000;
		return;
	}
	if (m_paused == 1)
	{
		*time = m_pausedTime;
		*unit = m_unit;
		return;
	}
	m_pTimer->GetTime(&m_lastTime, &m_unit);
	*time = m_pausedTime + m_lastTime;
	*unit = m_unit;
}

// the running time back by that much
void CriSmpMvSystemTimerLoc::Delay(unsigned __int64 ms)
{
	if (m_pTimer != 0 && m_paused != 1)
	{
		static_cast<CriSmpTimerLoc*>(m_pTimer)->Delay(ms);  // made by Start
	}
}
