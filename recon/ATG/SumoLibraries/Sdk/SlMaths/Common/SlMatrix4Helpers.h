#pragma once

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

void SlMatrix4_FromDirection(SlSimdMath::SlMatrix4* out, const SlSimdMath::SlVector4& direction, const SlSimdMath::SlVector4& up, const SlSimdMath::SlVector4& position);

namespace SlSimdMath
{
	// The helpers that name the unit vector constants (SlSimdMath::cZero .. cTwo): only the objects that use them
	// include this header, so only those hold the constants (the original: the axes in ~113 objects; Length3, the only
	// user of cEpsilon, is in SlSimdLength3.h: the original has cEpsilon in 2 objects, its 2 users).

	// the identity read from the executable's constant rows, as most locals start
	inline SlMat SlMat::IdentityRows()
	{
		return SlMat(SlVec(cXAxis), SlVec(cYAxis), SlVec(cZAxis), SlVec(cWAxis));
	}

	// two locals (a matrix and its working copy) started from the identity rows, one row at a time (each constant row stored to both).
	inline void SetIdentityRows(SlMatrix4& a, SlMatrix4A& b)
	{
		__m128 r = SlVec(cXAxis).m; _mm_store_ps(&a.row[0].X(), r); _mm_store_ps(&b.r0.X(), r);
		r = SlVec(cYAxis).m; _mm_store_ps(&a.row[1].X(), r); _mm_store_ps(&b.r1.X(), r);
		r = SlVec(cZAxis).m; _mm_store_ps(&a.row[2].X(), r); _mm_store_ps(&b.r2.X(), r);
		r = SlVec(cWAxis).m; _mm_store_ps(&a.row[3].X(), r); _mm_store_ps(&b.r3.X(), r);
	}

	inline void SetIdentityRows(SlMatrix4A& a, SlMatrix4A& b)
	{
		__m128 r = SlVec(cXAxis).m; _mm_store_ps(&a.r0.X(), r); _mm_store_ps(&b.r0.X(), r);
		r = SlVec(cYAxis).m; _mm_store_ps(&a.r1.X(), r); _mm_store_ps(&b.r1.X(), r);
		r = SlVec(cZAxis).m; _mm_store_ps(&a.r2.X(), r); _mm_store_ps(&b.r2.X(), r);
		r = SlVec(cWAxis).m; _mm_store_ps(&a.r3.X(), r); _mm_store_ps(&b.r3.X(), r);
	}

	// the identity stored from the constant rows, one load/store pair per row
	inline void StoreIdentity(SlMatrix4& m)
	{
		_mm_store_ps(&m.row[0].X(), SlVec(cXAxis).m);
		_mm_store_ps(&m.row[1].X(), SlVec(cYAxis).m);
		_mm_store_ps(&m.row[2].X(), SlVec(cZAxis).m);
		_mm_store_ps(&m.row[3].X(), SlVec(cWAxis).m);
	}

