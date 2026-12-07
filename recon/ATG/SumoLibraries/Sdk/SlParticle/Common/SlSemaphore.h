#pragma once
// Hand-written. A kernel semaphore and nothing else (PC; the light SlSemaphoreSlow adds a user-mode
// count in front of one): the renderer's device semaphore and the particle system's
// frame-end semaphore.
// Known: the size (a handle: nothing reads the word after either object), the constructor (the
// handle starts as INVALID_HANDLE_VALUE: a mem-initializer), the destructor
// (closed once made), Create (made on demand with an initial and a maximum
// count), Wait with a timeout and Signal from SlDisplay_Platform / SlParticle_Platform's uses.
// Assumed: the class and member names (the original's semaphores are OS types). Not verified
// against the running game.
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

	// a unit taken, waiting up to the time given (0xFFFFFFFF: for ever); whether one was
	bool Wait(unsigned long milliseconds)
	{
		return WaitForSingleObject(m_hSemaphore, milliseconds) == 0;
	}

	void Signal()
	{
		ReleaseSemaphore(m_hSemaphore, 1, 0);
	}

	void* m_hSemaphore;                     // +0x0 (-1 until Create)
};
