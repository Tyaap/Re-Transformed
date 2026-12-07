#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SlMatrixStack.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "SlCore/PcDx9/SlThread_Platform.h"

// the thread's stack over the given matrices: empty (the current matrix the first one, the
// identity)
void SlSimdMath::SlMatrixStack::InitMatrixStack(SlSimdMath::SlMatrix4* matrices, unsigned int count)
{
	SlSimdMath::StoreIdentity(*matrices);
	g_tlsThreadLocalStorage.m_pMatrixStackBottom = matrices;
	g_tlsThreadLocalStorage.m_pMatrixStackTop = matrices;
	g_tlsThreadLocalStorage.m_pMatrixStackEnd = matrices + count;
}

void SlSimdMath::SlMatrixStack::PushMatrix()
{
	SlSimdMath::SlMatrix4* const top = g_tlsThreadLocalStorage.m_pMatrixStackTop;
	SlSimdMath::SlMatrix4* const next = top + 1;
	if (next < g_tlsThreadLocalStorage.m_pMatrixStackEnd)
	{
		SlSimdMath::CopyMatrix(*next, *top);
		g_tlsThreadLocalStorage.m_pMatrixStackTop = next;
	}
}

void SlSimdMath::SlMatrixStack::PushLoadMatrix(const SlSimdMath::SlMatrix4& matrix)
{
	SlSimdMath::SlMatrix4* const next = g_tlsThreadLocalStorage.m_pMatrixStackTop + 1;
	if (next < g_tlsThreadLocalStorage.m_pMatrixStackEnd)
	{
		g_tlsThreadLocalStorage.m_pMatrixStackTop = next;
		SlSimdMath::CopyMatrix(*next, matrix);
	}
}

void SlSimdMath::SlMatrixStack::PopMatrix()
{
	if (g_tlsThreadLocalStorage.m_pMatrixStackTop > g_tlsThreadLocalStorage.m_pMatrixStackBottom)
	{
		--g_tlsThreadLocalStorage.m_pMatrixStackTop;
	}
}

void SlSimdMath::SlMatrixStack::UnitMatrix()
{
	SlSimdMath::StoreIdentity(*g_tlsThreadLocalStorage.m_pMatrixStackTop);
}

void SlSimdMath::SlMatrixStack::GetMatrix(SlSimdMath::SlMatrix4* matrix)
{
	SlSimdMath::CopyMatrix(*matrix, *g_tlsThreadLocalStorage.m_pMatrixStackTop);
}

// Building matrices on the stack: the identity push, the 3x3 read, the translation / scale /
// rotation multiplies and the projections. The orthographic and frustum projections overwrite
// the current matrix (right-handed: depth maps to [0, 1] looking down -z; left-handed: down +z);
// the perspective helpers turn a vertical field of view (radians), aspect ratio and the near
// and far planes into a frustum, PerspectiveRH also shifting it by an offset (fractions of the
// half width / height).
void SlSimdMath::SlMatrixStack::Translate(float x, float y, float z)
{
	using namespace SlSimdMath;
	SlVector4& position = g_tlsThreadLocalStorage.m_pMatrixStackTop->row[3];
	SetW(SlVec(x, y, z, 0.0f), SlVec(position)).Store(position);
}

