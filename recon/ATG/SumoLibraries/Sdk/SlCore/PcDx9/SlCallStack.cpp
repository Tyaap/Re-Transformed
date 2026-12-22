#include "SlMemory/Common/SlMemory.h"
#include "SlMemory/Common/SlDebugHeap.h"
#include <windows.h>

// the return addresses of the calling frames, the first `skip` frames left out; the number stored is returned. (The
// original walks the EBP chain, which x64 does not have.)
int SlGetCallStack(void** addresses, int count, int skip)
{
	// (this function's own frame and its caller's are left out)
	return RtlCaptureStackBackTrace(skip + 2, count, addresses, 0);
}
