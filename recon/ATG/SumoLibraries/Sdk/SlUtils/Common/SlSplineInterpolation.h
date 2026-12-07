#pragma once
// The curve maths of the spline nodes: arc lengths of a cubic Hermite segment found by Gauss-Legendre
// integration of its speed, and the parameter at a given distance along it.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

namespace SlSimdMath { class SlVector4; }

namespace SlSplineInterpolation
{
	// Abscissas and weights for the orders 2 to 7, one run per order.
	class GaussLegendreIntegrator
	{
	public:
		static float sm_fAxes[27];
		static float sm_fWeights[27];
	};

	SlSimdMath::SlVector4 HermiteInterp4(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);
	void CalculateTangents4(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&);
	SlSimdMath::SlVector4 KBInterp4(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);
	SlSimdMath::SlVector4 CatmullRomInterp4(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);
	SlSimdMath::SlVector4 HermiteDerivativeInterp4(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);
	// The speed along a segment, the integrated function.
	struct HermiteSpeed
	{
		const SlSimdMath::SlVector4& p0;
		const SlSimdMath::SlVector4& p1;
		const SlSimdMath::SlVector4& t0;
		const SlSimdMath::SlVector4& t1;
	};

	float IntegrateHermiteSpeed(float, float, HermiteSpeed, unsigned int);
	float HermiteArcLength(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, float, float);
	float HermiteFindArcParameter(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, float, float);
}
