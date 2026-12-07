#pragma once
// Hand-written. The SSE side of SlSimdMath, as the vector code uses it.
// Vectors are computed in SSE registers, and the vector type is a 16-byte aligned class. In the reconstruction
// SlSimdMath::SlVector4 / SlMatrix4 stay plain float storage (alignment 4) because the class layouts
// embed them at their offsets, and an aligned type would move them. So the computing type is separate:
// SlVec  - one __m128 (a vector class in a register), 16-byte aligned, safe as a local; built from / stored
// to SlVector4 storage with aligned moves, so that storage must be 16-byte aligned, as every vector is
// (objects are allocated 16-byte aligned). Conversion to an SlVector4 value (operator SlVector4) stores unaligned, as a
// plain local need not be.
// SlMat  - four SlVec rows (row 3 the position), loaded from / stored to SlMatrix4 storage.
// The operation sequences:
// Dot3          mulps; shufps 0x55 + addss; shufps 0xAA + addss        (z + (y + x)) in lane 0
// Dot4          mulps; shufps 0x4E + addps; shufps 0xB1 + addps        (sum in every lane)
// InvLength     rsqrtss r; cmpltss mask (l < 1e-20); (0.5 * r) * (3 - (l * r) * r); andnps
// Normalise3/4  InvLength of Dot3/Dot4 splatted (shufps 0) times the vector, w included
// Cross3        a.yzx * b.zxy - a.zxy * b.yzx  (shufps 0xC9 / 0xD2), w = a.w * b.w - a.w * b.w
// Transform     x, y, z, w splatted (shufps 0x00/0x55/0xAA/0xFF) times the rows, added
#include <xmmintrin.h>
#include <emmintrin.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimdFloat.h"

namespace SlSimdMath { class SlMatrix4R; }
namespace SlSimdMath { class SlSimdFloat; }
namespace SlSimdMath { class SlVector4; }

// The executable's shared mask constants (canonical recon names; one name per address across recon/).
extern SlSimdMath::SlMatrix4 g_SlMatrix4_Identity;                      // 0x00BC13B0 (the shared identity)
extern __declspec(align(16)) unsigned int g_SlVector4_SignMask[4];                                     // 0x00BC1B30
extern __m128i g_SlSimd_LaneMasks[4];                                              // 0x00EBEE90  all ones in the x, y, z, w lane

// a 16-byte aligned float[4] for file-level constant tables (the math constants are SlSimdMath::c* below)
namespace SlSimdConst
{
	struct __declspec(align(16)) Vec4
	{
		float f[4];
	};
}

namespace SlSimdMath
{
	// The engine's math header defines its unit vectors as namespace-level static constants (the Wii U build's
	// SlSimdMath::c00 / c01 / c10 / cOne, one copy per object file that uses one) and the code names them where it uses
	// them, SlVec(cOne): read from memory at each use, and only the used ones placed in an object's .rdata (the original
	// has (-1, -1, -1, -1) three times, (0.5, ...) twice; an inline accessor naming them would put all ten in every
	// object; the helpers that name them are in SlMatrix4Helpers.h, included by their users). cOne matched symbol; the
	// other names Guessed.
	// in the original's order (its per-object groups: Zero One X Y Z W, then MinusOne Half Two; cEpsilon's place unknown)
	static const __m128 cZero = { 0.0f, 0.0f, 0.0f, 0.0f };
	static const __m128 cOne = { 1.0f, 1.0f, 1.0f, 1.0f };
	static const __m128 cXAxis = { 1.0f, 0.0f, 0.0f, 0.0f };
	static const __m128 cYAxis = { 0.0f, 1.0f, 0.0f, 0.0f };
	static const __m128 cZAxis = { 0.0f, 0.0f, 1.0f, 0.0f };
	static const __m128 cWAxis = { 0.0f, 0.0f, 0.0f, 1.0f };
	static const __m128 cMinusOne = { -1.0f, -1.0f, -1.0f, -1.0f };
	static const __m128 cHalf = { 0.5f, 0.5f, 0.5f, 0.5f };
	static const __m128 cTwo = { 2.0f, 2.0f, 2.0f, 2.0f };
	static const __m128 cEpsilon = { 0.001f, 0.001f, 0.001f, 0.001f };

	class SlRow4;

	class SlVec
	{
	public:
		__m128 m;

		inline SlVec() {}
		inline SlVec(__m128 v) : m(v) {}
		// load from storage
		inline SlVec(const SlVector4& v) : m(_mm_load_ps(&v.X())) {}
		inline SlVec(const SlSimdFloat& f) : m(f.m_value) {}
		inline SlVec(const SlRow4& r);
		inline explicit SlVec(const float* p) : m(_mm_load_ps(p)) {}
		inline SlVec(float x, float y, float z, float w) : m(_mm_setr_ps(x, y, z, w)) {}

