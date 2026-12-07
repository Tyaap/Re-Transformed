// The Catmull-Rom spline point at t between p1 and p2: the weights of the four points are
// a(t - 1), 1 - b, a + b and -at, with a = t(1 - t) / 2 and b = t^2 + 3at.
#include "Libraries/Navigation/Common/Source/SplineCatmullRom.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

void SplineCatmullRom(SlSimdMath::SlVector4* out, const SlSimdMath::SlVector4& p0, const SlSimdMath::SlVector4& p1,
	const SlSimdMath::SlVector4& p2, const SlSimdMath::SlVector4& p3, float t)
{
	using namespace SlSimdMath;
	const float a = static_cast<float>((1.0f - t) * (t * 0.5));
	const float at = a * t;
	const float tt = t * t;
	const float b = static_cast<float>(tt + 3.0 * at);
	(SlVec::Splat(at - a) * SlVec(p0) + SlVec::Splat(1.0f - b) * SlVec(p1) + SlVec::Splat(a + b) * SlVec(p2) + SlVec::Splat(-at) * SlVec(p3)).Store(*out);
}
