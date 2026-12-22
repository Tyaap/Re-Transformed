// CRI CRS: critical sections (Windows).
//
// The calls are guarded by structured exception handlers.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include <windows.h>

static_assert(sizeof(CRITICAL_SECTION) + sizeof(void*) - 1 <= kCriCrsWorkSize, "a critical section, aligned, fits its work");

extern "C"
{
	extern const char* g_cricrs_VersionString;   // cri_err.cpp
}

extern "C"
{
	// a critical section in the work given (aligned to a pointer's size, at least kCriCrsWorkSize bytes)
	CRITICAL_SECTION* CRICRS_Create(void* work, unsigned int size)
	{
		g_cricrs_VersionString = "\nCRI CRS/PCx86 Ver.1.03 Build:Mar 19 2009 16:01:00\n\0Append: MSC1400\n";
		if (work == 0)
		{
			CRIERR_CallErr("CRICRS_Create : Illegal parameter is passed.");
			return 0;
		}
		if (size < kCriCrsWorkSize)
		{
			CRIERR_CallErr("CRICRS_Create : Work area size is too short.");
			return 0;
		}
		CRITICAL_SECTION* const cs = reinterpret_cast<CRITICAL_SECTION*>(
			reinterpret_cast<size_t>(static_cast<char*>(work) + sizeof(void*) - 1) & ~(sizeof(void*) - 1));
		cs->DebugInfo = 0;
		cs->LockCount = 0;
		cs->RecursionCount = 0;
		cs->OwningThread = 0;
		cs->LockSemaphore = 0;
		cs->SpinCount = 0;
		__try
		{
			InitializeCriticalSection(cs);
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
			CRIERR_CallErr("CRICRS_Create : InitializeCriticalSection failed.");
			return 0;
		}
		return cs;
	}

	void CRICRS_Destroy(CRITICAL_SECTION* cs)
	{
		if (cs == 0)
		{
			CRIERR_CallErr("CRICRS_Destroy : NULL pointer is passed.");
			return;
		}
		__try
		{
			DeleteCriticalSection(cs);
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
			CRIERR_CallErr("CRICRS_Destroy : DeleteCriticalSection failed.");
		}
		cs->DebugInfo = 0;
		cs->LockCount = 0;
		cs->RecursionCount = 0;
		cs->OwningThread = 0;
		cs->LockSemaphore = 0;
		cs->SpinCount = 0;
	}

	int CRICRS_Enter(CRITICAL_SECTION* cs)
	{
		if (cs == 0)
		{
			CRIERR_CallErr("CRICRS_Enter : NULL pointer is passed.");
			return -1;
		}
		__try
		{
			EnterCriticalSection(cs);
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
			CRIERR_CallErr("CRICRS_Enter : EnterCriticalSection failed.");
			return -1;
		}
		return 0;
	}

	int CRICRS_Leave(CRITICAL_SECTION* cs)
	{
		if (cs == 0)
		{
			CRIERR_CallErr("CRICRS_Leave : NULL pointer is passed.");
			return -1;
		}
		__try
		{
			LeaveCriticalSection(cs);
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
			CRIERR_CallErr("CRICRS_Leave : LeaveCriticalSection failed.");
			return -1;
		}
		return 0;
	}
}  // extern "C"