		// a float to all lanes: movss + shufps 0 (xorps first when it is in a register), as the
		// original splats run-time and float-constant scalars; a 16-byte vector constant (one movaps
		// from memory) is SlVec(a, a, a, a) instead
		inline static SlVec Splat(float f) { const __m128 t = _mm_set_ss(f); return _mm_shuffle_ps(t, t, 0x00); }
		inline static SlVec Zero() { return _mm_setzero_ps(); }
		// a float in lane 0, the others 0 (movss).
		inline static SlVec Scalar(float f) { return _mm_set_ss(f); }
		// storage not known to be 16-aligned (vertex streams and the like): movups.
		inline static SlVec LoadUnaligned(const SlVector4& v) { return _mm_loadu_ps(&v.X()); }
		inline static SlVec LoadUnaligned(const float* p) { return _mm_loadu_ps(p); }

		// store to storage
		inline void Store(SlVector4& v) const { _mm_store_ps(&v.X(), m); }
		inline void Store(float* p) const { _mm_store_ps(p, m); }
		inline void Store(SlSimdFloat& f) const { f.m_value = m; }
		inline void StoreUnaligned(SlVector4& v) const { _mm_storeu_ps(&v.X(), m); }
		inline void StoreUnaligned(float* p) const { _mm_storeu_ps(p, m); }
		inline void Store(SlRow4& r) const;
		// the value as an SlVector4 (the original's vector holds an __m128: movaps)
		inline operator SlVector4() const
		{
			SlVector4 v;
			v.m = m;
			return v;
		}

		// the low lane through a float in memory (movss store).
		inline float X() const { float f; _mm_store_ss(&f, m); return f; }
		inline float Y() const { return _mm_cvtss_f32(_mm_shuffle_ps(m, m, 0x55)); }
		inline float Z() const { return _mm_cvtss_f32(_mm_shuffle_ps(m, m, 0xAA)); }
		inline float W() const { return _mm_cvtss_f32(_mm_shuffle_ps(m, m, 0xFF)); }
		inline float Length3() const;

		inline SlVec operator+(const SlVec& o) const { return _mm_add_ps(m, o.m); }
		inline SlVec operator-(const SlVec& o) const { return _mm_sub_ps(m, o.m); }
		inline SlVec operator*(const SlVec& o) const { return _mm_mul_ps(m, o.m); }
		inline SlVec operator/(const SlVec& o) const { return _mm_div_ps(m, o.m); }
		inline SlVec operator*(float f) const { return _mm_mul_ps(Splat(f).m, m); }
		inline SlVec operator-() const { return _mm_sub_ps(_mm_setzero_ps(), m); }
		// with storage operands (the load happens at the operation, as in the original)
		inline SlVec operator+(const SlVector4& o) const { return _mm_add_ps(m, _mm_load_ps(&o.X())); }
		inline SlVec operator-(const SlVector4& o) const { return _mm_sub_ps(m, _mm_load_ps(&o.X())); }
		inline SlVec operator*(const SlVector4& o) const { return _mm_mul_ps(m, _mm_load_ps(&o.X())); }
		inline SlVec operator/(const SlVector4& o) const { return _mm_div_ps(m, _mm_load_ps(&o.X())); }
		inline SlVec& operator+=(const SlVec& o) { m = _mm_add_ps(m, o.m); return *this; }
		inline SlVec& operator-=(const SlVec& o) { m = _mm_sub_ps(m, o.m); return *this; }
		inline SlVec& operator*=(const SlVec& o) { m = _mm_mul_ps(m, o.m); return *this; }
	};

	inline SlVec operator*(float f, const SlVec& v) { return _mm_mul_ps(SlVec::Splat(f).m, v.m); }

	template <int Imm>
	inline SlVec Shuffle(const SlVec& a, const SlVec& b) { return _mm_shuffle_ps(a.m, b.m, Imm); }
	template <int Imm>
	inline SlVec Swizzle(const SlVec& a) { return _mm_shuffle_ps(a.m, a.m, Imm); }

	inline SlVec SplatX(const SlVec& a) { return _mm_shuffle_ps(a.m, a.m, 0x00); }
	inline SlVec SplatY(const SlVec& a) { return _mm_shuffle_ps(a.m, a.m, 0x55); }
	inline SlVec SplatZ(const SlVec& a) { return _mm_shuffle_ps(a.m, a.m, 0xAA); }
	inline SlVec SplatW(const SlVec& a) { return _mm_shuffle_ps(a.m, a.m, 0xFF); }

