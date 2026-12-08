#pragma once

#include <xmmintrin.h>

namespace SlSimdMath { class SlSimdFloat; }
// A float held in a SIMD register.
//
// The value is an __m128, so a copy stays in a register and its first lane is read with movss. It shares a union with
// its four floats, so its implicit copy moves dwords. The float form loads the first lane and zeroes lanes 1-3.
// Guessed: the member names, the float form.
namespace SlSimdMath
{
	class __declspec(align(16)) SlSimdFloat
	{
	public:
		inline SlSimdFloat() {}
		inline SlSimdFloat(float f) { m_value = _mm_load_ss(&f); }

		union
		{
			__m128 m_value;
			struct
			{
				float x, y, z, w;
			};
		};
	};
}
