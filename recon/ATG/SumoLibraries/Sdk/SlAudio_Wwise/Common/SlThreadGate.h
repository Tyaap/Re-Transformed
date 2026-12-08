#pragma once
// A gate a thread sleeps at until another opens it once (the PC SlAudio_Wwise audio thread's,
// ms_AudioUpdateThreadGate): an auto-reset kernel event and the count of threads waiting at it. Guessed: the class and
// member names (the type of ms_AudioUpdateThreadGate is not in the original's symbols).
#include "SlParticle/Common/SlInterlockedS32.h"

class SlThreadGate
{
public:
	SlThreadGate()
		: m_hEvent(reinterpret_cast<void*>(-1))
	{
	}
	~SlThreadGate()
	{
		if (m_hEvent != reinterpret_cast<void*>(-1))
		{
			CloseHandle(m_hEvent);
			m_hEvent = reinterpret_cast<void*>(-1);
		}
	}
	// the kernel event made once (auto-reset, not signalled)
	void Create()
	{
		if (m_hEvent == reinterpret_cast<void*>(-1))
		{
			m_hEvent = CreateEventA(0, 0, 0, 0);
		}
	}
	// opens the gate for one waiter (or the next one to arrive)
	void Signal()
	{
		SetEvent(m_hEvent);
	}
	void Wait()
	{
		m_waiting.Increment();
		WaitForSingleObject(m_hEvent, 0xFFFFFFFF);
		m_waiting.Decrement();
	}

	void* m_hEvent; // +0x0 the kernel event (-1 until Create)
	SlInterlockedS32 m_waiting; // +0x4 threads waiting
};
