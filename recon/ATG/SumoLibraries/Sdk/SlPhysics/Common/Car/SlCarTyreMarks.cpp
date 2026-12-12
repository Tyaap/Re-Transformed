// A car's tyre marks: an array of strips (one per wheel: the newest segment and
// whether the strip is being drawn) and their count. Segments come from the shared pool
// (g_TyreMarkPool): taken from its free list, returned to its returned list (which
// CarTyreMarksPool::Decay hands back). A strip's segments link from the newest to the oldest
// through m_pNext; the oldest fades (OnDecay) and returns to the pool once gone. The fade speeds
// up as the pool empties.
#include "CarTyreMarks.h"
#include "CarTyreMarksPool.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlMaths/Common/SlSimd.h"
#include "CarTyreMarkStrip.h"

namespace
{
	using SlSimdMath::SlVec;
	using SlSimdMath::SlVector4;
}

CarTyreMarks::CarTyreMarks()
{
	m_pStrips = 0;
	m_count = 0;
}

// the strips back to the pool and the strip array freed
CarTyreMarks::~CarTyreMarks()
{
	Reset();
	Strip* const strips = m_pStrips;
	m_count = 0;
	delete[] strips;
}

// allocates the strip array once; later calls do nothing
void CarTyreMarks::Create(unsigned int count)
{
	if (m_pStrips != 0)
	{
		return;
	}
	m_pStrips = new Strip[count];
	for (unsigned int i = 0; i < count; ++i)
	{
		m_pStrips[i].first = 0;
	}
	m_count = count;
	Reset();
}

void CarTyreMarks::Reset()
{
	for (unsigned int i = 0; i < m_count; ++i)
	{
		if (m_pStrips[i].first != 0)
		{
			m_pStrips[i].first->OnClearTip();  // not in the original
		}
		g_TyreMarkPool.Return(m_pStrips[i].first);
		m_pStrips[i].first = 0;
		m_pStrips[i].drawing = 0;
	}
}

// one strip's oldest segment decays at the pool's rate (between its full and empty rates by how much of the pool is
// free) times dt; one that has gone leaves the strip and returns to the pool
void CarTyreMarks::DecayWheel(int wheel, float dt, float free)
{
	float rate = (1.0f - free) * g_TyreMarkPool.m_fadeRateFull + free * g_TyreMarkPool.m_fadeRateEmpty;
	if (0.0f > rate)
	{
		rate = 0.0f;
	}
	CarTyreMarkSegment* const first = m_pStrips[wheel].first;
	if (first == 0)
	{
		return;
	}
	CarTyreMarkSegment* oldest = first;
	CarTyreMarkSegment* previous = 0;
	while (oldest != 0 && oldest->m_pNext != 0)
	{
		previous = oldest;
		oldest = oldest->m_pNext;
	}
	if (oldest == first || oldest->OnDecay(rate * dt) == 0)
	{
		return;
	}
	if (previous != 0)
	{
		previous->m_pNext = 0;
	}
	if (m_pStrips[wheel].first == oldest)
	{
		m_pStrips[wheel].first = 0;
	}
	g_TyreMarkPool.Return(oldest);
}

// before the wheels add their points: each strip decays by how much of the pool is free
void CarTyreMarks::PreUpdate(float dt)
{
	for (unsigned int i = 0; i < m_count; ++i)
	{
		if (g_TyreMarkPool.m_numSegments == 0)
		{
			return;
		}
		DecayWheel(i, dt, static_cast<float>(g_TyreMarkPool.m_numFree) / static_cast<float>(g_TyreMarkPool.m_numSegments));
	}
}

// every strip starts a new run (the next point opens a new segment)
void CarTyreMarks::BreakStrip()
{
	for (unsigned int i = 0; i < m_count; ++i)
	{
		if (m_pStrips[i].first != 0)
		{
			m_pStrips[i].first->OnClearTip();  // not in the original
		}
		m_pStrips[i].drawing = 0;
	}
}

