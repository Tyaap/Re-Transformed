#pragma once
#include "CriSmpTimer.h"
#include "CriSmpMvSystemTimer.h"
#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriHeap/CriAllocator.h"

class _criheap_struct;

// base CriAllocator
class CriSmpMvSystemTimerLoc : public CriSmpMvSystemTimer, public CriAllocator
{
public:
	virtual void Start() override; // 0x004DD7D0
	virtual void Stop() override; // 0x004DD800
	virtual void Pause(int) override; // 0x004DD830
	virtual void GetTime(unsigned long long*, unsigned long long*) override; // 0x004DD890
	virtual ~CriSmpMvSystemTimerLoc(); // 0x004DD770
	virtual void Destroy(); // 0x004DD7A0
	virtual void Update() {}  // CriSmpMvSystemTimer::Update // 0x0075B850

	void Delay(unsigned __int64 ms);  // not in the original: the running time that much earlier

	_criheap_struct* m_heap;  // +0x04
	CriSmpTimer* m_pTimer;  // +0x08
	int m_paused;  // +0x0C
	char m_unknown10[8];  // +0x10
	unsigned __int64 m_lastTime;  // +0x18
	unsigned __int64 m_unit;  // +0x20
	unsigned __int64 m_pausedTime;  // +0x28 the time before the pause
};
