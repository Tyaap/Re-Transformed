#pragma once
// Hand-written. SlSimdMath::SlMatrix4 has no RTTI and no out-of-line methods, so nothing about it is generated; this is the
// minimum the reconstructed code needs.
// Known: 64 bytes, four 16-byte rows copied with SSE moves (a transform: three axes and the position in the last row, as
// WeaponObject keeps). Assumed: the member names.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <xmmintrin.h>

namespace SlSimdMath { class SlVector4; }

namespace SlSimdMath
{
	// An aggregate (no constructors): a brace-initialised SlMatrix4 is static data (the shared identity); with a constructor it
	// would be initialised at run time.
	class SlMatrix4
	{
	public:
		SlVector4 row[4];
	};
}