	inline SlVec Min(const SlVec& a, const SlVec& b) { return _mm_min_ps(a.m, b.m); }
	inline SlVec Max(const SlVec& a, const SlVec& b) { return _mm_max_ps(a.m, b.m); }
	inline SlVec And(const SlVec& a, const SlVec& b) { return _mm_and_ps(a.m, b.m); }
	inline SlVec AndNot(const SlVec& mask, const SlVec& b) { return _mm_andnot_ps(mask.m, b.m); }
	inline SlVec Or(const SlVec& a, const SlVec& b) { return _mm_or_ps(a.m, b.m); }
	inline SlVec Xor(const SlVec& a, const SlVec& b) { return _mm_xor_ps(a.m, b.m); }
	// lane masks and their sign bits (movmskps)
	inline SlVec CmpEq(const SlVec& a, const SlVec& b) { return _mm_cmpeq_ps(a.m, b.m); }
	inline SlVec CmpLt(const SlVec& a, const SlVec& b) { return _mm_cmplt_ps(a.m, b.m); }
	inline SlVec CmpLe(const SlVec& a, const SlVec& b) { return _mm_cmple_ps(a.m, b.m); }
	inline SlVec CmpGt(const SlVec& a, const SlVec& b) { return _mm_cmpgt_ps(a.m, b.m); }
	inline SlVec CmpGe(const SlVec& a, const SlVec& b) { return _mm_cmpge_ps(a.m, b.m); }
	inline int MoveMask(const SlVec& a) { return _mm_movemask_ps(a.m); }
	// mask ? b : a
	inline SlVec Select(const SlVec& a, const SlVec& b, const SlVec& mask)
	{
		return _mm_or_ps(_mm_andnot_ps(mask.m, a.m), _mm_and_ps(mask.m, b.m));
	}

	// the constant vectors, read from memory at each use (they are 16-byte aligned).
	inline SlVec ConstantAt(const void* p) { return *reinterpret_cast<const __m128*>(p); }
	inline SlVec SignMask() { return ConstantAt(g_SlVector4_SignMask); }
	inline SlVec WMask() { return _mm_castsi128_ps(g_SlSimd_LaneMasks[3]); }
	inline SlVec Abs(const SlVec& a) { return _mm_andnot_ps(SignMask().m, a.m); }
	inline SlVec ClearW(const SlVec& a) { return _mm_andnot_ps(WMask().m, a.m); }

	// v with its w taken from w's w lane (unpckhps + shufps 0xC4), e.g. SetW(position, (0, 0, 0, 1))
	inline SlVec SetW(const SlVec& v, const SlVec& w)
	{
		const __m128 t = _mm_unpackhi_ps(v.m, w.m);
		return _mm_shuffle_ps(v.m, t, 0xC4);
	}

	// (y, y, z, w): v with its x replaced by its y (shufps 0xE5)
	inline SlVec CopyYToX(const SlVec& v) { return _mm_shuffle_ps(v.m, v.m, 0xE5); }

	// v with its y taken from y's y lane (unpcklps + shufps 0xEC)
	inline SlVec SetY(const SlVec& v, const SlVec& y)
	{
		const __m128 t = _mm_unpacklo_ps(v.m, y.m);
		return _mm_shuffle_ps(t, v.m, 0xEC);
	}

	// z + (y + x) in lane 0
	inline SlVec Dot3(const SlVec& a, const SlVec& b)
	{
		__m128 p = _mm_mul_ps(a.m, b.m);
		__m128 t = _mm_shuffle_ps(p, p, 0x55);
		t = _mm_add_ss(t, p);
		p = _mm_shuffle_ps(p, p, 0xAA);
		return _mm_add_ss(p, t);
	}
	inline SlVec LengthSq3(const SlVec& a) { return Dot3(a, a); }
	// 1 / a, all lanes: rcpps refined by one Newton step, (r + r) - (a * r) * r
	inline SlVec Recip(const SlVec& a)
	{
		const __m128 r = _mm_rcp_ps(a.m);
		const __m128 e = _mm_mul_ps(_mm_mul_ps(a.m, r), r);
		return _mm_sub_ps(_mm_add_ps(r, r), e);
	}

	// x + y + z of one vector in lane 0 (the horizontal half of Dot3: z + (y + x))
	inline SlVec Sum3(const SlVec& p)
	{
		__m128 t = _mm_shuffle_ps(p.m, p.m, 0x55);
		t = _mm_add_ss(t, p.m);
		const __m128 z = _mm_shuffle_ps(p.m, p.m, 0xAA);
		return _mm_add_ss(z, t);
	}

	// Dot3 splatted to every lane (shufps 0).
	inline SlVec Dot3Splat(const SlVec& a, const SlVec& b)
	{
		const SlVec d = Dot3(a, b);
		return _mm_shuffle_ps(d.m, d.m, 0x00);
	}

	// every lane of a below b (cmpltps + movmskps == 0xF).
	inline bool AllLess(const SlVec& a, const SlVec& b) { return _mm_movemask_ps(_mm_cmplt_ps(a.m, b.m)) == 0xF; }

	// the four-lane sum in every lane
	inline SlVec Dot4(const SlVec& a, const SlVec& b)
	{
		const __m128 p = _mm_mul_ps(a.m, b.m);
		const __m128 t = _mm_add_ps(_mm_shuffle_ps(p, p, 0x4E), p);
		return _mm_add_ps(_mm_shuffle_ps(t, t, 0xB1), t);
	}

