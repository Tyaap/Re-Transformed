// SlCollShapePlane.cpp: split from SlCarRollingRoad.cpp (the Wii U object SlCollShapePlane holds these functions).
#include "SlPhysics/Common/Car/CarAerodynamics.h"
#include "SlPhysics/Common/Car/CarDriveLine.h"
#include "SlPhysics/Common/Car/SlCarSetup.h"
#include "SlPhysics/Common/Car/CarEngine.h"
#include "SlPhysics/Common/Car/CarGearbox.h"
#include "CarPhysics.h"
#include "CarWeightTransfer.h"
#include "SlPhysics/Common/Car/SlCarWheel.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <malloc.h>
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

void SlCollShapePlane::UpdateAABB(const SlSimdMath::SlMatrix4&)
{
	// a plane has no bounds: a box at the origin with a tenth of the largest float as its half size
	using namespace SlSimdMath;
	m_aabb.Set(SlVec(g_SlVector4_Zero), SlVec(_mm_set_ps(0.0f, 3.4028235e37f, 3.4028235e37f, 3.4028235e37f)));
}

// a plane normal's two perpendicular directions (unit p, and q = n x p scaled by the
// normal's length in the plane they are built in)
void SlCollShapePlane::GetPlaneTangents(const SlSimdMath::SlVector4& n, SlSimdMath::SlVector4& p, SlSimdMath::SlVector4& q)
{
	if (fabsf(n.Z()) > 0.70710677f)
	{
		// p in the y-z plane
		const float a = n.Y() * n.Y() + n.Z() * n.Z();
		const float k = 1.0f / sqrtf(a);
		SlSimdMath::SlVec(0.0f, -n.Z() * k, n.Y() * k, 0.0f).Store(p);
		SlSimdMath::SlVec(a * k, -n.X() * p.Z(), n.X() * p.Y(), 0.0f).Store(q);
	}
	else
	{
		// p in the x-y plane
		const float a = n.X() * n.X() + n.Y() * n.Y();
		const float k = 1.0f / sqrtf(a);
		SlSimdMath::SlVec(-n.Y() * k, n.X() * k, 0.0f, 0.0f).Store(p);
		SlSimdMath::SlVec(-n.Z() * p.Y(), n.Z() * p.X(), a * k, 0.0f).Store(q);
	}
}

// the two triangles of a square of the plane around the bounds' centre (its corners as far from
// the centre as the bounds' corners) that meet the bounds
void SlCollShapePlane::ProcessTriangles(const SlAABB_CE& bounds, SlTriangleCallBack& callback, unsigned short)
{
	using namespace SlSimdMath;
	const SlVec centre(bounds.m_centre);
	const SlVec min = centre - SlVec(bounds.m_extent);
	const SlVec max = centre + SlVec(bounds.m_extent);
	const SlVec halfSize = SlVec::Splat(0.5f) * (max - min);
	const SlVec radius = _mm_move_ss(_mm_setzero_ps(), Sqrt(Dot3(halfSize, halfSize)).m);
	SlVector4 triangle[3];
	SlCollTriangleData data;
	data.m_pVertices = &triangle[0];
	data.m_material[0] = 0;
	data.m_material[3] = 0;
	const SlVec local(m_plane);
	const SlVec normal = SplatY(local) * SlVec(m_worldTransform.row[1]) + SplatX(local) * SlVec(m_worldTransform.row[0]) +
		SplatZ(local) * SlVec(m_worldTransform.row[2]);
	SlVector4 plane;
	plane = SetW(normal, SplatX(Dot3(SlVec(m_worldTransform.row[3]), normal)));
	SlVector4 along;
	SlVector4 across;
	GetPlaneTangents(plane, along, across);
	const SlVec splatRadius = SplatX(radius);
	const SlVec side = splatRadius * SlVec(across);
	const SlVec distance = Dot3(centre, SlVec(plane)) - SlVec::Splat(plane.W());
	const SlVec projected = centre - SplatX(distance) * SlVec(plane);
	const SlVec ahead = projected + splatRadius * SlVec(along);
	const SlVec behind = projected - splatRadius * SlVec(along);
	triangle[0] = ahead + side;
	triangle[1] = behind - side;
	triangle[2] = ahead - side;
	if ((_mm_movemask_ps(CmpLt(Max(Max(SlVec(triangle[0]), SlVec(triangle[1])), SlVec(triangle[2])), min).m) & 7) == 0 &&
		(_mm_movemask_ps(CmpLt(max, Min(Min(SlVec(triangle[0]), SlVec(triangle[1])), SlVec(triangle[2]))).m) & 7) == 0)
	{
		callback.ProcessTriangle(data);
	}
	triangle[0] = behind - side;
	triangle[1] = ahead + side;
	triangle[2] = behind + side;
	if ((_mm_movemask_ps(CmpLt(Max(Max(SlVec(triangle[0]), SlVec(triangle[1])), SlVec(triangle[2])), min).m) & 7) == 0 &&
		(_mm_movemask_ps(CmpLt(max, Min(Min(SlVec(triangle[0]), SlVec(triangle[1])), SlVec(triangle[2]))).m) & 7) == 0)
	{
		callback.ProcessTriangle(data);
	}
}

int SlCollShapePlane::TestLineIntersection(const SlSimdMath::SlVector4& start, const SlSimdMath::SlVector4& end, SlSimdMath::SlVector4& point, float& fraction) const
{
	using namespace SlSimdMath;
	const SlVec local(m_plane);
	const SlVec normal = SplatY(local) * SlVec(m_worldTransform.row[1]) + SplatX(local) * SlVec(m_worldTransform.row[0]) +
		SplatZ(local) * SlVec(m_worldTransform.row[2]);
	const SlVec plane = SetW(normal, SplatX(Dot3(SlVec(m_worldTransform.row[3]), normal)));
	const SlVec from(start);
	const SlVec line = SlVec(end) - from;
	const SlVec toPlane = Dot3(SlVec(m_worldTransform.row[3]) - from, plane);
	const SlVec rate = Dot3(plane, line);
	int crosses = 0;
	const SlVec zero = SimdFloat(0.0f);
	if (rate.X() != zero.X())
	{
		const SlVec t = toPlane / rate;
		if (t.X() >= zero.X() && t.X() <= SlVec(SimdFloat(1.0f)).X())
		{
			(SplatX(t) * line + from).Store(point);
			crosses = 1;
		}
		fraction = t.X();
	}
	return crosses;
}
