// CRI utility: bytes copied (the C library copy).
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include <string.h>

extern "C"
{
	// bytes copied (the C library copy)
	void MEM_Copy(void* target, const void* source, unsigned int size)
	{
		memcpy(target, source, size);
	}
}  // extern "C"
