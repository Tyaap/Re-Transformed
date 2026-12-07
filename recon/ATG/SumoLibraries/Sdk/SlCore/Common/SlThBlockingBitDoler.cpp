#include "SlMemory/Common/SlMemory.h"
#include "SlThBlockingBitDoler.h"
#include "SlCore/Common/SlCore.h"

extern "C" long __cdecl _InterlockedOr(long volatile* destination, long value);
#pragma intrinsic(_InterlockedOr)
extern "C" long __cdecl _InterlockedAnd(long volatile* destination, long value);
#pragma intrinsic(_InterlockedAnd)

// Claiming a slot. In the default mode a free bit's number is one more than its slot, and bit 0 tells a
// waiter that the free mask has been given back to; it is kept for the next waiter. Without a slot the
// claim counts itself and waits on the semaphore; if that fails the count is put back and there is none.

namespace
{
	const unsigned long kWaitForever = 0xFFFFFFFF;
	const unsigned long kWaitSignalled = 0;
}

// Giving a slot back. The default mode frees the bit (one more than the slot; the cursor forgets
// it) and, when the mask was empty (a claimer may be waiting), raises the count. The ring modes
// free in ring order: the slot's bit is marked released, then each released bit at the release
// cursor is taken back in turn (the cursor moves on and the count rises: the waiting ring wakes a
// waiter, the trying ring just counts) until the next bit is not released yet. The counted ring
// moves its release cursor, lowers the claims in flight and raises the count; the trying mask
// sets the bit again.

int SlThBlockingBitDoler::ClaimBit()
{
	switch (m_mode)
	{
	case kMode_Default:
	{
		int bit = ClaimHighestFreeBit();
		for (;;)
		{
			if (bit > 0)
			{
				InterlockedExchange(&m_cursor, bit);
				return bit - 1;
			}
			if (InterlockedDecrement(&m_count) < 0 && WaitForSingleObject(m_hSemaphore, kWaitForever) != kWaitSignalled)
			{
				break;
			}
			if (bit == 0)
			{
				_InterlockedOr(&m_freeMask, 1);
			}
			bit = ClaimHighestFreeBit();
		}
		break;
	}
	case kMode_Ring:
		if (InterlockedDecrement(&m_count) >= 0 || WaitForSingleObject(m_hSemaphore, kWaitForever) == kWaitSignalled)
		{
			return AdvanceCursor();
		}
		break;
	case kMode_RingTry:
		for (;;)
		{
			const long count = InterlockedExchangeAdd(&m_count, 0);
			if (count == 0)
			{
				return -1;
			}
			if (InterlockedCompareExchange(&m_count, count - 1, count) == count)
			{
				return AdvanceCursor();
			}
		}
	case kMode_RingCounted:
		if (InterlockedDecrement(&m_count) >= 0 || WaitForSingleObject(m_hSemaphore, kWaitForever) == kWaitSignalled)
		{
			InterlockedIncrement(&m_freeMask);
			return AdvanceCursor();
		}
		break;
	case kMode_MaskTry:
		return ClaimHighestFreeBit();
	default:
		return -1;
	}
	InterlockedIncrement(&m_count);
	return -1;
}

void SlThBlockingBitDoler::ReleaseBit(int bit)
{
	if (bit < 0)
	{
		return;
	}
	switch (m_mode)
	{
	case kMode_Default:
		++bit;
		InterlockedCompareExchange(&m_cursor, 0, bit);
		if (bit >= 0 && _InterlockedOr(&m_freeMask, 1 << bit) != 0)
		{
			return;
		}
		ReturnCount();
		break;
	case kMode_Ring:
	case kMode_RingTry:
		_InterlockedAnd(&m_freeMask, ~(1 << bit));
		for (;;)
		{
			const long slot = InterlockedExchangeAdd(&m_releaseCursor, 0);
			const long slotBit = 1 << slot;
			if ((_InterlockedOr(&m_freeMask, slotBit) & slotBit) != 0)
			{
				break;
			}
			if (InterlockedExchangeAdd(&m_releaseCursor, 0) == slot)
			{
				AdvanceReleaseCursor();
				if (m_mode == kMode_Ring)
				{
					ReturnCount();
				}
				else
				{
					InterlockedIncrement(&m_count);
				}
			}
			else
			{
				_InterlockedAnd(&m_freeMask, ~slotBit);
			}
		}
		break;
	case kMode_RingCounted:
		AdvanceReleaseCursor();
		InterlockedDecrement(&m_freeMask);
		ReturnCount();
		break;
	case kMode_MaskTry:
		_InterlockedOr(&m_freeMask, 1 << bit);
		break;
	}
}

