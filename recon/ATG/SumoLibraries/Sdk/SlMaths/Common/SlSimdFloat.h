#pragma once

#include <xmmintrin.h>

namespace SlSimdMath { class SlSimdFloat; }
// Hand-written. A float held in a SIMD register (all four lanes the same value).
//
// Known from the PC binary: 16 bytes, 16-byte aligned (callers build an aligned copy and pass
// its address: the PC signatures take it by const reference, as MSVC cannot pass an aligned type
// by value). The value is an __m128: a copy stays in a register and its first lane is read with
// movss (007EE820). It shares a union with its four floats: its implicit copy moves dwords, and a
// local whose address is passed on is not a /GS buffer (a struct of plain floats or one holding only
// an __m128 would be). The default constructor is empty (a matched symbol, 02ECD980); the float form
// builds the value with movss, lanes 1-3 zero (007DD7B0). Guessed: the member names, the float form.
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