	// 1 / sqrt(lane 0) by rsqrtss and one Newton step, 0 when lane 0 < 1e-20 (lane 0 only)
	inline SlVec InvLength(const SlVec& lengthSq)
	{
		const __m128 r = _mm_rsqrt_ss(lengthSq.m);
		const __m128 belowEpsilon = _mm_cmplt_ss(lengthSq.m, _mm_set_ss(1e-20f));
		const __m128 e = _mm_sub_ss(_mm_set_ss(3.0f), _mm_mul_ss(_mm_mul_ss(lengthSq.m, r), r));
		const __m128 s = _mm_mul_ss(_mm_mul_ss(_mm_set_ss(0.5f), r), e);
		return _mm_andnot_ps(belowEpsilon, s);
	}

	// InvLength without the small-length guard, splatted to every lane
	inline SlVec InvLengthUnguardedSplat(const SlVec& lengthSq)
	{
		const __m128 r = _mm_rsqrt_ss(lengthSq.m);
		const __m128 e = _mm_sub_ss(_mm_set_ss(3.0f), _mm_mul_ss(_mm_mul_ss(lengthSq.m, r), r));
		const __m128 s = _mm_mul_ss(_mm_mul_ss(_mm_set_ss(0.5f), r), e);
		return _mm_shuffle_ps(s, s, 0x00);
	}

	inline SlVec Sqrt(const SlVec& a) { return _mm_sqrt_ss(a.m); }

	// the vector times the inverse length of its first three components (w scaled too)
	inline SlVec Normalise3(const SlVec& a)
	{
		const SlVec r = InvLength(Dot3(a, a));
		return _mm_mul_ps(_mm_shuffle_ps(r.m, r.m, 0x00), a.m);
	}

	// the vector times the inverse length of all four components
	inline SlVec Normalise4(const SlVec& a)
	{
		const SlVec r = InvLength(Dot4(a, a));
		return _mm_mul_ps(_mm_shuffle_ps(r.m, r.m, 0x00), a.m);
	}

	// a x b (w: a.w * b.w - a.w * b.w)
	inline SlVec Cross3(const SlVec& a, const SlVec& b)
	{
		const __m128 ayzx = _mm_shuffle_ps(a.m, a.m, 0xC9);
		const __m128 azxy = _mm_shuffle_ps(a.m, a.m, 0xD2);
		const __m128 byzx = _mm_shuffle_ps(b.m, b.m, 0xC9);
		const __m128 bzxy = _mm_shuffle_ps(b.m, b.m, 0xD2);
		return _mm_sub_ps(_mm_mul_ps(ayzx, bzxy), _mm_mul_ps(azxy, byzx));
	}

	// a vector from four splatted scalars (lane 0 of each is used): (x, x, y, y) and (z, z, w, w) shuffled together (shufps 0, 0, 0x88).
	inline SlVec Make4(const SlVec& x, const SlVec& y, const SlVec& z, const SlVec& w)
	{
		return _mm_shuffle_ps(_mm_shuffle_ps(x.m, y.m, 0x00), _mm_shuffle_ps(z.m, w.m, 0x00), 0x88);
	}

	// a + (b - a) * t
	inline SlVec Lerp(const SlVec& a, const SlVec& b, float t)
	{
		return _mm_add_ps(_mm_mul_ps(_mm_sub_ps(b.m, a.m), SlVec::Splat(t).m), a.m);
	}

	// a vector's lanes as an SlSimdFloat (lane 0 the value).
	inline SlSimdFloat& AsSimdFloat(SlVector4& v) { return *reinterpret_cast<SlSimdFloat*>(&v); }

	// An SlSimdFloat argument built in place: (f, 0, 0, 0) in an aligned temporary; SlSimdFloat itself stays a plain aggregate for the reconstructed code that initialises one by braces.
	inline const SlSimdFloat& SimdFloatArg(const SlVector4& temp) { return *reinterpret_cast<const SlSimdFloat*>(&temp); }
	inline SlVector4 SimdFloat(float f) { return SlVec(_mm_load_ss(&f)); }

	// A local matrix on the stack: 16-byte aligned, four named rows rather than an array.
	// Layout-compatible with SlMatrix4 (use AsMatrix4() to pass it on).
	class __declspec(align(16)) SlMatrix4A
	{
	public:
		SlVector4 r0, r1, r2, r3;

		inline SlMatrix4& AsMatrix4() { return *reinterpret_cast<SlMatrix4*>(this); }
		inline const SlMatrix4& AsMatrix4() const { return *reinterpret_cast<const SlMatrix4*>(this); }
		inline float* Floats() { return &r0.X(); }
	};

	// A row of SlMatrix4R: 16-byte aligned with its own copy constructor.
	class __declspec(align(16)) SlRow4
	{
	public:
		float x, y, z, w;

		inline SlRow4() {}
		inline SlRow4(const SlRow4& o) { _mm_store_ps(&x, _mm_load_ps(&o.x)); }
	};

	inline SlVec::SlVec(const SlRow4& r) : m(_mm_load_ps(&r.x)) {}
	inline void SlVec::Store(SlRow4& r) const { _mm_store_ps(&r.x, m); }

