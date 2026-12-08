#pragma once
// An axis-aligned box kept as its centre and extent (the half size on each axis): the shapes' world bounds and what the
// sweep and prune takes. Guessed: the member names. The default constructor (a point at the origin, no size) is in
// every owner's constructor before its body sets the bounds: SlCollShape and SlCollisionPhantom.
#include "SlSimd.h"
#include "SlVector4.h"

namespace SlSimdMath { class SlVector4; }

class SlAABB_CE
{
public:
	SlAABB_CE()
	{
		m_centre = g_SlVector4_WAxis;
		m_extent = g_SlVector4_Zero2;
	}

	// SlCollisionSweepAndPrune::AddObject: the box at a centre with the given half sizes (their absolute values:
	// a half size from a rotated or negative span still makes a box). Guessed: the name.
	SlAABB_CE(const SlSimdMath::SlVec& centre, const SlSimdMath::SlVec& extent)
	{
		Set(centre, extent);
	}

	void Set(const SlSimdMath::SlVec& centre, const SlSimdMath::SlVec& extent)
	{
		m_centre = centre;
		m_extent = SlSimdMath::Abs(extent);
	}

	SlSimdMath::SlVector4 m_centre;
	SlSimdMath::SlVector4 m_extent;
};
