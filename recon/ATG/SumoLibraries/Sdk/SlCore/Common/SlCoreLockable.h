#pragma once
// Hand-written (docs/Overrides.csv: hand). SlCore's lockable: a lock word set while the owner is busy and
// the listener told around it; the sweep and prune, the pair managers and the constraints are lockables, the
// collision world the sweep and prune's listener.
//
// Known: the class names (SlCoreLockable, SlCoreLockableListener and its OnLock / OnUnlock), the
// constructor (two InterlockedExchange of the lock, the listener cleared: every PC owner's
// constructor). Assumed: the member names.
// Not verified against the running game.
#include "SlRender/Common/SlInterlocked.h"

// Told when a lockable (a constraint while it is being reset) is locked and unlocked (the original's SlCoreLockableListener:
// OnLock, OnUnlock).
class SlCoreLockableListener
{
public:
	virtual ~SlCoreLockableListener() {}
	virtual void OnLock() {}
	virtual void OnUnlock() {}
};

// A lock (the original's SlCoreLockable, its listener told): a constraint holds one while it is reset; the
// body reads it (an interlocked add of 0) before resetting its constraints.
class SlCoreLockable
{
public:
	SlCoreLockable()
	{
		InterlockedExchange(&m_lock, 0);
		InterlockedExchange(&m_lock, 0);
		m_pListener = 0;
	}
	void Lock()
	{
		if (m_pListener != 0)
		{
			m_pListener->OnLock();
		}
		InterlockedExchange(&m_lock, 1);
	}
	void Unlock()
	{
		InterlockedExchange(&m_lock, 0);
		if (m_pListener != 0)
		{
			m_pListener->OnUnlock();
		}
	}

	volatile long m_lock;                   // +0x0 set while locked
	SlCoreLockableListener* m_pListener;  // +0x4
};
