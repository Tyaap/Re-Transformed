// CRI utility: words copied.
//
// Names not from the matched symbols are descriptive guesses, as are all parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"

extern "C"
{
	// words copied, 16 at a time after the odd ones
	void UTY_MemcpyDword(void* target, const void* source, unsigned int words)
	{
		unsigned int* to = static_cast<unsigned int*>(target);
		const unsigned int* from = static_cast<const unsigned int*>(source);
		for (unsigned int i = words & 0xF; i != 0; --i)
		{
			*to = *from;
			++to;
			++from;
		}
		for (unsigned int i = words >> 4; i != 0; --i)
		{
			for (int k = 0; k < 0x10; ++k)
			{
				to[k] = from[k];
			}
			from += 0x10;
			to += 0x10;
		}
	}
}  // extern "C"
