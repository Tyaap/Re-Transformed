#pragma once
#include "SlRender/Common/SlInterlocked.h"
#include "SlSceneRttiEnsureVTableAtZeroOffset.h"

class SlSceneRtti : public SlSceneRttiEnsureVTableAtZeroOffset
{
public:
	virtual ~SlSceneRtti() {} // 0x0044C170
	virtual int Id() const; // 0x0044C100
	virtual int Is(unsigned int id); // 0x0044C130
	virtual void OnRefCount0(); // 0x0075B850

	SlSceneRtti() { InterlockedExchange(&m_refCount, 0); }
	static int CreateId() { static int id; return id++; }  // the counter (zero-initialised, no guard)
	static int ClassId() { static int s_id = CreateId(); return s_id; }

	long volatile m_refCount; // +0x4
};
