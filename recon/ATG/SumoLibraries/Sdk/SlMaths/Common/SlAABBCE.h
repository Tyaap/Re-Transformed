#pragma once
// An axis-aligned box kept as its centre and extent (the half size on each axis): the shapes' world bounds and what the
// sweep and prune takes. Guessed: the member names. The default constructor (a point at the origin, no size) is in
// every owner's constructor before its body sets the bounds (SlCollShape, SlCollisionPhantom, SlCollisionRayGroup, SlLight)
// and in every local box (SeInstanceParticleSystemNode::SetAABB, TargetingSystem::CalcCenterTLBR). It stores the unit
// constants, each object file's own copies (RacerCompressedPosition::ms_absoluteBox's initializer 0x0097FDC0 reads
// 0x00A19E20 / 0x00A19E30, SlLight's 0x009CCE40 / 0x009CCE50).
#include "SlSimd.h"
#include "SlVector4.h"

namespace SlSimdMath { class SlVector4; }

class SlAABB_CE
{
public:
	SlAABB_CE()
	{
		SlSimdMath::SlVec(SlSimdMath::cWAxis).Store(m_centre);
		SlSimdMath::SlVec(SlSimdMath::cZero).Store(m_extent);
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