// the current matrix becomes the given one times it (rows: x * row0 + z * row2 + (y * row1 +
// w * row3), in the PC code's SSE order)
void SlSimdMath::SlMatrixStack::MultiMatrix(const SlSimdMath::SlMatrix4& matrix)
{
	using namespace SlSimdMath;
	SlMatrix4& top = *g_tlsThreadLocalStorage.m_pMatrixStackTop;
	const __m128 t0 = SlVec(top.row[0]).m;
	const __m128 t1 = SlVec(top.row[1]).m;
	const __m128 t2 = SlVec(top.row[2]).m;
	const __m128 t3 = SlVec(top.row[3]).m;
	const __m128 v0 = SlVec(matrix.row[0]).m;
	const __m128 r0 = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(v0, v0, 0x55), t1), _mm_mul_ps(_mm_shuffle_ps(v0, v0, 0xFF), t3)),
		_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(v0, v0, 0x00), t0), _mm_mul_ps(_mm_shuffle_ps(v0, v0, 0xAA), t2)));
	const __m128 v1 = SlVec(matrix.row[1]).m;
	const __m128 r1 = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(v1, v1, 0x55), t1), _mm_mul_ps(_mm_shuffle_ps(v1, v1, 0xFF), t3)),
		_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(v1, v1, 0x00), t0), _mm_mul_ps(_mm_shuffle_ps(v1, v1, 0xAA), t2)));
	const __m128 v2 = SlVec(matrix.row[2]).m;
	const __m128 r2 = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(v2, v2, 0x55), t1), _mm_mul_ps(_mm_shuffle_ps(v2, v2, 0xFF), t3)),
		_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(v2, v2, 0x00), t0), _mm_mul_ps(_mm_shuffle_ps(v2, v2, 0xAA), t2)));
	const __m128 v3 = SlVec(matrix.row[3]).m;
	const __m128 r3 = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(v3, v3, 0x55), t1), _mm_mul_ps(_mm_shuffle_ps(v3, v3, 0xFF), t3)),
		_mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(v3, v3, 0x00), t0), _mm_mul_ps(_mm_shuffle_ps(v3, v3, 0xAA), t2)));
	SlSimdMath::SlVec(r0).Store(top.row[0]);
	SlSimdMath::SlVec(r1).Store(top.row[1]);
	SlSimdMath::SlVec(r2).Store(top.row[2]);
	SlSimdMath::SlVec(r3).Store(top.row[3]);
}

void SlSimdMath::SlMatrixStack::PushUnitMatrix()
{
	SlSimdMath::SlMatrix4* const next = g_tlsThreadLocalStorage.m_pMatrixStackTop + 1;
	if (next < g_tlsThreadLocalStorage.m_pMatrixStackEnd)
	{
		SlSimdMath::StoreIdentity(*next);
		g_tlsThreadLocalStorage.m_pMatrixStackTop = next;
	}
}

void SlSimdMath::SlMatrixStack::GetMatrix33on44(SlSimdMath::SlMatrix4* matrix)
{
	using namespace SlSimdMath;
	const SlMatrix4& top = *g_tlsThreadLocalStorage.m_pMatrixStackTop;
	SetW(SlVec(top.row[0]), SlVec(matrix->row[0])).Store(matrix->row[0]);
	SetW(SlVec(top.row[1]), SlVec(matrix->row[1])).Store(matrix->row[1]);
	SetW(SlVec(top.row[2]), SlVec(matrix->row[2])).Store(matrix->row[2]);
}

void SlSimdMath::SlMatrixStack::TranslateV(const SlSimdMath::SlVector4& offset)
{
	using namespace SlSimdMath;
	SlMatrix4R m;
	SlVec(cXAxis).Store(m.row[0]);
	SlVec(cYAxis).Store(m.row[1]);
	SlVec(cZAxis).Store(m.row[2]);
	SlVec(offset).Store(m.row[3]);
	MultiMatrix(m.AsMatrix4());
}

void SlSimdMath::SlMatrixStack::Scale(float x, float y, float z)
{
	using namespace SlSimdMath;
	SlMatrix4R m;
	SlSimdMath::SlVec(_mm_setr_ps(x, 0.0f, 0.0f, 0.0f)).Store(m.row[0]);
	SlSimdMath::SlVec(_mm_setr_ps(0.0f, y, 0.0f, 0.0f)).Store(m.row[1]);
	SlSimdMath::SlVec(_mm_setr_ps(0.0f, 0.0f, z, 0.0f)).Store(m.row[2]);
	SlVec(g_SlVector4_WAxis).Store(m.row[3]);
	MultiMatrix(m.AsMatrix4());
}

