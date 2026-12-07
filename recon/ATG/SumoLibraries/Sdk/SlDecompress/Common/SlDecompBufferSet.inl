#pragma once
// Hand-written. A new empty buffer set with one reference; a temporary one takes plain memory, the bit
// is kept in the element word. A header function; out of line on the PC at 0x00564E50, with its one
// user SeResource_BinaryLoader.cpp.
#include "SlDecompBufferSet.h"
#include "SlDecompressAllocator.h"
#include <windows.h>

inline SlDecompBufferSet* SlDecompBufferSet::Create(bool temporary)
{
	SlDecompBufferSet* const set = static_cast<SlDecompBufferSet*>(
		temporary ? g_SlDecompressAllocator.m_pAllocHigh(sizeof(SlDecompBufferSet), 4)
		: g_SlDecompressAllocator.m_pAllocLow(sizeof(SlDecompBufferSet), 0x10));
	if (set != 0)
	{
		InterlockedExchange(&set->m_installing, 0);
		InterlockedExchange(&set->m_refCount, 0);
		set->m_pElement = 0;
		set->m_pTypes = 0;
		set->m_elementsAndFlag = temporary ? 1 : 0;
		InterlockedExchange(&set->m_refCount, 1);
		return set;
	}
	return 0;
}
