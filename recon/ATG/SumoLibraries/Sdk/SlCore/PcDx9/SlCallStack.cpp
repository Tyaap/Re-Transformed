// SlCallStack.cpp: on the PC its code follows SlClock_Platform's GetSystemTime.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlMemory/Common/SlDebugHeap.h"

// the return addresses of the calling frames (EBP chain) within this thread's stack, the first
// `skip` frames left out and a repeated address kept once; the number stored
int SlGetCallStack(void** addresses, int count, int skip)
{
	unsigned int* frame = 0;
	unsigned int stackLimit = 0;
	unsigned int stackBase = 0;
	__asm
	{
		mov frame, ebp
		mov eax, fs: [8]
		mov stackLimit, eax
		mov eax, fs : [4]
		mov stackBase, eax
	}
	if (frame == 0)
	{
		return 0;
	}
	// (this function's own frame is left out)
	frame = reinterpret_cast<unsigned int*>(*frame);
	int index = 0;
	if (frame == 0)
	{
		return 0;
	}
	int stored = 0;
	while (stored < count)
	{
		unsigned int* const next = reinterpret_cast<unsigned int*>(*frame);
		if (next == 0)
		{
			return stored;
		}
		if (next[0] < stackLimit || next[0] >= stackBase)
		{
			break;
		}
		if (index >= skip)
		{
			*addresses++ = reinterpret_cast<void*>(frame[1]);
			if (index >= skip + 1 && addresses[-1] == addresses[-2])
			{
				--addresses;
				--stored;
			}
			++stored;
		}
		++index;
		frame = next;
	}
	return stored;
}