void SlSimdMath::SlMatrixStack::ScaleV(const SlSimdMath::SlVector4& scale)
{
	using namespace SlSimdMath;
	const SlVec zero(_mm_set_ss(0.0f));
	const SlVec v(scale);
	SlMatrix4R m;
	Make4(v, zero, zero, zero).Store(m.row[0]);
	Make4(zero, SplatY(v), zero, zero).Store(m.row[1]);
	Make4(zero, zero, SplatZ(v), zero).Store(m.row[2]);
	SlVec(g_SlVector4_WAxis).Store(m.row[3]);
	MultiMatrix(m.AsMatrix4());
}

void SlSimdMath::SlMatrixStack::RotateX(float angle)
{
	using namespace SlSimdMath;
	const float c = cosf(angle);
	const float s = sinf(angle);
	SlMatrix4R m;
	SlVec(cXAxis).Store(m.row[0]);
	SlVec(0.0f, c, -s, 0.0f).Store(m.row[1]);
	SlVec(0.0f, s, c, 0.0f).Store(m.row[2]);
	SlVec(g_SlVector4_WAxis).Store(m.row[3]);
	MultiMatrix(m.AsMatrix4());
}

void SlSimdMath::SlMatrixStack::RotateY(float angle)
{
	using namespace SlSimdMath;
	const float c = cosf(angle);
	const float s = sinf(angle);
	SlMatrix4R m;
	SlVec(c, 0.0f, s, 0.0f).Store(m.row[0]);
	SlVec(cYAxis).Store(m.row[1]);
	SlVec(-s, 0.0f, c, 0.0f).Store(m.row[2]);
	SlVec(g_SlVector4_WAxis).Store(m.row[3]);
	MultiMatrix(m.AsMatrix4());
}

void SlSimdMath::SlMatrixStack::RotateZ(float angle)
{
	using namespace SlSimdMath;
	const float c = cosf(angle);
	const float s = sinf(angle);
	SlMatrix4R m;
	SlVec(c, -s, 0.0f, 0.0f).Store(m.row[0]);
	SlVec(s, c, 0.0f, 0.0f).Store(m.row[1]);
	SlVec(cZAxis).Store(m.row[2]);
	SlVec(g_SlVector4_WAxis).Store(m.row[3]);
	MultiMatrix(m.AsMatrix4());
}

void SlSimdMath::SlMatrixStack::OrthoRH(float left, float right, float bottom, float top, float zNear, float zFar)
{
	SlSimdMath::SlMatrix4& m = *g_tlsThreadLocalStorage.m_pMatrixStackTop;
	const float w = 1.0f / (right - left);
	const float h = 1.0f / (top - bottom);
	const __m128 zero = _mm_set_ss(0.0f);
	SlSimdMath::SlVec(_mm_unpacklo_ps(_mm_unpacklo_ps(_mm_set_ss(static_cast<float>(w * 2.0)), zero), _mm_unpacklo_ps(zero, zero))).Store(m.row[0]);
	SlSimdMath::SlVec(_mm_unpacklo_ps(_mm_unpacklo_ps(zero, zero), _mm_unpacklo_ps(_mm_set_ss(static_cast<float>(h * 2.0)), zero))).Store(m.row[1]);
	SlSimdMath::SlVec(_mm_unpacklo_ps(_mm_unpacklo_ps(zero, _mm_set_ss(1.0f / (zNear - zFar))), _mm_unpacklo_ps(zero, zero))).Store(m.row[2]);
	SlSimdMath::SlVec(_mm_unpacklo_ps(_mm_unpacklo_ps(_mm_set_ss(-((left + right) * w)), _mm_set_ss(zNear / (zNear - zFar))), _mm_unpacklo_ps(_mm_set_ss(-(h * (top + bottom))), _mm_set_ss(1.0f)))).Store(m.row[3]);
}

