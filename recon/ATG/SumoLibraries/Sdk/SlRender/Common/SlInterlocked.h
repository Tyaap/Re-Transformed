#pragma once

struct _SECURITY_ATTRIBUTES;
// The kernel32 interlocked counters without <windows.h>, whose macros (GetClassName,
// CreateService, ...) clash with engine member names in widely included headers. The declarations
// are the Windows SDK's own (WinBase.h), so they agree with <windows.h> when both are seen.
#ifndef _WINBASE_
#ifdef _WIN64
// compiler intrinsics in x64, named as in winnt.h (64-bit kernel32 does not export the functions)
#include <intrin.h>
#define InterlockedIncrement _InterlockedIncrement
#define InterlockedDecrement _InterlockedDecrement
#define InterlockedExchange _InterlockedExchange
#define InterlockedExchangeAdd _InterlockedExchangeAdd
#define InterlockedCompareExchange _InterlockedCompareExchange
#else
extern "C" __declspec(dllimport) long __stdcall InterlockedIncrement(long volatile* addend);
extern "C" __declspec(dllimport) long __stdcall InterlockedDecrement(long volatile* addend);
extern "C" __declspec(dllimport) long __stdcall InterlockedExchange(long volatile* target, long value);
extern "C" __declspec(dllimport) long __stdcall InterlockedExchangeAdd(long volatile* addend, long value);
extern "C" __declspec(dllimport) long __stdcall InterlockedCompareExchange(long volatile* destination, long exchange, long comparand);
#endif
extern "C" __declspec(dllimport) int __stdcall SwitchToThread();
extern "C" __declspec(dllimport) int __stdcall CloseHandle(void* handle);
extern "C" __declspec(dllimport) void* __stdcall CreateSemaphoreA(struct _SECURITY_ATTRIBUTES* attributes, long initialCount, long maximumCount, const char* name);
extern "C" __declspec(dllimport) int __stdcall ReleaseSemaphore(void* semaphore, long releaseCount, long* previousCount);
extern "C" __declspec(dllimport) unsigned long __stdcall WaitForSingleObject(void* handle, unsigned long milliseconds);
extern "C" __declspec(dllimport) void* __stdcall CreateEventA(struct _SECURITY_ATTRIBUTES* attributes, int manualReset, int initialState, const char* name);
extern "C" __declspec(dllimport) int __stdcall SetEvent(void* event);
#endif
