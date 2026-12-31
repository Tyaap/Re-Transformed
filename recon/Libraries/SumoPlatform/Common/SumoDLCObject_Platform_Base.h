#pragma once
#include "vector"
#include "SlCore/Common/SlMutex.h"
#include "Libraries/Race/Source/RacingGame/SumoDLCCallback.h"

class SumoUser;

class SumoDLCObject_Platform_Base
{
public:
	virtual int Update(SumoUser*) = 0;
	virtual ~SumoDLCObject_Platform_Base(); // 0x0048C270

	void AddDLCCallbackFunc(void (*callback)(struct SumoDLCCallbackData*));  // 0x0048DF60
	SumoDLCObject_Platform_Base() : m_unknown30(0), m_bContentChanged(0) {}
	void TriggerDLCCallbacks(const SumoDLCCallbackData& data);  // 0x0048E040

	void ClearDLCCallbacks();  // 0x0048DFF0

	std::vector<void (*)(struct SumoDLCCallbackData*)> m_callbacks; // +0x4
	SlMutex m_callbackLock; // +0x14
	unsigned int m_unknown30; // +0x30
	int m_bContentChanged; // +0x34
	SlMutex m_changedLock; // +0x38
};