void SlSimdMath::SlMatrixStack::OrthoLH(float left, float right, float bottom, float top, float zNear, float zFar)
{
	SlSimdMath::SlMatrix4& m = *g_tlsThreadLocalStorage.m_pMatrixStackTop;
	const float w = 1.0f / (right - left);
	const float h = 1.0f / (top - bottom);
	const __m128 zero = _mm_set_ss(0.0f);
	SlSimdMath::SlVec(_mm_unpacklo_ps(_mm_unpacklo_ps(_mm_set_ss(static_cast<float>(w * 2.0)), zero), _mm_unpacklo_ps(zero, zero))).Store(m.row[0]);
	SlSimdMath::SlVec(_mm_unpacklo_ps(_mm_unpacklo_ps(zero, zero), _mm_unpacklo_ps(_mm_set_ss(static_cast<float>(h * 2.0)), zero))).Store(m.row[1]);
	SlSimdMath::SlVec(_mm_unpacklo_ps(_mm_unpacklo_ps(zero, _mm_set_ss(1.0f / (zFar - zNear))), _mm_unpacklo_ps(zero, zero))).Store(m.row[2]);
	SlSimdMath::SlVec(_mm_unpacklo_ps(_mm_unpacklo_ps(_mm_set_ss(-((left + right) * w)), _mm_set_ss(zNear / (zNear - zFar))), _mm_unpacklo_ps(_mm_set_ss(-((bottom + top) * h)), _mm_set_ss(1.0f)))).Store(m.row[3]);
}

void SlSimdMath::SlMatrixStack::FrustumRH(float left, float right, float bottom, float top, float zNear, float zFar)
{
	SlSimdMath::SlMatrix4& m = *g_tlsThreadLocalStorage.m_pMatrixStackTop;
	const float w = 1.0f / (right - left);
	const float h = 1.0f / (top - bottom);
	const __m128 zero = _mm_set_ss(0.0f);
	SlSimdMath::SlVec(_mm_unpacklo_ps(_mm_unpacklo_ps(_mm_set_ss(w * (zNear + zNear)), zero), _mm_unpacklo_ps(zero, zero))).Store(m.row[0]);
	SlSimdMath::SlVec(_mm_unpacklo_ps(_mm_unpacklo_ps(zero, zero), _mm_unpacklo_ps(_mm_set_ss(h * (zNear + zNear)), zero))).Store(m.row[1]);
	SlSimdMath::SlVec(_mm_unpacklo_ps(_mm_unpacklo_ps(_mm_set_ss((left + right) * w), _mm_set_ss(zFar / (zNear - zFar))), _mm_unpacklo_ps(_mm_set_ss((top + bottom) * h), _mm_set_ss(-1.0f)))).Store(m.row[2]);
	SlSimdMath::SlVec(_mm_unpacklo_ps(_mm_unpacklo_ps(zero, _mm_set_ss((zNear * zFar) / (zNear - zFar))), _mm_unpacklo_ps(zero, zero))).Store(m.row[3]);
}

void SlSimdMath::SlMatrixStack::FrustumLH(float left, float right, float bottom, float top, float zNear, float zFar)
{
	SlSimdMath::SlMatrix4& m = *g_tlsThreadLocalStorage.m_pMatrixStackTop;
	const float w = 1.0f / (right - left);
	const float h = 1.0f / (top - bottom);
	const __m128 zero = _mm_set_ss(0.0f);
	SlSimdMath::SlVec(_mm_unpacklo_ps(_mm_unpacklo_ps(_mm_set_ss(w * (zNear + zNear)), zero), _mm_unpacklo_ps(zero, zero))).Store(m.row[0]);
	SlSimdMath::SlVec(_mm_unpacklo_ps(_mm_unpacklo_ps(zero, zero), _mm_unpacklo_ps(_mm_set_ss(h * (zNear + zNear)), zero))).Store(m.row[1]);
	SlSimdMath::SlVec(_mm_unpacklo_ps(_mm_unpacklo_ps(_mm_set_ss((left + right) * w), _mm_set_ss(zFar / (zFar - zNear))), _mm_unpacklo_ps(_mm_set_ss((top + bottom) * h), _mm_set_ss(1.0f)))).Store(m.row[2]);
	SlSimdMath::SlVec(_mm_unpacklo_ps(_mm_unpacklo_ps(zero, _mm_set_ss(-((zNear * zFar) / (zFar - zNear)))), _mm_unpacklo_ps(zero, zero))).Store(m.row[3]);
}

