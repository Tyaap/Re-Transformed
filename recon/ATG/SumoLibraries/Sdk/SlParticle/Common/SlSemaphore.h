#pragma once
// A kernel semaphore and nothing else (PC; the light SlSemaphoreSlow adds a user-mode count in front of one): the
// renderer's device semaphore and the particle system's frame-end semaphore. Guessed: the class and member names (the
// original's semaphores are OS types).
#include "SlRender/Common/SlInterlocked.h"

class SlSemaphore
{
public:
	SlSemaphore()
		: m_hSemaphore(reinterpret_cast<void*>(-1))
	{
	}
	~SlSemaphore()
	{
		Destroy();
	}

	void Destroy()
	{
		if (m_hSemaphore != reinterpret_cast<void*>(-1))
		{
			CloseHandle(m_hSemaphore);
			m_hSemaphore = reinterpret_cast<void*>(-1);
		}
	}

	// the kernel semaphore made once
	void Create(long initial, long maximum)
	{
		if (m_hSemaphore == reinterpret_cast<void*>(-1))
		{
			m_hSemaphore = CreateSemaphoreA(0, initial, maximum, 0);
		}
	}

	// takes a unit, waiting up to the time given (0xFFFFFFFF: for ever); true when one was taken
	bool Wait(unsigned long milliseconds)
	{
		return WaitForSingleObject(m_hSemaphore, milliseconds) == 0;
	}

	void Signal()
	{
		ReleaseSemaphore(m_hSemaphore, 1, 0);
	}

	void* m_hSemaphore; // +0x0 (-1 until Create)
};
