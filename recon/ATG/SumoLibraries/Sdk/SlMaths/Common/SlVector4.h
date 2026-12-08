#pragma once
// The vector storage type; the SSE arithmetic lives in SlSimd.h (SlVec / SlMat), which loads from and stores to it.
// Guessed: the member names.
#include <xmmintrin.h>

namespace SlSimdMath { class SlVector4; }

namespace SlSimdMath
{
	// Aligned and holding an __m128.
	// The __m128 is a plain member, not in a union with the components.
	// The components are read through the __m128 (accessor names guessed).
	class __declspec(align(16)) SlVector4
	{
	public:
		__m128 m;

		SlVector4() {}
		// stores the four floats one by one
		SlVector4(float x, float y, float z, float w)
		{
			m.m128_f32[0] = x;
			m.m128_f32[1] = y;
			m.m128_f32[2] = z;
			m.m128_f32[3] = w;
		}
		SlVector4(const SlVector4& o) : m(o.m) {}
		SlVector4& operator=(const SlVector4& o) { m = o.m; return *this; }

		float& X() { return m.m128_f32[0]; }
		float& Y() { return m.m128_f32[1]; }
		float& Z() { return m.m128_f32[2]; }
		float& W() { return m.m128_f32[3]; }
		const float& X() const { return m.m128_f32[0]; }
		const float& Y() const { return m.m128_f32[1]; }
		const float& Z() const { return m.m128_f32[2]; }
		const float& W() const { return m.m128_f32[3]; }

		// a component by its index (x, y, z, w)
		float& operator[](int i) { return m.m128_f32[i]; }
		const float& operator[](int i) const { return m.m128_f32[i]; }
	};
	// 1 / length from the squared length: rsqrtss and one Newton step,
	//   r = (0.5 * r) * (3 - (len2 * r) * r), and 0 when len2 < 1e-20 (name guessed)
	inline float InvLengthOrZero(float lengthSquared)
	{
		const __m128 l = _mm_set_ss(lengthSquared);
		const __m128 r = _mm_rsqrt_ss(l);
		const __m128 belowEpsilon = _mm_cmplt_ss(l, _mm_set_ss(1e-20f));
		const __m128 e = _mm_sub_ss(_mm_set_ss(3.0f), _mm_mul_ss(_mm_mul_ss(l, r), r));
		return _mm_cvtss_f32(_mm_andnot_ps(belowEpsilon, _mm_mul_ss(_mm_mul_ss(_mm_set_ss(0.5f), r), e)));
	}
}

// the shared constants
extern const SlSimdMath::SlVector4 g_SlVector4_Zero;  // 0x00AA26E0
extern const SlSimdMath::SlVector4 g_SlVector4_One;  // 0x00AA26F0
extern const SlSimdMath::SlVector4 g_SlVector4_OneXYZ;  // 0x00AA2700 (1, 1, 1, 0) Name Guessed
extern const SlSimdMath::SlVector4 g_SlVector4_NegativeOne;  // 0x00AA2710
extern const SlSimdMath::SlVector4 g_SlVector4_XAxis;  // 0x00AA2790 (1, 0, 0, 0)
extern const SlSimdMath::SlVector4 g_SlVector4_YAxis;  // 0x00AA27A0 (0, 1, 0, 0)
extern const SlSimdMath::SlVector4 g_SlVector4_ZAxis;  // 0x00AA27B0 (0, 0, 1, 0)
extern SlSimdMath::SlVector4 g_SlVector4_Origin;  // 0x00AA27C0 (0, 0, 0, 1)
extern const SlSimdMath::SlVector4 g_SlVector4_Zero2;  // 0x00AA33F0 (a second zero)
extern const SlSimdMath::SlVector4 g_SlVector4_WAxis;  // 0x00AA3510 (0, 0, 0, 1)
