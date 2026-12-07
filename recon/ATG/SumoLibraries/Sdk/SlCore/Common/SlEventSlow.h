#pragma once
// Hand-written: a one-waiter event kept in user space (SeApp's resume event, which the suspended
// application waits on). The state word says whether the event is clear (0), set (1) or has a waiter
// (2); only a signal that finds a waiter sets the kernel event, which is made on first use.
// Laid out and used like SlSemaphoreSlow (SlSemaphoreSlow.h) without the maximum.
// Known from: SeApp's constructor (construction and Create), its destructor and SeApp::SetAppState
// (Wait / Signal). The name is descriptive (no counterpart in the original). Not verified against the
// running game.
#include "SlRender/Common/SlInterlocked.h"

struct _SECURITY_ATTRIBUTES;
#ifndef _WINBASE_
extern "C" __declspec(dllimport) void* __stdcall CreateEventW(struct _SECURITY_ATTRIBUTES* attributes, int manualReset, int initialState, const wchar_t* name);
#endif

class SlEventSlow
{
public:
	SlEventSlow()
	{
		InterlockedExchange(&m_state, 0);
		m_hEvent = reinterpret_cast<void*>(-1);
	}

	~SlEventSlow()
	{
		Destroy();
	}

	// the kernel event closed (SlRenderer::Shutdown does it by hand as well)
	void Destroy()
	{
		if (m_hEvent != reinterpret_cast<void*>(-1))
		{
			CloseHandle(m_hEvent);
			m_hEvent = reinterpret_cast<void*>(-1);
		}
	}

	// ready for use: clear, with the kernel event made once (CreateEvent, so the character set of
	// the including file: the water library's thread (WaterSceneThread.cpp) is built for UNICODE)
	void Create()
	{
		InterlockedExchange(&m_state, 0);
		if (m_hEvent == reinterpret_cast<void*>(-1))
		{
#ifdef UNICODE
			m_hEvent = CreateEventW(0, 0, 0, 0);
#else
			m_hEvent = CreateEventA(0, 0, 0, 0);
#endif
		}
	}

	// returns at once when the event is set (clearing it), else blocks until it is signalled
	void Wait()
	{
		if (InterlockedExchange(&m_state, 2) != 0)
		{
			InterlockedCompareExchange(&m_state, 0, 2);
			return;
		}
		if (WaitForSingleObject(m_hEvent, 0xFFFFFFFF) == 0
			&& InterlockedCompareExchange(&m_state, 0, 1) != 1
			&& WaitForSingleObject(m_hEvent, 0xFFFFFFFF) == 0)
		{
			InterlockedCompareExchange(&m_state, 0, 1);
		}
	}

	// sets the event; a blocked waiter is woken
	void Signal()
	{
		if (InterlockedExchange(&m_state, 1) == 2)
		{
			SetEvent(m_hEvent);
		}
	}

	long m_state;                           // +0x00 0 clear, 1 set, 2 waited on
	void* m_hEvent;                         // +0x04 the kernel event (-1 until Create)
};
