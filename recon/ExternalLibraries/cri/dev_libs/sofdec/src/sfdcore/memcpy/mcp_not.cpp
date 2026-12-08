// CRI utility: bytes copied (the C library copy).
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include <string.h>

extern "C"
{
	void MEM_Copy(void* target, const void* source, unsigned int size)
	{
		memcpy(target, source, size);
	}
}  // extern "C"
