#pragma once
#include "windows.h"
#include "CriSmpTimer.h"

class CriSmpTimerLoc : public CriSmpTimer
{
public:
	virtual void Destroy() override; // 0x004DE8F0
	virtual void Start() override; // 0x004DE900
	virtual void Stop() override; // 0x004DE920
	virtual float GetElapsed() override; // 0x004DE940
	virtual void Print() override; // 0x004DE950
	virtual void GetTime(unsigned long long*, unsigned long long*) override; // 0x004DE980

	void Delay(unsigned __int64 ms);  // not in the original: the start that much later

	_LARGE_INTEGER m_frequency; // +0x8
	_LARGE_INTEGER m_startCount; // +0x10
	_LARGE_INTEGER m_stopCount; // +0x18
	int m_running; // +0x20
	char m_unknown24[0x4]; // up to the class size 0x28
};
