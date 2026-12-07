// Identifiers that are not from the matched symbols
// (NotifyDLCCallbacks, the m_* members, the k* constants, locals, parameter
// names) are descriptive guesses.
#include "SlMemory/Common/SlMemory.h"
#include "SumoDLCObject_Platform.h"

class SumoUser;

namespace
{
	// value Update hands to the callbacks, and the value it returns; meanings not known
	const int kCallbackEvent_ContentChanged = 1;
	const int kUpdateResult = 2;
}

// Only member destruction: m_changedLock, then m_callbackLock (each SlMutex deletes its section if it
// was made), then the m_callbacks vector.
SumoDLCObject_Platform_Base::~SumoDLCObject_Platform_Base()
{
}

int SumoDLCObject_Platform::Update(SumoUser*)
{
	if (m_bContentChanged != 0)
	{
		// NotifyDLCCallbacks clears m_bContentChanged
		const SumoDLCCallbackData event = { kCallbackEvent_ContentChanged };
		NotifyDLCCallbacks(event);
	}
	return kUpdateResult;
}

SumoDLCObject_Platform::~SumoDLCObject_Platform()
{
}
