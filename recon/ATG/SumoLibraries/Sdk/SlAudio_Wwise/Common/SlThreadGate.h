#pragma once
// Hand-written. A gate a thread sleeps at until another opens it once (the PC SlAudio_Wwise audio
// thread's, ms_AudioUpdateThreadGate): an auto-reset kernel
// event and the count of threads waiting at it.
// Known: the layout (the event starts as INVALID_HANDLE_VALUE, the constructor's plain store; the count
// is cleared with InterlockedExchange; the atexit closes the event once made), Create (made on
// demand, CreateEventA), Signal (SetEvent) and Wait (count up, wait forever, count down) from
// SlAudio_Wwise.cpp's uses.
// Assumed: the class and member names (the type of ms_AudioUpdateThreadGate is not in the original's
// symbols). Not verified against the running game.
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

	void* m_hEvent;                     // +0x0 the kernel event (-1 until Create)
	SlInterlockedS32 m_waiting;       // +0x4 threads waiting
};
