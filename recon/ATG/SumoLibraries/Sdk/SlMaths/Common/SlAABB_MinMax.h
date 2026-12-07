#pragma once
// Hand-written: the original's SlAABB_MinMax (constructor, 0x20 bytes):
// an axis-aligned box as its minimum and maximum corners, made empty (minimum +1e7, maximum -1e7)
// so that the first point taken in sets both. Not verified against the running game.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <xmmintrin.h>

namespace SlSimdMath { class SlVector4; }

struct SlAABB_MinMax
{
	SlAABB_MinMax()
	{
		SlSimdMath::SlVec(_mm_setr_ps(10000000.0f, 10000000.0f, 10000000.0f, 10000000.0f)).Store(m_min);
		SlSimdMath::SlVec(_mm_setr_ps(-10000000.0f, -10000000.0f, -10000000.0f, -10000000.0f)).Store(m_max);
	}

	// a box from its two corners
	SlAABB_MinMax(const SlSimdMath::SlVec& minimum, const SlSimdMath::SlVec& maximum)
	{
		minimum.Store(m_min);
		maximum.Store(m_max);
	}

	// copied as two vectors (SetupForProcess 0x004C1AB0: movaps min, then max)
	SlAABB_MinMax& operator=(const SlAABB_MinMax& other)
	{
		m_min = other.m_min;
		m_max = other.m_max;
		return *this;
	}

	SlSimdMath::SlVector4 m_min;          // +0x00
	SlSimdMath::SlVector4 m_max;          // +0x10
};
