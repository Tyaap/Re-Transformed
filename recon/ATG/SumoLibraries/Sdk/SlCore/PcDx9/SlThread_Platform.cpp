// Sumo core library (SlCore/SlThread_Platform.cpp).
//
// A thread (SlThread_Platform, SlCore/PcDx9/SlThread_Platform.h: its handle, -1 once closed, and
// its exit code). Waiting
// (a timeout in ms, negative for ever) closes the handle once the thread has ended; the exit
// code, or -1 while the thread still runs.
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlDebug.h"
#include "SlThread_Platform.h"
#include <windows.h>

__declspec(thread) SlThreadLocalStorage g_tlsThreadLocalStorage;

static void SetThreadName(unsigned long threadID, const char* name)
{
	struct
	{
		DWORD type;
		const char* name;
		DWORD threadID;
		DWORD flags;
	} info = { 0x1000, name, threadID, 0 };
	__try
	{
		RaiseException(0x406D1388, 0, sizeof(info) / sizeof(ULONG_PTR), reinterpret_cast<const ULONG_PTR*>(&info));
	}
	__except (EXCEPTION_CONTINUE_EXECUTION)
	{
	}
}

int SlThread_Platform::Wait(int timeout)
{
	if (m_hThread != INVALID_HANDLE_VALUE && (WaitForSingleObject(m_hThread, static_cast<DWORD>(timeout)) != WAIT_TIMEOUT || timeout < 0))
	{
		CloseHandle(m_hThread);
		m_hThread = INVALID_HANDLE_VALUE;
	}
	if (m_hThread != INVALID_HANDLE_VALUE)
	{
		return -1;
	}
	return m_exitCode;
}

unsigned long __stdcall SlThread_Platform::ThreadMain(void* data)
{
	SlThread_Platform* const thread = static_cast<SlThread_Platform*>(data);
	const SlThread_Platform* const entry = thread->m_pSelf;
	thread->m_exitCode = static_cast<int>(entry->m_pEntry(entry->m_pData));
	return 0;
}

// A thread started from its creation parameters (a copy, which the tweak functions may change:
// the stack size, the name, the priority): created with ThreadMain on the thread object, named
// for the debugger, and its priority set (below normal from -15 down; the -30 test after it never
// holds; above normal from 30 up).
void SlThread_Platform::Run(SlThreadCreationParams& params)
{
	SlThreadCreationParams copy = params;
	SlThread::TweakParams(copy);
	m_hThread = CreateThread(0, copy.m_stackSize, reinterpret_cast<LPTHREAD_START_ROUTINE>(&SlThread_Platform::ThreadMain), this, 0, &m_threadId);
	SetThreadName(m_threadId, copy.m_pName);
	if (copy.m_priority <= -15)
	{
		SetThreadPriority(m_hThread, THREAD_PRIORITY_BELOW_NORMAL);
	}
	else if (copy.m_priority <= -30)
	{
		SetThreadPriority(m_hThread, THREAD_PRIORITY_LOWEST);
	}
	else if (copy.m_priority >= 30)
	{
		SetThreadPriority(m_hThread, THREAD_PRIORITY_ABOVE_NORMAL);
	}
}