void SlSimdMath::SlMatrixStack::PerspectiveMatrixRH(float fovY, float aspect, float zNear, float zFar)
{
	const float halfHeight = zNear * static_cast<float>(tan(static_cast<float>(fovY * 0.5)));
	FrustumRH(-(halfHeight * aspect), halfHeight * aspect, -halfHeight, halfHeight, zNear, zFar);
}

void SlSimdMath::SlMatrixStack::PerspectiveMatrixLH(float fovY, float aspect, float zNear, float zFar)
{
	const float halfHeight = zNear * static_cast<float>(tan(static_cast<float>(fovY * 0.5)));
	FrustumLH(-(halfHeight * aspect), halfHeight * aspect, -halfHeight, halfHeight, zNear, zFar);
}

void SlSimdMath::SlMatrixStack::PerspectiveRH(float fovY, float aspect, float zNear, float zFar, float offsetX, float offsetY)
{
	const float halfHeight = zNear * static_cast<float>(tan(static_cast<float>(fovY * 0.5)));
	const float halfWidth = halfHeight * aspect;
	offsetX *= halfWidth;
	offsetY *= halfHeight;
	FrustumRH(-halfWidth + offsetX, halfWidth + offsetX, -halfHeight + offsetY, halfHeight + offsetY, zNear, zFar);
}

void SlSimdMath::SlMatrixStack::LookAtRH(const SlSimdMath::SlVector4& eye, const SlSimdMath::SlVector4& target, const SlSimdMath::SlVector4& up)
{
	using namespace SlSimdMath;
	SlSimdMath::SlMatrix4& m = *g_tlsThreadLocalStorage.m_pMatrixStackTop;
	// each row is stored, then read back to be normalised in place
	ClearW(SlVec(eye) - target).Store(m.row[2]);
	Normalise3(SlVec(m.row[2])).Store(m.row[2]);
	Cross3(SlVec(up), SlVec(m.row[2])).Store(m.row[0]);
	Normalise3(SlVec(m.row[0])).Store(m.row[0]);
	Cross3(SlVec(m.row[2]), SlVec(m.row[0])).Store(m.row[1]);
	Normalise3(SlVec(m.row[1])).Store(m.row[1]);
	m.row[3] = eye;
	const SlVec r0(m.row[0]);
	const SlVec r1(m.row[1]);
	const SlVec r2(m.row[2]);
	const SlVec c12 = Cross3(r1, r2);
	const SlVec c01 = Cross3(r0, r1);
	const SlVec c20 = Cross3(r2, r0);
	const __m128 d = Dot3Splat(r0, c12).m;
	const __m128 r = _mm_rcp_ps(d);
	const __m128 inverse = _mm_sub_ps(_mm_add_ps(r, r), _mm_mul_ps(_mm_mul_ps(d, r), r));
	const SlMat t = Transpose(SlMat(c12, c20, c01, SlVec(m.row[3])));
	const __m128 t0 = t.r[0].m;
	const __m128 t1 = t.r[1].m;
	const __m128 t2 = t.r[2].m;
	SlVec(_mm_mul_ps(inverse, t0)).Store(m.row[0]);
	SlVec(_mm_mul_ps(inverse, t1)).Store(m.row[1]);
	SlVec(_mm_mul_ps(inverse, t2)).Store(m.row[2]);
	m.row[0].W() = 0.0f;
	m.row[1].W() = 0.0f;
	m.row[2].W() = 0.0f;
	const SlVec position(m.row[3]);
	Xor(SlVec(_mm_mul_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(SplatX(position).m, t0), _mm_mul_ps(SplatY(position).m, t1)), _mm_mul_ps(SplatZ(position).m, t2)), inverse)),
		SignMask())
		.Store(m.row[3]);
	m.row[3].W() = 1.0f;
}

