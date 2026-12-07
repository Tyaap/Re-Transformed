// helpers beside them in the image (decomp/_unsorted/sub_00920000.cpp).
//
// Names not from the matched symbols are descriptive
// guesses, as are all parameter lists. Several helpers take the delegate in a register in the
// original (whole-program optimisation); here it is an ordinary parameter.
//
// A delegate (0x4C bytes): made, busy (+0x4), its thread (+0x8), its event (+0xC), its lock
// (+0x10, work +0x14), the function and its argument (+0x30 / +0x34), the call's number (+0x38),
// the thread has started (+0x3C), stop (+0x40), the thread's priority (+0x44) and affinity
// (+0x48).
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include <process.h>
#include <string.h>
#include <windows.h>

// the version banner, kept as data (no code reads it). Name Guessed
extern "C" const char g_criThread_BuildString[] = "\nCRI Thread/PCx86 Ver.0.90.01 Build:Mar 12 2009 21:35:30\n\0Append: MSC1400\n"; // 0x00A5EDB0

// the function a delegate's thread runs, and the delegate (0x4C bytes in work of at least 0x50)

struct CriDelegateObj
{
	int m_made;                         // +0x00 set once the thread runs
	int m_busy;                         // +0x04 a call is waiting or running
	HANDLE m_thread;                    // +0x08
	HANDLE m_event;                     // +0x0C wakes the thread
	CRITICAL_SECTION* m_pLock;          // +0x10
	unsigned char m_lockWork[0x1C];     // +0x14 the lock's work
	CriDelegateFn m_function;           // +0x30 the call
	void* m_argument;                   // +0x34
	int m_call;                         // +0x38 the call's number
	int m_started;                      // +0x3C the thread has started
	int m_stop;                         // +0x40 the thread is told to stop
	int m_priority;                     // +0x44 the thread's priority
	unsigned int m_affinity;            // +0x48 the thread's processors
};
static_assert(sizeof(CriDelegateObj) == 0x4C, "layout of CriDelegateObj");

extern "C"
{
	int g_cridlg_InitCount;                                         // 0x00E98EA0
	const char* g_cridlg_VersionString;                             // 0x00E98E98
	CRITICAL_SECTION* cridlg_crs;                                   // 0x00E98E9C
	unsigned char g_cridlg_CrsWork[0x1C];                           // 0x00E98E7C

	static int cridlg_Complete(CriDelegateObj* dlg);
	static void cridlg_Error(const char* message);
	void cridlg_lock();
	void cridlg_unlock();
	static int criDelegate_Wake(CriDelegateObj* dlg);
	static int criDelegate_TryBeginInvoke(CriDelegateObj* dlg, CriDelegateFn function, void* argument);
	static int criDelegate_Signal(CriDelegateObj* dlg, int call);
	static void criDelegate_SetAffinity(CriDelegateObj* dlg, unsigned int mask);
	static CriDelegateObj* criDelegate_CreateWithConfig(void* work, unsigned int size);
	static void criDelegate_EndInvoke(CriDelegateObj* dlg, int call);
	static void cridlg_Destroy(CriDelegateObj* dlg);
}

