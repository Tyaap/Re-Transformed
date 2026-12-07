// CRI UTF tables: the common part (the column type sizes, the field count).
//
// Every name is a descriptive guess, as are the
// parameter lists.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include <math.h>
#include <mmintrin.h>
#include <string.h>

extern "C"
{
	int g_criUtf_TypeSizes[0xC] = {
		1, 1, 2, 2, 4, 4, 8, 8,
		4, 8, 4, 8
	};                              // 0x00BBD1B4
}

extern "C"
{
	int criUtf_GetTypeSize(int type)
	{
		if (0xB < type)
		{
			return 0;
		}
		return g_criUtf_TypeSizes[type];
	}

	// a UTF table's field count (from its header)
	unsigned short criUtfRtv_GetNumFields(const unsigned char* data, unsigned int size)
	{
		if (size < 0x1A)
		{
			return 0;
		}
		return static_cast<unsigned short>(data[0x18] << 8 | data[0x19]);
	}
}  // extern "C"