void SlSimdMath::SlMatrixStack::LookAtLH(const SlSimdMath::SlVector4& eye, const SlSimdMath::SlVector4& target, const SlSimdMath::SlVector4& up)
{
	using namespace SlSimdMath;
	SlSimdMath::SlMatrix4& m = *g_tlsThreadLocalStorage.m_pMatrixStackTop;
	// each row is stored, then read back to be normalised in place
	ClearW(SlVec(target) - eye).Store(m.row[2]);
	Normalise3(SlVec(m.row[2])).Store(m.row[2]);
	Cross3(SlVec(up), SlVec(m.row[2])).Store(m.row[0]);
	Normalise3(SlVec(m.row[0])).Store(m.row[0]);
	Cross3(SlVec(m.row[2]), SlVec(m.row[0])).Store(m.row[1]);
	Normalise3(SlVec(m.row[1])).Store(m.row[1]);
	m.row[3] = eye;
	const SlVec r0(m.row[0]);
	const SlVec r1(m.row[1]);
	const SlVec r2(m.row[2]);
	const SlVec c12 = Cross3(r1, r2);
	const SlVec c01 = Cross3(r0, r1);
	const SlVec c20 = Cross3(r2, r0);
	const __m128 d = Dot3Splat(r0, c12).m;
	const __m128 r = _mm_rcp_ps(d);
	const __m128 inverse = _mm_sub_ps(_mm_add_ps(r, r), _mm_mul_ps(_mm_mul_ps(d, r), r));
	const SlMat t = Transpose(SlMat(c12, c20, c01, SlVec(m.row[3])));
	const __m128 t0 = t.r[0].m;
	const __m128 t1 = t.r[1].m;
	const __m128 t2 = t.r[2].m;
	SlVec(_mm_mul_ps(inverse, t0)).Store(m.row[0]);
	SlVec(_mm_mul_ps(inverse, t1)).Store(m.row[1]);
	SlVec(_mm_mul_ps(inverse, t2)).Store(m.row[2]);
	m.row[0].W() = 0.0f;
	m.row[1].W() = 0.0f;
	m.row[2].W() = 0.0f;
	const SlVec position(m.row[3]);
	Xor(SlVec(_mm_mul_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(SplatX(position).m, t0), _mm_mul_ps(SplatY(position).m, t1)), _mm_mul_ps(SplatZ(position).m, t2)), inverse)),
		SignMask())
		.Store(m.row[3]);
	m.row[3].W() = 1.0f;
}

void SlSimdMath::SlMatrixStack::LookAt(const SlSimdMath::SlVector4& eye, const SlSimdMath::SlVector4& target, const SlSimdMath::SlVector4& up)
{
	using namespace SlSimdMath;
	SlSimdMath::SlMatrix4& m = *g_tlsThreadLocalStorage.m_pMatrixStackTop;
	// each row is stored, then read back to be normalised in place
	ClearW(SlVec(target) - eye).Store(m.row[2]);
	Normalise3(SlVec(m.row[2])).Store(m.row[2]);
	Cross3(SlVec(up), SlVec(m.row[2])).Store(m.row[0]);
	Normalise3(SlVec(m.row[0])).Store(m.row[0]);
	Cross3(SlVec(m.row[2]), SlVec(m.row[0])).Store(m.row[1]);
	Normalise3(SlVec(m.row[1])).Store(m.row[1]);
	m.row[3] = eye;
}

// The SIMD lane masks (all ones in one lane; the w one clears w in LookAt).
__m128i g_SlSimd_LaneMasks[4] =
{
	_mm_setr_epi32(-1, 0, 0, 0),
	_mm_setr_epi32(0, -1, 0, 0),
	_mm_setr_epi32(0, 0, -1, 0),
	_mm_setr_epi32(0, 0, 0, -1)
};    // 0x00EBEE90
