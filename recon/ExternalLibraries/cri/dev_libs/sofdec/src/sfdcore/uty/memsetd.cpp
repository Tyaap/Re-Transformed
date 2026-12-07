// CRI utility: words set.
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"

extern "C"
{
	// words set from the end, 16 at a time after the odd ones
	void UTY_MemsetDword(void* target, unsigned int value, unsigned int words)
	{
		unsigned int* at = static_cast<unsigned int*>(target) + words;
		for (unsigned int i = words & 0xF; i != 0; --i)
		{
			--at;
			*at = value;
		}
		for (unsigned int i = words >> 4; i != 0; --i)
		{
			for (int k = 1; k <= 0x10; ++k)
			{
				at[-k] = value;
			}
			at -= 0x10;
		}
	}
}  // extern "C"