	// A local matrix of the original's own aligned type: an array of rows.
	class __declspec(align(16)) SlMatrix4R
	{
	public:
		SlRow4 row[4];

		inline SlMatrix4R() {}
		// four aligned row moves, not a loop over the rows (0x0041E180)
		inline SlMatrix4R(const SlMatrix4R& o)
		{
			_mm_store_ps(&row[0].x, _mm_load_ps(&o.row[0].x));
			_mm_store_ps(&row[1].x, _mm_load_ps(&o.row[1].x));
			_mm_store_ps(&row[2].x, _mm_load_ps(&o.row[2].x));
			_mm_store_ps(&row[3].x, _mm_load_ps(&o.row[3].x));
		}
		inline static const SlMatrix4R& At(const void* p) { return *static_cast<const SlMatrix4R*>(p); }
		inline SlMatrix4& AsMatrix4() { return *reinterpret_cast<SlMatrix4*>(this); }
		inline const SlMatrix4& AsMatrix4() const { return *reinterpret_cast<const SlMatrix4*>(this); }
	};

	class SlMat
	{
	public:
		SlVec r[4];

		inline SlMat() {}
		inline SlMat(const SlMatrix4& m)
		{
			r[0] = SlVec(m.row[0]);
			r[1] = SlVec(m.row[1]);
			r[2] = SlVec(m.row[2]);
			r[3] = SlVec(m.row[3]);
		}
		inline explicit SlMat(const float* p)
		{
			r[0] = SlVec(p);
			r[1] = SlVec(p + 4);
			r[2] = SlVec(p + 8);
			r[3] = SlVec(p + 12);
		}
		inline SlMat(const SlVec& a, const SlVec& b, const SlVec& c, const SlVec& d)
		{
			r[0] = a;
			r[1] = b;
			r[2] = c;
			r[3] = d;
		}

		// the identity read from the executable's constant rows, as most locals start (defined in SlMatrix4Helpers.h)
		static SlMat IdentityRows();
		inline static SlMat Identity()
		{
			return SlMat(SlVec(1.0f, 0.0f, 0.0f, 0.0f), SlVec(0.0f, 1.0f, 0.0f, 0.0f), SlVec(0.0f, 0.0f, 1.0f, 0.0f), SlVec(0.0f, 0.0f, 0.0f, 1.0f));
		}

		inline void Store(SlMatrix4A& m) const
		{
			r[0].Store(&m.r0.X());
			r[1].Store(&m.r1.X());
			r[2].Store(&m.r2.X());
			r[3].Store(&m.r3.X());
		}
		inline void Store(SlMatrix4& m) const
		{
			r[0].Store(m.row[0]);
			r[1].Store(m.row[1]);
			r[2].Store(m.row[2]);
			r[3].Store(m.row[3]);
		}
		inline void Store(SlMatrix4R& m) const
		{
			r[0].Store(m.row[0]);
			r[1].Store(m.row[1]);
			r[2].Store(m.row[2]);
			r[3].Store(m.row[3]);
		}
		inline void Store(float* p) const
		{
			r[0].Store(p);
			r[1].Store(p + 4);
			r[2].Store(p + 8);
			r[3].Store(p + 12);
		}
	};