void CarTyreMarks::UpdateWheelTip(int wheel, float intensity, unsigned int surface, float width, const SlSimdMath::SlVector4& position,
	const SlSimdMath::SlVector4& across, const SlSimdMath::SlVector4& normal)
{
	const Strip& strip = m_pStrips[wheel];
	CarTyreMarkSegment* const segment = strip.first;
	if (segment == 0)
	{
		return;
	}
	if (g_TyreMarkPool.m_numSegments == 0 || !(intensity > 0.0f) || strip.drawing == 0 || segment->m_surface != surface ||
		segment->m_numPoints == 0 || segment->m_numPoints >= segment->m_maxPoints)
	{
		segment->OnClearTip();
		return;
	}
	const float half = static_cast<float>(width * 0.5);
	const SlVec centre(position);
	const SlVec offset = SlVec::Splat(half) * SlVec(across);
	const SlVector4 inner = centre + offset;
	const SlVector4 outer = centre - offset;
	segment->OnSetTip(inner, normal, outer, surface, intensity);
}

// A wheel's mark this frame: with no intensity its strip breaks. Otherwise the point's two edges
// (half the width either side along `across`) go to the strip's newest segment. A strip not being
// drawn reuses a newest segment of fewer than two points or takes a fresh one; a drawn strip takes
// a fresh segment (continuing from the old one) when the newest is full, or when the surface
// changed under a segment of two points or more (a shorter one restarts in place). A segment
// counts the points it accepts and keeps the surface.
void CarTyreMarks::UpdateWheel(int wheel, float intensity, unsigned int surface, float width, const SlSimdMath::SlVector4& position,
	const SlSimdMath::SlVector4& across, const SlSimdMath::SlVector4& normal)
{
	if (m_pStrips[wheel].first != 0)
	{
		m_pStrips[wheel].first->OnClearTip();  // not in the original: the accepted point replaces a step's tip
	}
	if (g_TyreMarkPool.m_numSegments != 0)
	{
		if (intensity > 0.0f)
		{
			const float half = static_cast<float>(width * 0.5);
			const SlVec centre(position);
			const SlVec offset = SlVec::Splat(half) * SlVec(across);
			const SlVector4 inner = centre + offset;
			const SlVector4 outer = centre - offset;
			Strip& strip = m_pStrips[wheel];
			if (strip.drawing == 0)
			{
				CarTyreMarkSegment* const newest = strip.first;
				if (newest != 0 && newest->m_numPoints < 2)
				{
					newest->m_numPoints = 0;
				}
				else
				{
					CarTyreMarkSegment* const segment = g_TyreMarkPool.GetNew(newest, 0);
					if (segment == 0)
					{
						return;
					}
					strip.first = segment;
				}
			}
			else
			{
				bool surfaceChanged = false;
				CarTyreMarkSegment* const current = strip.first;
				if (current != 0 && current->m_surface != surface)
				{
					if (current->m_numPoints < 2)
					{
						current->m_numPoints = 0;
					}
					else
					{
						surfaceChanged = true;
					}
				}
				CarTyreMarkSegment* const newest = strip.first;
				if (newest == 0 || newest->m_numPoints >= newest->m_maxPoints || surfaceChanged)
				{
					CarTyreMarkSegment* const segment = g_TyreMarkPool.GetNew(newest, 1);
					if (segment == 0)
					{
						return;
					}
					strip.first = segment;
				}
			}
			if (strip.first == 0)
			{
				return;
			}
			strip.drawing = 1;
			CarTyreMarkSegment* const segment = strip.first;
			if (segment->OnAddWidth(inner, normal, outer, surface, intensity))
			{
				++segment->m_numPoints;
			}
			segment->m_surface = surface;
		}
		else
		{
			m_pStrips[wheel].drawing = 0;
		}
	}
}
