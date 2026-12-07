#pragma once
// Hand-written. The SSE quaternion helpers as the code inlines them (Racer::GetStuntMatrix,
// RacerCollisionResponsePlaneHover::UpdateTargetHeight): an axis-angle quaternion (the axis times the sine splatted, the cosine
// in w), the Hamilton product and the rotation rows built from the quaternion's floats (each row SlVec(a, b, c, 0)).
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>

namespace SlSimdMath { class SlVector4; }

namespace SlSimdMath
{
	// the rotation of 2 * halfAngle about the axis: (axis * sin, cos)
	inline SlVec QuaternionAxisAngle(const SlVec& axis, float halfAngle)
	{
		const float c = static_cast<float>(cos(halfAngle));
		const float s = static_cast<float>(sin(halfAngle));
		return SetW(SlVec::Splat(s) * axis, SlVec::Splat(c));
	}

	// p then q, Hamilton order (p * q): xyz = q.w * p + (p.w * q + p x q), w = p.w * q.w - p.q
	inline SlVec QuaternionProduct(const SlVec& p, const SlVec& q)
	{
		const SlVec c = Cross3(p, q);
		const SlVec v = SplatX(SplatW(q)) * p + (SplatX(SplatW(p)) * q + c);
		return SetW(v, p * q - Dot3Splat(p, q));
	}

	// The rotation rows of a unit quaternion held in an aligned local (w 0). Its floats are read through a pointer.
	inline void QuaternionRows(const SlVector4& quat, SlVec& row0, SlVec& row1, SlVec& row2)
	{
		const float* const q = reinterpret_cast<const float*>(&quat);
		const float x = q[0];
		const float y = q[1];
		const float z = q[2];
		const float w = q[3];
		const float x2 = x + x;
		const float y2 = y + y;
		const float z2 = z + z;
		const float xx = x * x2;
		const float xy = x * y2;
		const float xz = x * z2;
		const float yy = y * y2;
		const float yz = y * z2;
		const float zz = z * z2;
		const float wx = w * x2;
		const float wy = w * y2;
		const float wz = w * z2;
		row0 = SlVec(1.0f - (yy + zz), xy + wz, xz - wy, 0.0f);
		row1 = SlVec(xy - wz, 1.0f - (xx + zz), yz + wx, 0.0f);
		row2 = SlVec(xz + wy, yz - wx, 1.0f - (xx + yy), 0.0f);
	}

	// the same rows stored straight into a matrix (its fourth row left alone)
	inline void QuaternionStoreRows(const SlVector4& quat, SlMatrix4& m)
	{
		SlVec row0, row1, row2;
		QuaternionRows(quat, row0, row1, row2);
		row0.Store(m.row[0]);
		row1.Store(m.row[1]);
		row2.Store(m.row[2]);
	}
}