	// The 4x4 inverse: the XNA Math (DirectX SDK 2010) XMMatrixInverse sequence on the transpose, except that the determinant is the dot product of the first cofactor row and the first transposed row over x, y, z only (Dot3).
	// This is the core on the transposed rows, the results through references (no array temporary).
	inline void InverseTransposed(const __m128& r0, const __m128& r1, const __m128& r2, const __m128& r3, __m128& o0, __m128& o1, __m128& o2, __m128& o3)
	{
		__m128 v00 = _mm_shuffle_ps(r2, r2, _MM_SHUFFLE(1, 1, 0, 0));
		__m128 v10 = _mm_shuffle_ps(r3, r3, _MM_SHUFFLE(3, 2, 3, 2));
		__m128 v01 = _mm_shuffle_ps(r0, r0, _MM_SHUFFLE(1, 1, 0, 0));
		__m128 v11 = _mm_shuffle_ps(r1, r1, _MM_SHUFFLE(3, 2, 3, 2));
		__m128 v02 = _mm_shuffle_ps(r2, r0, _MM_SHUFFLE(2, 0, 2, 0));
		__m128 v12 = _mm_shuffle_ps(r3, r1, _MM_SHUFFLE(3, 1, 3, 1));
		__m128 d0 = _mm_mul_ps(v00, v10);
		__m128 d1 = _mm_mul_ps(v01, v11);
		__m128 d2 = _mm_mul_ps(v02, v12);
		v00 = _mm_shuffle_ps(r2, r2, _MM_SHUFFLE(3, 2, 3, 2));
		v10 = _mm_shuffle_ps(r3, r3, _MM_SHUFFLE(1, 1, 0, 0));
		v01 = _mm_shuffle_ps(r0, r0, _MM_SHUFFLE(3, 2, 3, 2));
		v11 = _mm_shuffle_ps(r1, r1, _MM_SHUFFLE(1, 1, 0, 0));
		v02 = _mm_shuffle_ps(r2, r0, _MM_SHUFFLE(3, 1, 3, 1));
		v12 = _mm_shuffle_ps(r3, r1, _MM_SHUFFLE(2, 0, 2, 0));
		v00 = _mm_mul_ps(v00, v10);
		v01 = _mm_mul_ps(v01, v11);
		v02 = _mm_mul_ps(v02, v12);
		d0 = _mm_sub_ps(d0, v00);
		d1 = _mm_sub_ps(d1, v01);
		d2 = _mm_sub_ps(d2, v02);
		v11 = _mm_shuffle_ps(d0, d2, _MM_SHUFFLE(1, 1, 3, 1));
		v00 = _mm_shuffle_ps(r1, r1, _MM_SHUFFLE(1, 0, 2, 1));
		v10 = _mm_shuffle_ps(v11, d0, _MM_SHUFFLE(0, 3, 0, 2));
		v01 = _mm_shuffle_ps(r0, r0, _MM_SHUFFLE(0, 1, 0, 2));
		v11 = _mm_shuffle_ps(v11, d0, _MM_SHUFFLE(2, 1, 2, 1));
		__m128 v13 = _mm_shuffle_ps(d1, d2, _MM_SHUFFLE(3, 3, 3, 1));
		v02 = _mm_shuffle_ps(r3, r3, _MM_SHUFFLE(1, 0, 2, 1));
		v12 = _mm_shuffle_ps(v13, d1, _MM_SHUFFLE(0, 3, 0, 2));
		__m128 v03 = _mm_shuffle_ps(r2, r2, _MM_SHUFFLE(0, 1, 0, 2));
		v13 = _mm_shuffle_ps(v13, d1, _MM_SHUFFLE(2, 1, 2, 1));
		__m128 c0 = _mm_mul_ps(v00, v10);
		__m128 c2 = _mm_mul_ps(v01, v11);
		__m128 c4 = _mm_mul_ps(v02, v12);
		__m128 c6 = _mm_mul_ps(v03, v13);
		v11 = _mm_shuffle_ps(d0, d2, _MM_SHUFFLE(0, 0, 1, 0));
		v00 = _mm_shuffle_ps(r1, r1, _MM_SHUFFLE(2, 1, 3, 2));
		v10 = _mm_shuffle_ps(d0, v11, _MM_SHUFFLE(2, 1, 0, 3));
		v01 = _mm_shuffle_ps(r0, r0, _MM_SHUFFLE(1, 3, 2, 3));
		v11 = _mm_shuffle_ps(d0, v11, _MM_SHUFFLE(0, 2, 1, 2));
		v13 = _mm_shuffle_ps(d1, d2, _MM_SHUFFLE(2, 2, 1, 0));
		v02 = _mm_shuffle_ps(r3, r3, _MM_SHUFFLE(2, 1, 3, 2));
		v12 = _mm_shuffle_ps(d1, v13, _MM_SHUFFLE(2, 1, 0, 3));
		v03 = _mm_shuffle_ps(r2, r2, _MM_SHUFFLE(1, 3, 2, 3));
		v13 = _mm_shuffle_ps(d1, v13, _MM_SHUFFLE(0, 2, 1, 2));
		v00 = _mm_mul_ps(v00, v10);
		v01 = _mm_mul_ps(v01, v11);
		v02 = _mm_mul_ps(v02, v12);
		v03 = _mm_mul_ps(v03, v13);
		c0 = _mm_sub_ps(c0, v00);
		c2 = _mm_sub_ps(c2, v01);
		c4 = _mm_sub_ps(c4, v02);
		c6 = _mm_sub_ps(c6, v03);
		v00 = _mm_shuffle_ps(r1, r1, _MM_SHUFFLE(0, 3, 0, 3));
		v10 = _mm_shuffle_ps(d0, d2, _MM_SHUFFLE(1, 0, 2, 2));
		v10 = _mm_shuffle_ps(v10, v10, _MM_SHUFFLE(0, 2, 3, 0));
		v01 = _mm_shuffle_ps(r0, r0, _MM_SHUFFLE(2, 0, 3, 1));
		v11 = _mm_shuffle_ps(d0, d2, _MM_SHUFFLE(1, 0, 3, 0));
		v11 = _mm_shuffle_ps(v11, v11, _MM_SHUFFLE(2, 1, 0, 3));
		v02 = _mm_shuffle_ps(r3, r3, _MM_SHUFFLE(0, 3, 0, 3));
		v12 = _mm_shuffle_ps(d1, d2, _MM_SHUFFLE(3, 2, 2, 2));
		v12 = _mm_shuffle_ps(v12, v12, _MM_SHUFFLE(0, 2, 3, 0));
		v03 = _mm_shuffle_ps(r2, r2, _MM_SHUFFLE(2, 0, 3, 1));
		v13 = _mm_shuffle_ps(d1, d2, _MM_SHUFFLE(3, 2, 3, 0));
		v13 = _mm_shuffle_ps(v13, v13, _MM_SHUFFLE(2, 1, 0, 3));
		v00 = _mm_mul_ps(v00, v10);
		v01 = _mm_mul_ps(v01, v11);
		v02 = _mm_mul_ps(v02, v12);
		v03 = _mm_mul_ps(v03, v13);
		const __m128 c1 = _mm_sub_ps(c0, v00);
		c0 = _mm_add_ps(c0, v00);
		const __m128 c3 = _mm_add_ps(c2, v01);
		c2 = _mm_sub_ps(c2, v01);
		const __m128 c5 = _mm_sub_ps(c4, v02);
		c4 = _mm_add_ps(c4, v02);
		const __m128 c7 = _mm_add_ps(c6, v03);
		c6 = _mm_sub_ps(c6, v03);
		c0 = _mm_shuffle_ps(c0, c1, _MM_SHUFFLE(3, 1, 2, 0));
		c2 = _mm_shuffle_ps(c2, c3, _MM_SHUFFLE(3, 1, 2, 0));
		c4 = _mm_shuffle_ps(c4, c5, _MM_SHUFFLE(3, 1, 2, 0));
		c6 = _mm_shuffle_ps(c6, c7, _MM_SHUFFLE(3, 1, 2, 0));
		c0 = _mm_shuffle_ps(c0, c0, _MM_SHUFFLE(3, 1, 2, 0));
		c2 = _mm_shuffle_ps(c2, c2, _MM_SHUFFLE(3, 1, 2, 0));
		c4 = _mm_shuffle_ps(c4, c4, _MM_SHUFFLE(3, 1, 2, 0));
		c6 = _mm_shuffle_ps(c6, c6, _MM_SHUFFLE(3, 1, 2, 0));
		const __m128 inverse = _mm_div_ps(SlVec(cOne).m, Dot3Splat(c0, r0).m);
		o0 = _mm_mul_ps(inverse, c0);
		o1 = _mm_mul_ps(inverse, c2);
		o2 = _mm_mul_ps(inverse, c4);
		o3 = _mm_mul_ps(inverse, c6);
	}

