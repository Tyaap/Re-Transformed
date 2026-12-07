#pragma once
// Hand-written. SlInterlockedS32 (name and constructor from the original): a 32-bit counter changed only
// through the kernel32 interlocked calls. Its constructor zeroes it with InterlockedExchange, so
// every static one has a dynamic initializer of its own, and no destructor.
// Known: the size (4 bytes), the constructor; the reads are InterlockedExchangeAdd(&value, 0).
// Assumed: the member function names.
// Not verified against the running game.
#include "SlRender/Common/SlInterlocked.h"

class SlInterlockedS32
{
public:
	SlInterlockedS32()
	{
		InterlockedExchange(&m_value, 0);
	}

	// the value, read with a full barrier
	long Get()
	{
		return InterlockedExchangeAdd(&m_value, 0);
	}

	// stores the value and returns the old one
	long Set(long value)
	{
		return InterlockedExchange(&m_value, value);
	}

	long Increment()
	{
		return InterlockedIncrement(&m_value);
	}

	long Decrement()
	{
		return InterlockedDecrement(&m_value);
	}

	// stores exchange when the value is comparand; returns the value before
	long CompareExchange(long exchange, long comparand)
	{
		return InterlockedCompareExchange(&m_value, exchange, comparand);
	}

	long volatile m_value;      // +0x0
};
