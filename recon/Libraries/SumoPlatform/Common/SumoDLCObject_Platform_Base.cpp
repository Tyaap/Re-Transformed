// The list of DLC callbacks, kept under its lock.
#include "SlMemory/Common/SlMemory.h"
#include "SumoDLCObject_Platform_Base.h"

void SumoDLCObject_Platform_Base::AddDLCCallbackFunc(void (*callback)(struct SumoDLCCallbackData*))
{
	m_callbackLock.Lock();
	m_callbacks.push_back(callback);
	m_callbackLock.Unlock();
}

void SumoDLCObject_Platform_Base::ClearDLCCallbacks()
{
	m_callbackLock.Lock();
	m_callbacks.clear();
	m_callbackLock.Unlock();
}

// every DLC callback told under the lock; the pending flag cleared under the second lock (the
// object in EDI)
void SumoDLCObject_Platform_Base::NotifyDLCCallbacks(const SumoDLCCallbackData& data)
{
	m_callbackLock.Lock();
	for (::std::vector<void (*)(struct SumoDLCCallbackData*)>::iterator it = m_callbacks.begin(); it != m_callbacks.end(); ++it)
	{
		(*it)(const_cast<SumoDLCCallbackData*>(&data));
	}
	m_changedLock.Lock();
	m_bContentChanged = 0;
	m_changedLock.Unlock();
	m_callbackLock.Unlock();
}
