#pragma once

namespace SlAllocator { class HeapAllocator; }

class SlAnimAllocator
{
public:
	static void* TempAlloc(unsigned int size, unsigned int alignment);
	static SlAllocator::HeapAllocator ms_tCpuAllocator;  // 0x00B0AF20
	static void TempAllocReset();  // 0x0057BA50
	static void TempAllocInit(unsigned int size);  // 0x0057BA60
	static void TempAllocShutdown();  // 0x0057BA90
	static char* m_pTempAllocStart;  // 0x00BC43BC
	static char* m_pTempAllocPtr;  // 0x00BC43C0
	static char* m_pTempAllocEnd;  // 0x00BC43C4
};
