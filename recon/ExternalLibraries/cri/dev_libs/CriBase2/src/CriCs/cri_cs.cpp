// Names not from the matched symbols are descriptive
// guesses, as are all parameter lists. The Enter / Leave helpers guard the calls with a
// structured exception handler in the original.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include <string.h>
#include <windows.h>

extern "C"
{
	const char* g_criCs_VersionString;                              // 0x00CDA504
	extern const char g_criCs_Version[] = "\nCRI Critical Section/PCx86 Ver.1.00.03 Build:Mar 12 2009 21:35:25\n\0Append: MSC1400\n";   // 0x00A5CD80

	void criCs_ImplantVersion();
	void criCs_Enter(CRITICAL_SECTION* cs);
	void criCs_Leave(CRITICAL_SECTION* cs);
}

extern "C"
{
	// a critical section in the work given (aligned to 8)
	CRITICAL_SECTION* criCs_Create(void* work, unsigned int size)
	{
		criCs_ImplantVersion();
		memset(work, 0, size);
		CRITICAL_SECTION* const cs = reinterpret_cast<CRITICAL_SECTION*>(reinterpret_cast<unsigned int>(static_cast<char*>(work) + 7) & 0xFFFFFFF8);
		InitializeCriticalSection(cs);
		return cs;
	}

	void criCs_Destroy(CRITICAL_SECTION* cs)
	{
		DeleteCriticalSection(cs);
		memset(cs, 0, 0x18);
	}

	int criCs_EnterCriticalSection(CRITICAL_SECTION* cs)
	{
		int result = 1;
		if (cs == 0)
		{
			return 0;
		}
		__try
		{
			EnterCriticalSection(cs);
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
			result = 0;
		}
		return result;
	}

	int criCs_LeaveCriticalSection(CRITICAL_SECTION* cs)
	{
		int result = 1;
		if (cs == 0)
		{
			return 0;
		}
		__try
		{
			LeaveCriticalSection(cs);
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
			result = 0;
		}
		return result;
	}

	void criCs_Enter(CRITICAL_SECTION* cs)
	{
		if (criCs_EnterCriticalSection(cs) == 0)
		{
			criErr_Notify(0, "E2006081804:EnterCriticalSection function has failed.");
		}
	}

	void criCs_Leave(CRITICAL_SECTION* cs)
	{
		if (criCs_LeaveCriticalSection(cs) == 0)
		{
			criErr_Notify(0, "E2006081805:EnterCriticalSection function has failed.");
		}
	}

	void criCs_ImplantVersion()
	{
		g_criCs_VersionString = g_criCs_Version;
	}

	void criFixedAllocator_Create(void* work, unsigned int size, CriFixedAllocator* allocator)
	{
		allocator->m_work = static_cast<unsigned char*>(work);
		allocator->m_next = static_cast<unsigned char*>(work);
		allocator->m_size = size;
	}

	void criFixedAllocator_Destroy(CriFixedAllocator*)
	{
	}

	// memory from the work: the next position aligned, the size given past it
	void* criFixedAllocator_Allocate(CriFixedAllocator* allocator, unsigned int size, unsigned int align)
	{
		const unsigned int at = (align - 1 + reinterpret_cast<unsigned int>(allocator->m_next)) / align * align;
		unsigned char* const piece = reinterpret_cast<unsigned char*>(at);
		allocator->m_next = piece + size;
		return piece;
	}
}  // extern "C"
