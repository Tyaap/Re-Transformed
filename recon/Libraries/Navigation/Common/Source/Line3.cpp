// Line3's static helpers of the line from a start to an end point: the point at a parameter clamped to
// the line (0 at the start, 1 at the end; GetPointOnLine), and the parameter of the
// point of the (unbounded) line nearest to a position.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Line3.h"

SlSimdMath::SlVector4 Line3::GetPointOnLineLimited(const SlSimdMath::SlVector4& start, const SlSimdMath::SlVector4& end, float t)
{
	using namespace SlSimdMath;
	if (t < 0.0f)
	{
		t = 0.0f;
	}
	else if (t > 1.0f)
	{
		t = 1.0f;
	}
	SlVector4 point;
	point = SlVec::Splat(1.0f - t) * SlVec(start) + SlVec::Splat(t) * SlVec(end);
	return point;
}

float Line3::GetClosestPointOnLine(const SlSimdMath::SlVector4& start, const SlSimdMath::SlVector4& end, const SlSimdMath::SlVector4& position)
{
	using namespace SlSimdMath;
	const SlVec along = SlVec(end) - SlVec(start);
	return Dot3(SlVec(position) - SlVec(start), along).X() / Dot3(along, along).X();
}
