#pragma once
// Guessed: the member names.
#include "SlVector4.h"
#include <xmmintrin.h>

namespace SlSimdMath { class SlVector4; }

namespace SlSimdMath
{
	// An aggregate (no constructors).
	class SlMatrix4
	{
	public:
		SlVector4 row[4];
	};
}