	inline SlMat Inverse(const SlMat& m)
	{
		const SlMat mt = Transpose(m);
		const __m128 r0 = mt.r[0].m, r1 = mt.r[1].m, r2 = mt.r[2].m, r3 = mt.r[3].m;
		__m128 v00 = _mm_shuffle_ps(r2, r2, _MM_SHUFFLE(1, 1, 0, 0));
		__m128 v10 = _mm_shuffle_ps(r3, r3, _MM_SHUFFLE(3, 2, 3, 2));
		__m128 v01 = _mm_shuffle_ps(r0, r0, _MM_SHUFFLE(1, 1, 0, 0));
		__m128 v11 = _mm_shuffle_ps(r1, r1, _MM_SHUFFLE(3, 2, 3, 2));
		__m128 v02 = _mm_shuffle_ps(r2, r0, _MM_SHUFFLE(2, 0, 2, 0));
		__m128 v12 = _mm_shuffle_ps(r3, r1, _MM_SHUFFLE(3, 1, 3, 1));
		__m128 d0 = _mm_mul_ps(v00, v10);
		__m128 d1 = _mm_mul_ps(v01, v11);
		__m128 d2 = _mm_mul_ps(v02, v12);
		v00 = _mm_shuffle_ps(r2, r2, _MM_SHUFFLE(3, 2, 3, 2));
		v10 = _mm_shuffle_ps(r3, r3, _MM_SHUFFLE(1, 1, 0, 0));
		v01 = _mm_shuffle_ps(r0, r0, _MM_SHUFFLE(3, 2, 3, 2));
		v11 = _mm_shuffle_ps(r1, r1, _MM_SHUFFLE(1, 1, 0, 0));
		v02 = _mm_shuffle_ps(r2, r0, _MM_SHUFFLE(3, 1, 3, 1));
		v12 = _mm_shuffle_ps(r3, r1, _MM_SHUFFLE(2, 0, 2, 0));
		v00 = _mm_mul_ps(v00, v10);
		v01 = _mm_mul_ps(v01, v11);
		v02 = _mm_mul_ps(v02, v12);
		d0 = _mm_sub_ps(d0, v00);
		d1 = _mm_sub_ps(d1, v01);
		d2 = _mm_sub_ps(d2, v02);
		v11 = _mm_shuffle_ps(d0, d2, _MM_SHUFFLE(1, 1, 3, 1));
		v00 = _mm_shuffle_ps(r1, r1, _MM_SHUFFLE(1, 0, 2, 1));
		v10 = _mm_shuffle_ps(v11, d0, _MM_SHUFFLE(0, 3, 0, 2));
		v01 = _mm_shuffle_ps(r0, r0, _MM_SHUFFLE(0, 1, 0, 2));
		v11 = _mm_shuffle_ps(v11, d0, _MM_SHUFFLE(2, 1, 2, 1));
		__m128 v13 = _mm_shuffle_ps(d1, d2, _MM_SHUFFLE(3, 3, 3, 1));
		v02 = _mm_shuffle_ps(r3, r3, _MM_SHUFFLE(1, 0, 2, 1));
		v12 = _mm_shuffle_ps(v13, d1, _MM_SHUFFLE(0, 3, 0, 2));
		__m128 v03 = _mm_shuffle_ps(r2, r2, _MM_SHUFFLE(0, 1, 0, 2));
		v13 = _mm_shuffle_ps(v13, d1, _MM_SHUFFLE(2, 1, 2, 1));
		__m128 c0 = _mm_mul_ps(v00, v10);
		__m128 c2 = _mm_mul_ps(v01, v11);
		__m128 c4 = _mm_mul_ps(v02, v12);
		__m128 c6 = _mm_mul_ps(v03, v13);
		v11 = _mm_shuffle_ps(d0, d2, _MM_SHUFFLE(0, 0, 1, 0));
		v00 = _mm_shuffle_ps(r1, r1, _MM_SHUFFLE(2, 1, 3, 2));
		v10 = _mm_shuffle_ps(d0, v11, _MM_SHUFFLE(2, 1, 0, 3));
		v01 = _mm_shuffle_ps(r0, r0, _MM_SHUFFLE(1, 3, 2, 3));
		v11 = _mm_shuffle_ps(d0, v11, _MM_SHUFFLE(0, 2, 1, 2));
		v13 = _mm_shuffle_ps(d1, d2, _MM_SHUFFLE(2, 2, 1, 0));
		v02 = _mm_shuffle_ps(r3, r3, _MM_SHUFFLE(2, 1, 3, 2));
		v12 = _mm_shuffle_ps(d1, v13, _MM_SHUFFLE(2, 1, 0, 3));
		v03 = _mm_shuffle_ps(r2, r2, _MM_SHUFFLE(1, 3, 2, 3));
		v13 = _mm_shuffle_ps(d1, v13, _MM_SHUFFLE(0, 2, 1, 2));
		v00 = _mm_mul_ps(v00, v10);
		v01 = _mm_mul_ps(v01, v11);
		v02 = _mm_mul_ps(v02, v12);
		v03 = _mm_mul_ps(v03, v13);
		c0 = _mm_sub_ps(c0, v00);
		c2 = _mm_sub_ps(c2, v01);
		c4 = _mm_sub_ps(c4, v02);
		c6 = _mm_sub_ps(c6, v03);
		v00 = _mm_shuffle_ps(r1, r1, _MM_SHUFFLE(0, 3, 0, 3));
		v10 = _mm_shuffle_ps(d0, d2, _MM_SHUFFLE(1, 0, 2, 2));
		v10 = _mm_shuffle_ps(v10, v10, _MM_SHUFFLE(0, 2, 3, 0));
		v01 = _mm_shuffle_ps(r0, r0, _MM_SHUFFLE(2, 0, 3, 1));
		v11 = _mm_shuffle_ps(d0, d2, _MM_SHUFFLE(1, 0, 3, 0));
		v11 = _mm_shuffle_ps(v11, v11, _MM_SHUFFLE(2, 1, 0, 3));
		v02 = _mm_shuffle_ps(r3, r3, _MM_SHUFFLE(0, 3, 0, 3));
		v12 = _mm_shuffle_ps(d1, d2, _MM_SHUFFLE(3, 2, 2, 2));
		v12 = _mm_shuffle_ps(v12, v12, _MM_SHUFFLE(0, 2, 3, 0));
		v03 = _mm_shuffle_ps(r2, r2, _MM_SHUFFLE(2, 0, 3, 1));
		v13 = _mm_shuffle_ps(d1, d2, _MM_SHUFFLE(3, 2, 3, 0));
		v13 = _mm_shuffle_ps(v13, v13, _MM_SHUFFLE(2, 1, 0, 3));
		v00 = _mm_mul_ps(v00, v10);
		v01 = _mm_mul_ps(v01, v11);
		v02 = _mm_mul_ps(v02, v12);
		v03 = _mm_mul_ps(v03, v13);
		const __m128 c1 = _mm_sub_ps(c0, v00);
		c0 = _mm_add_ps(c0, v00);
		const __m128 c3 = _mm_add_ps(c2, v01);
		c2 = _mm_sub_ps(c2, v01);
		const __m128 c5 = _mm_sub_ps(c4, v02);
		c4 = _mm_add_ps(c4, v02);
		const __m128 c7 = _mm_add_ps(c6, v03);
		c6 = _mm_sub_ps(c6, v03);
		c0 = _mm_shuffle_ps(c0, c1, _MM_SHUFFLE(3, 1, 2, 0));
		c2 = _mm_shuffle_ps(c2, c3, _MM_SHUFFLE(3, 1, 2, 0));
		c4 = _mm_shuffle_ps(c4, c5, _MM_SHUFFLE(3, 1, 2, 0));
		c6 = _mm_shuffle_ps(c6, c7, _MM_SHUFFLE(3, 1, 2, 0));
		c0 = _mm_shuffle_ps(c0, c0, _MM_SHUFFLE(3, 1, 2, 0));
		c2 = _mm_shuffle_ps(c2, c2, _MM_SHUFFLE(3, 1, 2, 0));
		c4 = _mm_shuffle_ps(c4, c4, _MM_SHUFFLE(3, 1, 2, 0));
		c6 = _mm_shuffle_ps(c6, c6, _MM_SHUFFLE(3, 1, 2, 0));
		const __m128 inverse = _mm_div_ps(SlVec(cOne).m, Dot3Splat(c0, r0).m);
		return SlMat(_mm_mul_ps(inverse, c0), _mm_mul_ps(inverse, c2), _mm_mul_ps(inverse, c4), _mm_mul_ps(inverse, c6));
	}
	// Inverse on named rows (no /GS buffer)
	inline SlMatN InverseN(const SlMatN& m)
	{
		__m128 t0 = m.r0.m, t1 = m.r1.m, t2 = m.r2.m, t3 = m.r3.m;
		_MM_TRANSPOSE4_PS(t0, t1, t2, t3);
		__m128 o0, o1, o2, o3;
		InverseTransposed(t0, t1, t2, t3, o0, o1, o2, o3);
		return SlMatN(o0, o1, o2, o3);
	}
}