// A claimed slot handed back unused: the mask modes release it; the ring modes take the cursor
// back to it if nothing was claimed after it, then count it free again (the counted ring also
// lowers its claims in flight).
void SlThBlockingBitDoler::PutBack(int bit)
{
	if (bit < 0)
	{
		return;
	}
	switch (m_mode)
	{
	case kMode_Default:
	case kMode_MaskTry:
		ReleaseBit(bit);
		return;
	case kMode_Ring:
	case kMode_RingTry:
	case kMode_RingCounted:
	{
		int next = bit + 1;
		if (static_cast<int>(m_size) <= next)
		{
			next -= m_size;
		}
		if (InterlockedCompareExchange(&m_cursor, bit, next) != next)
		{
			return;
		}
		if (m_mode == kMode_RingTry)
		{
			InterlockedIncrement(&m_count);
			return;
		}
		if (m_mode == kMode_RingCounted)
		{
			InterlockedDecrement(&m_freeMask);
		}
		ReturnCount();
		break;
	}
	}
}

// Back to not initialised: the waiting modes give up their semaphore, the spinning mode its count.
void SlThBlockingBitDoler::Kill()
{
	switch (m_mode)
	{
	case kMode_Default:
	case kMode_Ring:
	case kMode_RingCounted:
		if (m_hSemaphore != reinterpret_cast<void*>(-1))
		{
			CloseHandle(m_hSemaphore);
			m_hSemaphore = reinterpret_cast<void*>(-1);
		}
		break;
	case kMode_RingTry:
		InterlockedExchange(&m_count, 0);
		break;
	case kMode_MaskTry:
		break;
	}
	m_size = 0xFFFFFFFF;
	m_mode = kMode_Killed;
}

// Whatever it was, it becomes a doler of the bits for the mode: the modes that wait get their semaphore.
void SlThBlockingBitDoler::Init(int count, EMode mode)
{
	Kill();
	m_mode = mode;
	m_size = count;
	switch (mode)
	{
	case kMode_Default:
		InterlockedExchange(&m_freeMask, ((1 << count) * 2 - 1) | 1);
		m_countLimit = 0x21;
		InterlockedExchange(&m_count, 0);
		if (m_hSemaphore == reinterpret_cast<void*>(-1))
		{
			m_hSemaphore = CreateSemaphoreA(0, 0, 1000, 0);
		}
		InterlockedExchange(&m_cursor, 0);
		break;
	case kMode_Ring:
	case kMode_RingCounted:
		InterlockedExchange(&m_cursor, 0);
		InterlockedExchange(&m_releaseCursor, 0);
		if (mode == 1)
		{
			InterlockedExchange(&m_freeMask, -1);
		}
		m_countLimit = count > 0x7FFFFFFF ? 0x7FFFFFFF : count;    // (the semaphore count limit is a LONG)
		InterlockedExchange(&m_count, count);
		if (m_hSemaphore == reinterpret_cast<void*>(-1))
		{
			m_hSemaphore = CreateSemaphoreA(0, 0, 1000, 0);
		}
		break;
	case kMode_RingTry:
		InterlockedExchange(&m_cursor, 0);
		InterlockedExchange(&m_releaseCursor, 0);
		InterlockedExchange(&m_freeMask, -1);
		InterlockedExchange(&m_count, count);
		break;
	case kMode_MaskTry:
		InterlockedExchange(&m_freeMask, (1 << count) - 1);
		break;
	}
}

int SlThBlockingBitDoler::ClaimHighestFreeBit()
{
	for (;;)
	{
		const long mask = InterlockedExchangeAdd(&m_freeMask, 0);
		const int bit = SlHighestBit_Slow(mask);
		if (bit < 0)
		{
			return bit;
		}
		if (InterlockedCompareExchange(&m_freeMask, mask & ~(1 << bit), mask) == mask)
		{
			return bit;
		}
	}
}

int SlThBlockingBitDoler::AdvanceCursor()
{
	const int size = static_cast<int>(m_size);
	for (;;)
	{
		const long slot = InterlockedExchangeAdd(&m_cursor, 0);
		long next = slot + 1;
		if (size <= next)
		{
			next -= size;
		}
		if (InterlockedCompareExchange(&m_cursor, next, slot) == slot)
		{
			return slot;
		}
	}
}

int SlThBlockingBitDoler::AdvanceReleaseCursor()
{
	const int size = static_cast<int>(m_size);
	for (;;)
	{
		const long slot = InterlockedExchangeAdd(&m_releaseCursor, 0);
		long next = slot + 1;
		if (size <= next)
		{
			next -= size;
		}
		if (InterlockedCompareExchange(&m_releaseCursor, next, slot) == slot)
		{
			return slot;
		}
	}
}

void SlThBlockingBitDoler::ReturnCount()
{
	const long limit = static_cast<long>(m_countLimit);
	long count;
	do
	{
		count = InterlockedExchangeAdd(&m_count, 0);
		if (limit == count)
		{
			return;
		}
	} while (InterlockedCompareExchange(&m_count, count + 1, count) != count);
	if (count + 1 < 1)
	{
		ReleaseSemaphore(m_hSemaphore, 1, 0);
	}
}
