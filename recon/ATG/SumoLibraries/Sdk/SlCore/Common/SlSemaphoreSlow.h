#pragma once
// Hand-written: SlSemaphoreSlow as the PC
// build lays it out: a count of free units and its maximum in user space, falling back on a kernel
// semaphore (made on first use) only when a waiter has to block. Not verified against the running
// game.
#include "SlRender/Common/SlInterlocked.h"

class SlSemaphoreSlow
{
public:
	SlSemaphoreSlow()
	{
		InterlockedExchange(&m_count, 0);
		m_hSemaphore = reinterpret_cast<void*>(-1);
	}

	~SlSemaphoreSlow()
	{
		Destroy();
	}

	// the kernel semaphore closed (SlRenderer::Shutdown does it by hand as well)
	void Destroy()
	{
		if (m_hSemaphore != reinterpret_cast<void*>(-1))
		{
			CloseHandle(m_hSemaphore);
			m_hSemaphore = reinterpret_cast<void*>(-1);
		}
	}

	// ready for use: the maximum (capped) and the free units; the kernel semaphore made once
	void Create(long max, long initial)
	{
		m_max = max < 0x7FFFFFFF ? max : 0x7FFFFFFF;
		InterlockedExchange(&m_count, initial);
		if (m_hSemaphore == reinterpret_cast<void*>(-1))
		{
			m_hSemaphore = CreateSemaphoreA(0, 0, 1000, 0);
		}
	}

	// a unit taken; with none free the caller blocks on the kernel semaphore (a failed wait gives
	// the unit back)
	void Wait()
	{
		if (InterlockedDecrement(&m_count) < 0 && WaitForSingleObject(m_hSemaphore, 0xFFFFFFFF) != 0)
		{
			InterlockedIncrement(&m_count);
		}
	}

	// a unit given back (none past the maximum); a waiter blocked on the kernel semaphore is
	// woken (out of line in the particle system's file, 0x00524C70)
	void Signal()
	{
		const long max = m_max;
		long count;
		do
		{
			count = InterlockedExchangeAdd(&m_count, 0);
			if (static_cast<unsigned long>(max - count) < 1)
			{
				return;
			}
		} while (InterlockedCompareExchange(&m_count, count + 1, count) != count);
		if (count + 1 <= 0)
		{
			ReleaseSemaphore(m_hSemaphore, 1, 0);
		}
	}

	long volatile m_count;                  // +0x00 free units (negative: that many waiters)
	long m_max;                             // +0x04 the units when all are free
	void* m_hSemaphore;                     // +0x08 the kernel semaphore (-1 none yet)
};