extern "C"
{
	void CRIDLG_Init()
	{
		++g_cridlg_InitCount;
		g_cridlg_VersionString = "\nCRI DLG/PCx86 Ver.1.13 Build:Mar 19 2009 16:00:57\n\0Append: MSC1400\n";
		if (g_cridlg_InitCount == 1)
		{
			cridlg_crs = CRICRS_Create(g_cridlg_CrsWork, 0x1C);
		}
	}

	void CRIDLG_Finish()
	{
		--g_cridlg_InitCount;
		if (g_cridlg_InitCount == 0 && cridlg_crs != 0)
		{
			CRICRS_Destroy(cridlg_crs);
			cridlg_crs = 0;
		}
	}

	// the function run (when a call is waiting) and the delegate free again
	static int cridlg_Complete(CriDelegateObj* dlg)
	{
		CRICRS_Enter(dlg->m_pLock);
		if (dlg->m_busy == 1)
		{
			const CriDelegateFn function = dlg->m_function;
			if (function != 0)
			{
				function(dlg->m_argument);
			}
			dlg->m_busy = 0;
		}
		CRICRS_Leave(dlg->m_pLock);
		return 0;
	}

	static void cridlg_Error(const char* message)
	{
		CRIERR_CallErr(message);
	}

	void cridlg_lock()
	{
		CRICRS_Enter(cridlg_crs);
	}

	void cridlg_unlock()
	{
		CRICRS_Leave(cridlg_crs);
	}

	static int criDelegate_Wake(CriDelegateObj* dlg)
	{
		if (dlg == 0)
		{
			cridlg_Error("NULL pointer is passed.");
			return -1;
		}
		if (dlg->m_made == 0)
		{
			cridlg_Error("Invalid handle is passed.");
			return -1;
		}
		if (dlg->m_busy == 1)
		{
			SetEvent(dlg->m_event);
		}
		return dlg->m_busy;
	}

	// the function given to run on the delegate's thread (unless a call is running); the call's
	// number, or -1
	static int criDelegate_TryBeginInvoke(CriDelegateObj* dlg, CriDelegateFn function, void* argument)
	{
		if (dlg == 0)
		{
			cridlg_Error("NULL pointer is passed.");
		}
		else
		{
			if (dlg->m_made == 0)
			{
				cridlg_Error("Invalid handle is passed.");
				return -1;
			}
			if (dlg->m_busy == 0)
			{
				CRICRS_Enter(dlg->m_pLock);
				++dlg->m_call;
				dlg->m_function = function;
				dlg->m_argument = argument;
				dlg->m_busy = 1;
				if (dlg->m_call == 0x7FFFFFFF)
				{
					dlg->m_call = 1;
				}
				const int call = dlg->m_call;
				CRICRS_Leave(dlg->m_pLock);
				SetEvent(dlg->m_event);
				return call;
			}
		}
		return -1;
	}

	// the delegate's thread woken for the call given while it runs; 1 once it is done
	static int criDelegate_Signal(CriDelegateObj* dlg, int call)
	{
		if (dlg == 0)
		{
			cridlg_Error("NULL pointer is passed.");
			return 0;
		}
		if (dlg->m_made == 0)
		{
			cridlg_Error("Invalid handle is passed.");
			return 0;
		}
		if (dlg->m_call == call && dlg->m_busy != 0)
		{
			SetEvent(dlg->m_event);
			return 0;
		}
		return 1;
	}

	// the thread bound to the processors of the mask (those the process may use)
	static void criDelegate_SetAffinity(CriDelegateObj* dlg, unsigned int mask)
	{
		if (dlg == 0)
		{
			cridlg_Error("NULL pointer is passed.");
			return;
		}
		if (dlg->m_made != 0)
		{
			if (dlg->m_affinity != mask)
			{
				DWORD_PTR process;
				DWORD_PTR system;
				if (GetProcessAffinityMask(GetCurrentProcess(), &process, &system) != 0)
				{
					process = 0xFFFFFFFF;
				}
				const DWORD_PTR affinity = process & mask;
				if (affinity != 0 && SetThreadAffinityMask(dlg->m_thread, affinity) != 0)
				{
					dlg->m_affinity = affinity;
				}
			}
			return;
		}
		cridlg_Error("Invalid handle is passed.");
	}

	// the delegate's thread: each wake-up runs the call waiting, until told to stop
	static unsigned int __stdcall criDelegate_Thread(void* argument)
	{
		CriDelegateObj* const dlg = static_cast<CriDelegateObj*>(argument);
		dlg->m_started = 1;
		WaitForSingleObject(dlg->m_event, INFINITE);
		ResetEvent(dlg->m_event);
		while (dlg->m_stop == 0)
		{
			cridlg_Complete(dlg);
			WaitForSingleObject(dlg->m_event, INFINITE);
			ResetEvent(dlg->m_event);
		}
		return 0;
	}

	// a delegate in the work given (at least 0x50 bytes): its event, its lock and its thread (once
	// started)
	static CriDelegateObj* criDelegate_CreateWithConfig(void* work, unsigned int size)
	{
		if (work == 0)
		{
			cridlg_Error("NULL pointer is passed.");
			return 0;
		}
		if (size < 0x50)
		{
			cridlg_Error("Work area size is too short.");
			return 0;
		}
		CriDelegateObj* const dlg = reinterpret_cast<CriDelegateObj*>(reinterpret_cast<unsigned int>(static_cast<char*>(work) + 3) & 0xFFFFFFFC);
		memset(dlg, 0, sizeof(*dlg));
		const HANDLE event = CreateEventA(0, TRUE, FALSE, 0);
		dlg->m_event = event;
		if (event == 0)
		{
			cridlg_Error("E2004112601 : Can not create wait event.");
			return 0;
		}
		CRITICAL_SECTION* const cs = CRICRS_Create(dlg->m_lockWork, sizeof(dlg->m_lockWork));
		dlg->m_pLock = cs;
		if (cs == 0)
		{
			cridlg_Error("E2004112602 : Can not create critical section.");
			CloseHandle(dlg->m_event);
			return 0;
		}
		unsigned int id;
		const uintptr_t thread = _beginthreadex(0, 0, criDelegate_Thread, dlg, 0, &id);
		dlg->m_thread = reinterpret_cast<HANDLE>(thread);
		if (thread == 0)
		{
			cridlg_Error("E2004112603 : Can not create thread.");
			CloseHandle(dlg->m_event);
			CRICRS_Destroy(dlg->m_pLock);
			return 0;
		}
		while (dlg->m_started == 0)
		{
			Sleep(10);
		}
		dlg->m_priority = GetThreadPriority(dlg->m_thread);
		dlg->m_affinity = 0xFFFFFFFF;
		dlg->m_made = 1;
		return dlg;
	}

	int CRIDLG_TryBeginInvoke(CriDelegateObj* dlg, CriDelegateFn function, void* argument)
	{
		cridlg_lock();
		const int call = criDelegate_TryBeginInvoke(dlg, function, argument);
		cridlg_unlock();
		return call;
	}

	// the call given waited for: run here when the thread has not taken it
	static void criDelegate_EndInvoke(CriDelegateObj* dlg, int call)
	{
		if (dlg == 0)
		{
			cridlg_Error("NULL pointer is passed.");
			return;
		}
		if (dlg->m_made == 0)
		{
			cridlg_Error("Invalid handle is passed.");
			return;
		}
		if (criDelegate_Signal(dlg, call) == 0 && criDelegate_Wake(dlg) != 0)
		{
			cridlg_Complete(dlg);
		}
	}

	void CRIDLG_SetAffinity(CriDelegateObj* dlg, unsigned int mask)
	{
		cridlg_lock();
		criDelegate_SetAffinity(dlg, mask);
		cridlg_unlock();
	}

	CriDelegateObj* CRIDLG_Create(void* work, unsigned int size)
	{
		cridlg_lock();
		CriDelegateObj* const dlg = criDelegate_CreateWithConfig(work, size);
		cridlg_unlock();
		return dlg;
	}

	// the call running finished, the thread stopped and the delegate's handles closed
	static void cridlg_Destroy(CriDelegateObj* dlg)
	{
		if (dlg->m_busy != 0)
		{
			criDelegate_EndInvoke(dlg, dlg->m_call);
		}
		dlg->m_stop = 1;
		SetEvent(dlg->m_event);
		DWORD code;
		while (GetExitCodeThread(dlg->m_thread, &code) != 0 && code == STILL_ACTIVE)
		{
			Sleep(10);
			dlg->m_stop = 1;
			SetEvent(dlg->m_event);
		}
		WaitForSingleObject(dlg->m_thread, INFINITE);
		ResetEvent(dlg->m_event);
		if (dlg->m_event != 0)
		{
			CloseHandle(dlg->m_event);
			dlg->m_event = 0;
		}
		if (dlg->m_pLock != 0)
		{
			CRICRS_Destroy(dlg->m_pLock);
			dlg->m_pLock = 0;
		}
		if (dlg->m_thread != 0)
		{
			CloseHandle(dlg->m_thread);
			dlg->m_thread = 0;
		}
		memset(dlg, 0, sizeof(*dlg));
	}

	void CRIDLG_EndInvoke(CriDelegateObj* dlg, int call)
	{
		cridlg_lock();
		criDelegate_EndInvoke(dlg, call);
		cridlg_unlock();
	}

	void CRIDLG_Destroy(CriDelegateObj* dlg)
	{
		cridlg_lock();
		cridlg_Destroy(dlg);
		cridlg_unlock();
	}
}  // extern "C"
