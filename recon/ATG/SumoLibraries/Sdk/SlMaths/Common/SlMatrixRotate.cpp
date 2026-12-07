// Each row (x, y, z, w) of a 4x4 matrix is turned about one axis: the matrix times a rotation.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>

namespace
{
	// kept: the same in-line row transform at all 12 rows in two fixed add orders: a shared SDK inline
	// (as SlSimd.h Transform), its own name unknown
	// a row v through the rotation rows r0..r3: x, y, z, w splatted, then added in the order the
	// function's source has: (w, y) + (x, z) or (x, z) + (w, y)
	inline __m128 RotateRowWY(const __m128& v, const __m128& r0, const __m128& r1, const __m128& r2, const __m128& r3)
	{
		const __m128 w = _mm_mul_ps(_mm_shuffle_ps(v, v, 0xFF), r3);
		const __m128 y = _mm_mul_ps(_mm_shuffle_ps(v, v, 0x55), r1);
		const __m128 wy = _mm_add_ps(w, y);
		const __m128 x = _mm_mul_ps(_mm_shuffle_ps(v, v, 0x00), r0);
		const __m128 z = _mm_mul_ps(_mm_shuffle_ps(v, v, 0xAA), r2);
		const __m128 xz = _mm_add_ps(x, z);
		return _mm_add_ps(wy, xz);
	}

	inline __m128 RotateRowXZ(const __m128& v, const __m128& r0, const __m128& r1, const __m128& r2, const __m128& r3)
	{
		const __m128 x = _mm_mul_ps(_mm_shuffle_ps(v, v, 0x00), r0);
		const __m128 z = _mm_mul_ps(_mm_shuffle_ps(v, v, 0xAA), r2);
		const __m128 xz = _mm_add_ps(x, z);
		const __m128 w = _mm_mul_ps(_mm_shuffle_ps(v, v, 0xFF), r3);
		const __m128 y = _mm_mul_ps(_mm_shuffle_ps(v, v, 0x55), r1);
		const __m128 wy = _mm_add_ps(w, y);
		return _mm_add_ps(xz, wy);
	}
}

void SlMatrix_RotateLocalY(float angle, SlSimdMath::SlMatrix4& matrix)
{
	using namespace SlSimdMath;
	const float c = cosf(angle);
	const float s = sinf(angle);
	const __m128 r0 = SlVec(c, 0.0f, -s, 0.0f).m;
	const __m128 r1 = SlVec(cYAxis).m;
	const __m128 r2 = SlVec(s, 0.0f, c, 0.0f).m;
	const __m128 r3 = SlVec(g_SlVector4_WAxis).m;
	SlVec(RotateRowWY(SlVec(matrix.row[0]).m, r0, r1, r2, r3)).Store(matrix.row[0]);
	SlVec(RotateRowWY(SlVec(matrix.row[1]).m, r0, r1, r2, r3)).Store(matrix.row[1]);
	SlVec(RotateRowWY(SlVec(matrix.row[2]).m, r0, r1, r2, r3)).Store(matrix.row[2]);
	SlVec(RotateRowWY(SlVec(matrix.row[3]).m, r0, r1, r2, r3)).Store(matrix.row[3]);
}

void SlMatrix_RotateLocalX(float angle, SlSimdMath::SlMatrix4& matrix)
{
	using namespace SlSimdMath;
	const float c = cosf(angle);
	const float s = sinf(angle);
	const __m128 r0 = SlVec(cXAxis).m;
	const __m128 r1 = SlVec(0.0f, c, s, 0.0f).m;
	const __m128 r2 = SlVec(0.0f, -s, c, 0.0f).m;
	const __m128 r3 = SlVec(cWAxis).m;
	SlVec(RotateRowXZ(SlVec(matrix.row[0]).m, r0, r1, r2, r3)).Store(matrix.row[0]);
	SlVec(RotateRowXZ(SlVec(matrix.row[1]).m, r0, r1, r2, r3)).Store(matrix.row[1]);
	SlVec(RotateRowXZ(SlVec(matrix.row[2]).m, r0, r1, r2, r3)).Store(matrix.row[2]);
	SlVec(RotateRowXZ(SlVec(matrix.row[3]).m, r0, r1, r2, r3)).Store(matrix.row[3]);
}

void SlMatrix_RotateLocalZ(float angle, SlSimdMath::SlMatrix4& matrix)
{
	using namespace SlSimdMath;
	const float c = cosf(angle);
	const float s = sinf(angle);
	const __m128 r0 = SlVec(c, s, 0.0f, 0.0f).m;
	const __m128 r1 = SlVec(-s, c, 0.0f, 0.0f).m;
	const __m128 r2 = SlVec(cZAxis).m;
	const __m128 r3 = SlVec(cWAxis).m;
	SlVec(RotateRowXZ(SlVec(matrix.row[0]).m, r0, r1, r2, r3)).Store(matrix.row[0]);
	SlVec(RotateRowXZ(SlVec(matrix.row[1]).m, r0, r1, r2, r3)).Store(matrix.row[1]);
	SlVec(RotateRowXZ(SlVec(matrix.row[2]).m, r0, r1, r2, r3)).Store(matrix.row[2]);
	SlVec(RotateRowXZ(SlVec(matrix.row[3]).m, r0, r1, r2, r3)).Store(matrix.row[3]);
}
