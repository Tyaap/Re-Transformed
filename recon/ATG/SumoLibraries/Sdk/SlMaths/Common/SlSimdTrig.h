#pragma once
// Four-lane sine and cosine (the engine's SIMD trigonometry, inlined where it is used). The angle
// is reduced to the nearest multiple q of pi/2 (pi/2 split in two parts for precision); the
// remainder's sine or cosine polynomial is picked by q's low bit and negated by q's second bit (the
// cosine is the sine a quarter turn on: q + 1). Each function keeps its splatted constants as
// function-local statics built on first use; their source vectors are header constants, so each
// translation unit has its own copy.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <emmintrin.h>

class half;

namespace SlSimdConst
{
	struct __declspec(align(16)) IVec4
	{
		unsigned int u[4];
	};

	static const Vec4 kTwoOverPi = { { 0.63661975f, 0.63661975f, 0.63661975f, 0.63661975f } };
	// the sine polynomial's coefficients (x^7, x^5, x^3) and pi/2
	static const Vec4 kSinCoefficients = { { -0.0001950727f, 0.008332076f, -0.16666652f, 1.5707964f } };
	// the cosine polynomial's coefficients (x^6, x^4, x^2) and the rest of pi/2
	static const Vec4 kCosCoefficients = { { -0.0013602249f, 0.041656695f, -0.49999902f, 7.54979e-08f } };
	static const IVec4 kIntThree = { { 3, 3, 3, 3 } };
	static const IVec4 kIntOne = { { 1, 1, 1, 1 } };
	static const IVec4 kIntTwo = { { 2, 2, 2, 2 } };
	static const IVec4 kSignBits = { { 0x80000000u, 0x80000000u, 0x80000000u, 0x80000000u } };
}

namespace SlSimdMath
{
	namespace SlSimdTrigDetail
	{
		inline __m128i IntConstantAt(const void* p) { return *reinterpret_cast<const __m128i*>(p); }

		// the polynomial of the remainder x picked by the quadrant (sine for an even quadrant), negated
		// in quadrants 2 and 3
		inline SlVec Evaluate(const SlVec& x, __m128i quadrant,
			const SlVec& c0, const SlVec& c1, const SlVec& c2, const SlVec& s0, const SlVec& s1, const SlVec& s2,
			const SlVec& one, const SlVec& signMask)
		{
			const SlVec x2 = x * x;
			const __m128i zero = _mm_setzero_si128();
			const SlVec even = _mm_castsi128_ps(_mm_cmpeq_epi32(_mm_and_si128(quadrant, IntConstantAt(&SlSimdConst::kIntOne)), zero));
			const SlVec cosine = ((x2 * c0 + c1) * x2 + c2) * x2 + one;
			const SlVec selected = Or(AndNot(even, cosine), And(((x2 * s0 + s1) * x2 + s2) * (x2 * x) + x, even));
			const SlVec positive = _mm_castsi128_ps(_mm_cmpeq_epi32(_mm_and_si128(quadrant, IntConstantAt(&SlSimdConst::kIntTwo)), zero));
			return Or(AndNot(positive, Xor(selected, signMask)), And(selected, positive));
		}
	}

	inline SlVec Sin(const SlVec& angle)
	{
		static const __m128 twoOverPi = ConstantAt(&SlSimdConst::kTwoOverPi).m;
		static const __m128 half = SlSimdMath::SlVec(SlSimdMath::cHalf).m;
		static const __m128 piOver2 = SplatW(ConstantAt(&SlSimdConst::kSinCoefficients)).m;
		static const __m128 piOver2Rest = SplatW(ConstantAt(&SlSimdConst::kCosCoefficients)).m;
		static const __m128 c0 = SplatX(ConstantAt(&SlSimdConst::kCosCoefficients)).m;
		static const __m128 c1 = SplatY(ConstantAt(&SlSimdConst::kCosCoefficients)).m;
		static const __m128 c2 = SplatZ(ConstantAt(&SlSimdConst::kCosCoefficients)).m;
		static const __m128 s0 = SplatX(ConstantAt(&SlSimdConst::kSinCoefficients)).m;
		static const __m128 s1 = SplatY(ConstantAt(&SlSimdConst::kSinCoefficients)).m;
		static const __m128 s2 = SplatZ(ConstantAt(&SlSimdConst::kSinCoefficients)).m;
		static const __m128 one = SlVec(cOne).m;
		static const __m128 signMask = ConstantAt(&SlSimdConst::kSignBits).m;
		const SlVec scaled = angle * SlVec(twoOverPi);
		const __m128i nearest = _mm_cvttps_epi32((Or(And(scaled, SlVec(signMask)), SlVec(half)) + scaled).m);
		const __m128i quadrant = _mm_and_si128(nearest, SlSimdTrigDetail::IntConstantAt(&SlSimdConst::kIntThree));
		const SlVec q = _mm_cvtepi32_ps(nearest);
		const SlVec x = angle - q * SlVec(piOver2) - q * SlVec(piOver2Rest);
		return SlSimdTrigDetail::Evaluate(x, quadrant, c0, c1, c2, s0, s1, s2, one, signMask);
	}

	inline SlVec Cos(const SlVec& angle)
	{
		static const __m128 twoOverPi = ConstantAt(&SlSimdConst::kTwoOverPi).m;
		static const __m128 half = SlSimdMath::SlVec(SlSimdMath::cHalf).m;
		static const __m128 piOver2 = SplatW(ConstantAt(&SlSimdConst::kSinCoefficients)).m;
		static const __m128 piOver2Rest = SplatW(ConstantAt(&SlSimdConst::kCosCoefficients)).m;
		static const __m128 c0 = SplatX(ConstantAt(&SlSimdConst::kCosCoefficients)).m;
		static const __m128 c1 = SplatY(ConstantAt(&SlSimdConst::kCosCoefficients)).m;
		static const __m128 c2 = SplatZ(ConstantAt(&SlSimdConst::kCosCoefficients)).m;
		static const __m128 s0 = SplatX(ConstantAt(&SlSimdConst::kSinCoefficients)).m;
		static const __m128 s1 = SplatY(ConstantAt(&SlSimdConst::kSinCoefficients)).m;
		static const __m128 s2 = SplatZ(ConstantAt(&SlSimdConst::kSinCoefficients)).m;
		static const __m128 one = SlVec(cOne).m;
		static const __m128 signMask = ConstantAt(&SlSimdConst::kSignBits).m;
		const SlVec scaled = angle * SlVec(twoOverPi);
		const __m128i nearest = _mm_cvttps_epi32((Or(And(scaled, SlVec(signMask)), SlVec(half)) + scaled).m);
		const __m128i quadrant = _mm_add_epi32(_mm_and_si128(nearest, SlSimdTrigDetail::IntConstantAt(&SlSimdConst::kIntThree)),
			SlSimdTrigDetail::IntConstantAt(&SlSimdConst::kIntOne));
		const SlVec q = _mm_cvtepi32_ps(nearest);
		const SlVec x = angle - q * SlVec(piOver2) - q * SlVec(piOver2Rest);
		return SlSimdTrigDetail::Evaluate(x, quadrant, c0, c1, c2, s0, s1, s2, one, signMask);
	}
}
