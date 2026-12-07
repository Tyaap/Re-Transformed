#include "SlCullSphere.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>

using namespace SlSimdMath;

// whether the inner sphere lies fully inside the outer one
int SlCullSphere::Contains(const SlCullSphere& inner, const SlCullSphere& outer)
{
	const SlVec a(inner.m_sphere);
	const SlVec b(outer.m_sphere);
	const SlVec difference = a - b;
	const SlVec innerRadius = SplatW(a);
	const SlVec outerRadius = SplatW(b);
	if (!(outerRadius.X() >= innerRadius.X()))
	{
		return 0;
	}
	const SlVec slack = outerRadius - innerRadius;
	return LengthSq3(difference).X() <= (slack * slack).X();
}

// the sphere around a box kept as its centre and half extents: the centre, the radius the length
// of the extents
void SlCullSphere::Set(const SlAABB_CE& box)
{
	SetW(SlVec(box.m_centre), SplatX(Sqrt(LengthSq3(SlVec(box.m_extent))))).Store(m_sphere);
}

// the sphere through the corners of a box kept as its minimum and maximum
void SlCullSphere::Set(const SlAABB_MinMax& box)
{
	const SlVec half(0.5f, 0.5f, 0.5f, 0.5f);
	const SlVec minimum(box.m_min);
	const SlVec maximum(box.m_max);
	const SlVec centre = (minimum + maximum) * half;
	const SlVec extent = (maximum - minimum) * half;
	SetW(centre, SplatX(Sqrt(LengthSq3(extent)))).Store(m_sphere);
}

// this sphere = the smallest sphere around it and other; an empty sphere has radius 0
void SlCullSphere::Merge(const SlCullSphere& other)
{
	const SlVec self(m_sphere);
	const SlVec radius = SplatW(self);
	if (radius.X() == SlVec(_mm_set_ss(0.0f)).X())
	{
		m_sphere = other.m_sphere;
		return;
	}
	if (Contains(*this, other) != 0)
	{
		m_sphere = other.m_sphere;
		return;
	}
	if (Contains(other, *this) != 0)
	{
		return;
	}
	const SlVec centre(other.m_sphere);
	const SlVec direction = centre - self;
	const SlVec distance = Sqrt(LengthSq3(direction));
	const SlVec reach = SplatW(centre) + distance;
	if (reach.X() > radius.X())
	{
		const SlVec merged = (radius + reach) * SlVec(_mm_set_ss(0.5f));
		const SlVec shift = (reach - merged) / distance;
		SetW(SplatX(shift) * direction + self, SplatX(merged)).Store(m_sphere);
	}
}