	// v (x, y, z, w) through the rows: x * r0 + y * r1 + z * r2 + w * r3
	inline SlVec Transform(const SlVec& v, const SlMat& m)
	{
		const __m128 x = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0x00), m.r[0].m);
		const __m128 y = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0x55), m.r[1].m);
		const __m128 z = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0xAA), m.r[2].m);
		const __m128 w = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0xFF), m.r[3].m);
		return _mm_add_ps(_mm_add_ps(z, x), _mm_add_ps(y, w));   // (z + x) + (y + w), the PC order
	}

	// v (x, y, z) through the first three rows (a direction)
	inline SlVec TransformNormal(const SlVec& v, const SlMat& m)
	{
		const __m128 x = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0x00), m.r[0].m);
		const __m128 y = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0x55), m.r[1].m);
		const __m128 z = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0xAA), m.r[2].m);
		return _mm_add_ps(_mm_add_ps(x, y), z);
	}

	inline void CopyMatrix(SlMatrix4A& to, const SlMatrix4& from)
	{
		_mm_store_ps(&to.r0.X(), _mm_load_ps(&from.row[0].X()));
		_mm_store_ps(&to.r1.X(), _mm_load_ps(&from.row[1].X()));
		_mm_store_ps(&to.r2.X(), _mm_load_ps(&from.row[2].X()));
		_mm_store_ps(&to.r3.X(), _mm_load_ps(&from.row[3].X()));
	}

	inline void CopyMatrix(SlMatrix4A& to, const SlMatrix4A& from)
	{
		_mm_store_ps(&to.r0.X(), _mm_load_ps(&from.r0.X()));
		_mm_store_ps(&to.r1.X(), _mm_load_ps(&from.r1.X()));
		_mm_store_ps(&to.r2.X(), _mm_load_ps(&from.r2.X()));
		_mm_store_ps(&to.r3.X(), _mm_load_ps(&from.r3.X()));
	}

	// two locals started from the shared identity: its four rows loaded, then stored to each
	inline void SetSharedIdentity(SlMatrix4& a, SlMatrix4& b)
	{
		const __m128 r0 = SlSimdMath::SlVec(g_SlMatrix4_Identity.row[0]).m;
		const __m128 r1 = SlSimdMath::SlVec(g_SlMatrix4_Identity.row[1]).m;
		const __m128 r2 = SlSimdMath::SlVec(g_SlMatrix4_Identity.row[2]).m;
		const __m128 r3 = SlSimdMath::SlVec(g_SlMatrix4_Identity.row[3]).m;
		_mm_store_ps(&a.row[0].X(), r0); _mm_store_ps(&a.row[1].X(), r1); _mm_store_ps(&a.row[2].X(), r2); _mm_store_ps(&a.row[3].X(), r3);
		_mm_store_ps(&b.row[0].X(), r0); _mm_store_ps(&b.row[1].X(), r1); _mm_store_ps(&b.row[2].X(), r2); _mm_store_ps(&b.row[3].X(), r3);
	}

	inline SlVec TransformNormal(const SlVec& v, const SlMatrix4A& m)
	{
		const __m128 x = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0x00), _mm_load_ps(&m.r0.X()));
		const __m128 y = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0x55), _mm_load_ps(&m.r1.X()));
		const __m128 z = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0xAA), _mm_load_ps(&m.r2.X()));
		return _mm_add_ps(_mm_add_ps(x, y), z);
	}

	// the same with the rows read from storage (mulps with memory operands)
	inline SlVec TransformNormal(const SlVec& v, const SlMatrix4& m)
	{
		const __m128 x = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0x00), _mm_load_ps(&m.row[0].X()));
		const __m128 y = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0x55), _mm_load_ps(&m.row[1].X()));
		const __m128 z = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0xAA), _mm_load_ps(&m.row[2].X()));
		return _mm_add_ps(_mm_add_ps(x, y), z);
	}
	inline SlVec Transform(const SlVec& v, const SlMatrix4& m)
	{
		const __m128 x = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0x00), _mm_load_ps(&m.row[0].X()));
		const __m128 y = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0x55), _mm_load_ps(&m.row[1].X()));
		const __m128 z = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0xAA), _mm_load_ps(&m.row[2].X()));
		const __m128 w = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0xFF), _mm_load_ps(&m.row[3].X()));
		return _mm_add_ps(_mm_add_ps(z, x), _mm_add_ps(y, w));   // (z + x) + (y + w), the PC order
	}

	// a matrix copied row by row (one load/store pair per row)
	inline void CopyMatrix(SlMatrix4& to, const SlMatrix4& from)
	{
		to.row[0] = from.row[0];
		to.row[1] = from.row[1];
		to.row[2] = from.row[2];
		to.row[3] = from.row[3];
	}

	// v as a point (w ignored): x * r0 + y * r1 + (z * r2 + r3)
	inline SlVec TransformPoint(const SlVec& v, const SlMat& m)
	{
		const __m128 y = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0x55), m.r[1].m);
		const __m128 x = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0x00), m.r[0].m);
		const __m128 z = _mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0xAA), m.r[2].m), m.r[3].m);
		return _mm_add_ps(_mm_add_ps(y, x), z);
	}

	// v taken into the frame of a stored matrix's rotation: the four rows transposed in registers,
	// (y * t1 + x * t0) + z * t2, v's w kept (no SlMat temporaries, so no /GS cookie)
	inline SlVec InverseRotate(const SlVec& v, const SlMatrix4& m)
	{
		__m128 t0 = _mm_load_ps(&m.row[0].X());
		__m128 t1 = _mm_load_ps(&m.row[1].X());
		__m128 t2 = _mm_load_ps(&m.row[2].X());
		__m128 t3 = _mm_load_ps(&m.row[3].X());
		_MM_TRANSPOSE4_PS(t0, t1, t2, t3);
		const __m128 y = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0x55), t1);
		const __m128 x = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0x00), t0);
		const __m128 z = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0xAA), t2);
		return SetW(SlVec(_mm_add_ps(_mm_add_ps(y, x), z)), v);
	}

	// p taken into the frame of a stored matrix (the inverse of a rigid transform): the rotation rows
	// transposed in registers, d = p - row3, (x * t0 + y * t1) + z * t2, p's w kept
	inline SlVec InverseTransformPoint(const SlVector4& point, const SlMatrix4& m)
	{
		__m128 t0 = _mm_load_ps(&m.row[0].X());
		__m128 t1 = _mm_load_ps(&m.row[1].X());
		__m128 t2 = _mm_load_ps(&m.row[2].X());
		const __m128 origin = _mm_load_ps(&m.row[3].X());
		__m128 t3 = origin;
		_MM_TRANSPOSE4_PS(t0, t1, t2, t3);
		const SlVec p(point);
		const __m128 d = _mm_sub_ps(p.m, origin);
		const __m128 x = _mm_mul_ps(_mm_shuffle_ps(d, d, 0x00), t0);
		const __m128 y = _mm_mul_ps(_mm_shuffle_ps(d, d, 0x55), t1);
		const __m128 z = _mm_mul_ps(_mm_shuffle_ps(d, d, 0xAA), t2);
		return SetW(SlVec(_mm_add_ps(_mm_add_ps(x, y), z)), p);
	}

	// InverseTransformPoint for a point already in a register
	inline SlVec InverseTransformPoint(const SlVec& p, const SlMatrix4& m)
	{
		__m128 t0 = _mm_load_ps(&m.row[0].X());
		__m128 t1 = _mm_load_ps(&m.row[1].X());
		__m128 t2 = _mm_load_ps(&m.row[2].X());
		const __m128 origin = _mm_load_ps(&m.row[3].X());
		__m128 t3 = origin;
		_MM_TRANSPOSE4_PS(t0, t1, t2, t3);
		const __m128 d = _mm_sub_ps(p.m, origin);
		const __m128 x = _mm_mul_ps(_mm_shuffle_ps(d, d, 0x00), t0);
		const __m128 y = _mm_mul_ps(_mm_shuffle_ps(d, d, 0x55), t1);
		const __m128 z = _mm_mul_ps(_mm_shuffle_ps(d, d, 0xAA), t2);
		return SetW(SlVec(_mm_add_ps(_mm_add_ps(x, y), z)), p);
	}

	// TransformPoint with the rows read from storage (memory operands)
	inline SlVec TransformPoint(const SlVec& v, const SlMatrix4& m)
	{
		const __m128 y = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0x55), _mm_load_ps(&m.row[1].X()));
		const __m128 x = _mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0x00), _mm_load_ps(&m.row[0].X()));
		const __m128 z = _mm_add_ps(_mm_mul_ps(_mm_shuffle_ps(v.m, v.m, 0xAA), _mm_load_ps(&m.row[2].X())), _mm_load_ps(&m.row[3].X()));
		return _mm_add_ps(_mm_add_ps(y, x), z);
	}

	// a * b, row by row
	inline SlMat Multiply(const SlMat& a, const SlMat& b)
	{
		return SlMat(Transform(a.r[0], b), Transform(a.r[1], b), Transform(a.r[2], b), Transform(a.r[3], b));
	}

	// Transform with v read from storage once per lane (the original reloads the row for each splat)
	inline SlVec TransformStored(const SlVector4& v, const SlMat& m)
	{
		const __m128 x = _mm_mul_ps(_mm_shuffle_ps(_mm_load_ps(&v.X()), _mm_load_ps(&v.X()), 0x00), m.r[0].m);
		const __m128 y = _mm_mul_ps(_mm_shuffle_ps(_mm_load_ps(&v.X()), _mm_load_ps(&v.X()), 0x55), m.r[1].m);
		const __m128 z = _mm_mul_ps(_mm_shuffle_ps(_mm_load_ps(&v.X()), _mm_load_ps(&v.X()), 0xAA), m.r[2].m);
		const __m128 w = _mm_mul_ps(_mm_shuffle_ps(_mm_load_ps(&v.X()), _mm_load_ps(&v.X()), 0xFF), m.r[3].m);
		return _mm_add_ps(_mm_add_ps(z, x), _mm_add_ps(y, w));
	}

	// a (in storage) * b
	inline SlMat Multiply(const SlMatrix4& a, const SlMat& b)
	{
		return SlMat(TransformStored(a.row[0], b), TransformStored(a.row[1], b), TransformStored(a.row[2], b), TransformStored(a.row[3], b));
	}

	// a * b with both in storage (a's rows read as each is transformed)
	inline SlMat MultiplyStored(const SlMatrix4& a, const SlMatrix4& b)
	{
		return SlMat(Transform(SlVec(a.row[0]), b), Transform(SlVec(a.row[1]), b), Transform(SlVec(a.row[2]), b), Transform(SlVec(a.row[3]), b));
	}

	// a * b (b in storage: its rows are memory operands)
	inline SlMat Multiply(const SlMat& a, const SlMatrix4& b)
	{
		return SlMat(Transform(a.r[0], b), Transform(a.r[1], b), Transform(a.r[2], b), Transform(a.r[3], b));
	}

	// A matrix value with named rows: unlike SlMat (an array).
	class SlMatN
	{
	public:
		SlVec r0, r1, r2, r3;

		inline SlMatN(const SlVec& a, const SlVec& b, const SlVec& c, const SlVec& d) : r0(a), r1(b), r2(c), r3(d) {}
		inline void Store(float* p) const
		{
			r0.Store(p);
			r1.Store(p + 4);
			r2.Store(p + 8);
			r3.Store(p + 12);
		}
		inline void Store(SlMatrix4& m) const
		{
			r0.Store(m.row[0]);
			r1.Store(m.row[1]);
			r2.Store(m.row[2]);
			r3.Store(m.row[3]);
		}
		inline void Store(SlMatrix4R& m) const
		{
			r0.Store(m.row[0]);
			r1.Store(m.row[1]);
			r2.Store(m.row[2]);
			r3.Store(m.row[3]);
		}
		inline void Store(SlMatrix4A& m) const
		{
			r0.Store(m.r0);
			r1.Store(m.r1);
			r2.Store(m.r2);
			r3.Store(m.r3);
		}
	};

	// a * b (b in storage) as an SlMatN
	inline SlMatN MultiplyN(const SlMatN& a, const SlMatrix4& b)
	{
		return SlMatN(Transform(a.r0, b), Transform(a.r1, b), Transform(a.r2, b), Transform(a.r3, b));
	}

	// v through a matrix in registers: (z * r2 + x * r0) + (w * r3 + y * r1)
	inline SlVec TransformN(const SlVec& v, const SlMatN& m)
	{
		return (SplatZ(v) * m.r2 + SplatX(v) * m.r0) + (SplatW(v) * m.r3 + SplatY(v) * m.r1);
	}

	// a (in storage) * b (in registers) as an SlMatN
	inline SlMatN MultiplyN(const SlMatrix4& a, const SlMatN& b)
	{
		return SlMatN(TransformN(SlVec(a.row[0]), b), TransformN(SlVec(a.row[1]), b), TransformN(SlVec(a.row[2]), b), TransformN(SlVec(a.row[3]), b));
	}

	inline SlMat Transpose(const SlMat& a)
	{
		__m128 r0 = a.r[0].m, r1 = a.r[1].m, r2 = a.r[2].m, r3 = a.r[3].m;
		_MM_TRANSPOSE4_PS(r0, r1, r2, r3);
		return SlMat(r0, r1, r2, r3);
	}

	// the inverse of a rotation-and-translation held in registers: the 3x3 part through its
	// cofactors (crosses of the rows) over the determinant (rcpps and one Newton step), transposed;
	// the rows' w lanes cleared and the translation brought back along the new columns
	inline void InverseAffine(SlMatrix4& out, const SlMat& m)
	{
		const SlVec c12 = Cross3(m.r[1], m.r[2]);
		const SlVec c20 = Cross3(m.r[2], m.r[0]);
		const SlVec c01 = Cross3(m.r[0], m.r[1]);
		const SlVec inverse = Recip(Dot3Splat(c12, m.r[0]));
		const SlMat t = Transpose(SlMat(c12, c20, c01, m.r[3]));
		(inverse * t.r[0]).Store(out.row[0]);
		(t.r[1] * inverse).Store(out.row[1]);
		(t.r[2] * inverse).Store(out.row[2]);
		out.row[0].W() = 0.0f;
		out.row[1].W() = 0.0f;
		out.row[2].W() = 0.0f;
		const SlVec& eye = m.r[3];
		Xor((SplatX(eye) * t.r[0] + SplatY(eye) * t.r[1] + SplatZ(eye) * t.r[2]) * inverse, SignMask()).Store(out.row[3]);
		out.row[3].W() = 1.0f;
	}

	// v taken into the frame of m's rotation (its transpose times v), keeping v's w
	inline SlVec InverseRotate(const SlVec& v, const SlMat& m)
	{
		return SetW(TransformNormal(v, Transpose(m)), v);
	}
	// The second row of the rotation of a unit quaternion r (x, y, z, w).
	inline SlVec RotatedUp(const float* r)
	{
		const float x2 = r[0] + r[0];
		const float y2 = r[1] + r[1];
		const float z2 = r[2] + r[2];
		return SlVec(y2 * r[0] - r[3] * z2, 1.0f - (z2 * r[2] + x2 * r[0]), r[3] * x2 + z2 * r[1], 0.0f);
	}

	// The rotation of a unit quaternion r (x, y, z, w) as three rows, each built as SlVec(a, b, c, 0) from scalars, as
	// QuaternionToMatrix3's arithmetic does.
	inline void QuaternionToRows(const float* r, SlVector4& row0, SlVector4& row1, SlVector4& row2)
	{
		const float x2 = r[0] + r[0];
		const float y2 = r[1] + r[1];
		const float z2 = r[2] + r[2];
		const float xx = x2 * r[0];
		const float yy = r[1] * y2;
		const float wx = r[3] * x2;
		const float wy = r[3] * y2;
		const float wz = r[3] * z2;
		row0 = SlVec(1.0f - (yy + z2 * r[2]), y2 * r[0] + wz, z2 * r[0] - wy, 0.0f);
		row1 = SlVec(y2 * r[0] - wz, 1.0f - (xx + z2 * r[2]), z2 * r[1] + wx, 0.0f);
		row2 = SlVec(wy + z2 * r[0], z2 * r[1] - wx, 1.0f - (yy + xx), 0.0f);
	}
}
