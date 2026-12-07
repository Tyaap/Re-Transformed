#pragma once
// Hand-written (moved out of SlCollisionWorldClasses.h): the original's SlMutex. Not verified against the running game.

// the kernel32 critical section without <windows.h> (the same declarations as WinBase.h's)
struct _RTL_CRITICAL_SECTION;
extern "C" __declspec(dllimport) void __stdcall InitializeCriticalSection(_RTL_CRITICAL_SECTION* section);
extern "C" __declspec(dllimport) void __stdcall DeleteCriticalSection(_RTL_CRITICAL_SECTION* section);
extern "C" __declspec(dllimport) void __stdcall EnterCriticalSection(_RTL_CRITICAL_SECTION* section);
extern "C" __declspec(dllimport) void __stdcall LeaveCriticalSection(_RTL_CRITICAL_SECTION* section);

// a critical section that knows whether it was made (the original's SlMutex)
class SlMutex
{
public:
	SlMutex()
	{
		m_initialised = 0;
		InitializeCriticalSection(Section());
		m_initialised = 1;
	}

	~SlMutex()
	{
		if (m_initialised != 0)
		{
			m_initialised = 0;
			DeleteCriticalSection(Section());
		}
	}

	void Lock() const
	{
		EnterCriticalSection(Section());
	}

	void Unlock() const
	{
		LeaveCriticalSection(Section());
	}

	_RTL_CRITICAL_SECTION* Section() const
	{
		return reinterpret_cast<_RTL_CRITICAL_SECTION*>(const_cast<void**>(m_section));
	}

	void* m_section[6];                     // +0x00 the CRITICAL_SECTION
	int m_initialised;                      // +0x18
};

// a mutex held for a scope (name invented; e.g. SeLimbo::AddNode keeps the mutex in
// its frame and leaves it on unwinding)
class SlMutexLock
{
public:
	explicit SlMutexLock(const SlMutex& mutex) : m_pMutex(&mutex)
	{
		m_pMutex->Lock();
	}

	~SlMutexLock()
	{
		m_pMutex->Unlock();
	}

private:
	const SlMutex* m_pMutex;
};
