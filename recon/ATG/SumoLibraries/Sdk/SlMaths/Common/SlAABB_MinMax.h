#pragma once
// An axis-aligned box as its minimum and maximum corners. The default constructor makes it empty
// (minimum +1e7, maximum -1e7) so that the first point taken in sets both.
#include "SlSimd.h"
#include "SlVector4.h"
#include <xmmintrin.h>
#include "SlMaths/Common/SlMathsConstants.h"

namespace SlSimdMath { class SlVector4; }

struct SlAABB_MinMax
{
	SlAABB_MinMax()
	{
		SlSimdMath::SlVec(SL_F32_AABB_MAX, SL_F32_AABB_MAX, SL_F32_AABB_MAX, SL_F32_AABB_MAX).Store(m_min);
		SlSimdMath::SlVec(-SL_F32_AABB_MAX, -SL_F32_AABB_MAX, -SL_F32_AABB_MAX, -SL_F32_AABB_MAX).Store(m_max);
	}

	// a box from its two corners
	SlAABB_MinMax(const SlSimdMath::SlVec& minimum, const SlSimdMath::SlVec& maximum)
	{
		minimum.Store(m_min);
		maximum.Store(m_max);
	}

	// copied as two vectors
	SlAABB_MinMax& operator=(const SlAABB_MinMax& other)
	{
		m_min = other.m_min;
		m_max = other.m_max;
		return *this;
	}

	SlSimdMath::SlVector4 m_min; // +0x00
	SlSimdMath::SlVector4 m_max; // +0x10
};
