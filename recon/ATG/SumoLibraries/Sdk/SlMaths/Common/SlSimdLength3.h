#pragma once

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

// SlVec::Length3 apart from the other helpers: it names cZero and cEpsilon, and the original holds cEpsilon in only the
// 2 objects that use Length3 (SlCarDamage, NavObject). File name Guessed.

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
