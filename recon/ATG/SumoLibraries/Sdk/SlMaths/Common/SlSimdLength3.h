#pragma once

#include "SlSimd.h"

// File name guessed.

namespace SlSimdMath
{
	// the length of x, y, z; 0 when all three are within epsilon of zero
	inline float SlVec::Length3() const
	{
		if ((MoveMask(CmpLe(AndNot(SignMask(), *this - SlVec(cZero)), SlVec(cEpsilon))) & 7) == 7)
		{
			return 0.0f;
		}
		return Sqrt(Dot3(*this, *this)).X();
	}
}
