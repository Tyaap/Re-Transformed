#pragma once
// Hand-written: the thread-safe doler of numbered bits (slots) that render buffer chains and the
// skid marks hand out (0x20 bytes; SlCore/SlThBlockingBitDoler.cpp: Init, ClaimBit,
// ReleaseBit, PutBack, Kill).
// The constructor and destructor are inline (as CarSkidMarks's show them): no semaphore, mode 5
// (not initialised); the destructor kills an initialised doler and closes its semaphore.
#include "SlRender/Common/SlInterlocked.h"

class SlThBlockingBitDoler
{
public:
	// how a claim finds a slot: from the mask of free bits or the next round the ring, waiting on
	// the semaphore or (the Try modes) giving up
	enum EMode
	{
		kMode_Default = 0,
		kMode_Ring = 1,
		kMode_RingTry = 2,
		kMode_RingCounted = 3,
		kMode_MaskTry = 4,
		kMode_Killed = 5     // Kill; Guessed: the name
	};

	void Init(int count, EMode mode);   // 0x008F46F0
	int ClaimBit();                     // 0x008F4170 (-1 when none is free)
	void ReleaseBit(int bit);           // 0x008F43B0
	void PutBack(int bit);              // 0x008F45C0 (a claimed bit returned unused)
	void Kill();                        // 0x008F4690

	int ClaimHighestFreeBit();          // the highest free bit, taken; negative for none
	int AdvanceCursor();                // the ring's next slot
	int AdvanceReleaseCursor();         // the release ring's next slot
	void ReturnCount();                 // the count up by one below the limit, a waiter woken

	SlThBlockingBitDoler()
	{
		InterlockedExchange(&m_count, 0);
		m_hSemaphore = reinterpret_cast<void*>(-1);
		InterlockedExchange(&m_freeMask, 0);
		InterlockedExchange(&m_cursor, 0);
		InterlockedExchange(&m_releaseCursor, 0);
		m_mode = 5;
	}

	~SlThBlockingBitDoler()
	{
		if (m_mode != 5)
		{
			Kill();
		}
		if (m_hSemaphore != reinterpret_cast<void*>(-1))
		{
			CloseHandle(m_hSemaphore);
			m_hSemaphore = reinterpret_cast<void*>(-1);
		}
	}

private:
	long volatile m_count;              // +0x00
	unsigned int m_countLimit;          // +0x04 the count never rises past it
	void* m_hSemaphore;                 // +0x08
	unsigned int m_size;                // +0x0C
	int m_mode;                         // +0x10
	long volatile m_freeMask;           // +0x14
	long volatile m_cursor;             // +0x18
	long volatile m_releaseCursor;      // +0x1C the ring's next slot to release, in order
};
