#pragma once
// Hand-written. SlSimdMath's quaternion (x, y, z, w): an aligned SSE value like SlVector4, so the quaternion helpers that take an
// SlVector4 (QuaternionRows) take one directly. Assumed: that it shares SlVector4's layout.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>

namespace SlSimdMath { class SlQuaternion; }
namespace SlSimdMath { class SlVector4; }

namespace SlSimdMath
{
	class __declspec(align(16)) SlQuaternion : public SlVector4
	{
	public:
		inline SlQuaternion() {}
		inline SlQuaternion& operator=(const SlVec& value) { m = value.m; return *this; }
		// a quaternion kept as four plain floats (an unaligned member, such as the network methods'
		// received orientation): the same x, y, z, w seen as a quaternion
		inline static SlQuaternion& At(SlVector4& value) { return *static_cast<SlQuaternion*>(static_cast<void*>(&value)); }
		inline static const SlQuaternion& At(const SlVector4& value) { return *static_cast<const SlQuaternion*>(static_cast<const void*>(&value)); }
	};

	// the rotation of a matrix's three rows as a quaternion (x87 on the rows' floats), packed. Guessed: the
	// name and that it is one shared inline (SlCarInAir writes the same steps out)
	inline SlVec QuaternionFromRows(const SlSimdMath::SlMatrix4& m)
	{
		const float m00 = m.row[0].X(), m01 = m.row[0].Y(), m02 = m.row[0].Z();
		const float m10 = m.row[1].X(), m11 = m.row[1].Y(), m12 = m.row[1].Z();
		const float m20 = m.row[2].X(), m21 = m.row[2].Y(), m22 = m.row[2].Z();
		float x, y, z, w;
		const float trace = m22 + m00 + m11;
		if (trace > 0.0f)
		{
			const float s = sqrtf(trace + 1.0f);
			const float f = 0.5f / s;
			x = f * (m12 - m21);
			y = (m20 - m02) * f;
			z = (m01 - m10) * f;
			w = 0.5f * s;
		}
		else if (m00 > m11 && m00 > m22)
		{
			const float s = sqrtf(m00 + 1.0f - m11 - m22);
			const float f = 0.5f / s;
			x = s * 0.5f;
			y = f * (m10 + m01);
			z = (m20 + m02) * f;
			w = (m12 - m21) * f;
		}
		else if (m11 > m22)
		{
			const float s = sqrtf(m11 + 1.0f - m00 - m22);
			const float f = 0.5f / s;
			x = f * (m10 + m01);
			y = s * 0.5f;
			z = (m21 + m12) * f;
			w = (m20 - m02) * f;
		}
		else
		{
			const float s = sqrtf(m22 + 1.0f - m00 - m11);
			const float f = 0.5f / s;
			x = f * (m20 + m02);
			y = (m21 + m12) * f;
			z = s * 0.5f;
			w = (m01 - m10) * f;
		}
		return SlVec(x, y, z, w);
	}
}
