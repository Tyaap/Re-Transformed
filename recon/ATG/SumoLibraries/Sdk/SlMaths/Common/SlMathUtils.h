#pragma once
// Hand-written. SlMaths' small scalar / vector / matrix helpers. The header name is a guess.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>

namespace SlSimdMath { class SlVector4; }

// The smaller of two values (returned by value).
float SlPowf(float x, float y);                                                                 // 0x0046D260
float SlMinFloat(const float* a, const float* b);                                              // 0x00466780
// The value's place between low and high as 0..1: 0 at or below low (and when the range is empty),
// 1 above high.
float SlUnitRatio(float value, float low, float high);                                                          // 0x004AC8D0

// out = from + t * (to - from)
void SlVector4_Lerp(SlSimdMath::SlVector4* out, const SlSimdMath::SlVector4* from, const SlSimdMath::SlVector4* to, float t);   // 0x004AC8A0

// Moves a value towards a target by at most the step, without overshooting.
void SlMoveTowards(float* value, float target, float step);                                                     // 0x004A58C0

// Each row of a 4x4 matrix turned about one axis: the matrix times a rotation.
void SlMatrix_RotateLocalZ(float angle, SlSimdMath::SlMatrix4& matrix);                                       // 0x004CAC60
void SlMatrix_RotateLocalX(float angle, SlSimdMath::SlMatrix4& matrix);                                       // 0x004CADE0
void SlMatrix_RotateLocalY(float angle, SlSimdMath::SlMatrix4& matrix);                                       // 0x004CAF60

// The first two rows turned about Z (rows 2 and 3 kept): row 0 becomes c * row0 + s * row1, row 1
// c * row1 - s * row0.
inline void SlMatrix_RotateLocalZ(SlSimdMath::SlMatrix4& matrix, float angle)  // 0x007ABCF0
{
	using namespace SlSimdMath;
	const float c = cosf(angle);
	const float s = sinf(angle);
	Multiply(SlMat(SlVec(c, s, 0.0f, 0.0f), SlVec(-s, c, 0.0f, 0.0f), SlVec(cZAxis), SlVec(cWAxis)), matrix).Store(matrix);
}
