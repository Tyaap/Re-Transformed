#pragma once
// SlResourceCounter (hand-written): a type's count of live resources. Each is a static object of the
// type's source file: its constructor clears the count, names it and pushes it onto the list
// that the leak report walks at shutdown ("Resources still allocated"); its destructor does nothing.
#include "SlInterlocked.h"

struct SlResourceCounter;
extern SlResourceCounter* g_SlResourceCounterList;                          // 0x00BC6914

struct SlResourceCounter
{
	SlResourceCounter* m_next;
	long volatile m_count;
	const char* m_name;

	explicit SlResourceCounter(const char* name)
	{
		InterlockedExchange(&m_count, 0);
		m_name = name;
		m_next = g_SlResourceCounterList;
		g_SlResourceCounterList = this;
	}
	~SlResourceCounter()
	{
	}
};
