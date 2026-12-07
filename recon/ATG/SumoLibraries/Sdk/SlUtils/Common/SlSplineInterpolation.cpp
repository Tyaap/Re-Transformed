#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlSplineInterpolation.h"
#include <math.h>

// the Hermite basis as one polynomial per lane (from, fromTangent, to, toTangent): cubic, square,
// linear and constant coefficients
namespace
{
	const __declspec(align(16)) float kHermiteSquare[4] = { -3.0f, -2.0f, 3.0f, -1.0f };     // 0x009F4590
	const __declspec(align(16)) float kHermiteCube[4] = { 2.0f, 1.0f, -2.0f, 1.0f };         // 0x009F45A0
	const __declspec(align(16)) float kHermiteLinear[4] = { 0.0f, 1.0f, 0.0f, 0.0f };        // 0x009F45B0
	const __declspec(align(16)) float kHermiteConstant[4] = { 1.0f, 0.0f, 0.0f, 0.0f };      // 0x009F45C0

	// The derivatives of the Hermite basis, as squared, linear and constant coefficients.
	static const __m128 kBasisSquared = { 6.0f, 3.0f, -6.0f, 3.0f };
	static const __m128 kBasisLinear = { -6.0f, -4.0f, 6.0f, -2.0f };
	static const __m128 kBasisConstant = { 0.0f, 1.0f, 0.0f, 0.0f };
}

// SlSplineInterpolation: the speed along a Hermite segment and what follows from it.
float SlSplineInterpolation::GaussLegendreIntegrator::sm_fAxes[27] =
{
	-0.57735026f, 0.57735026f,
	-0.7745967f, 0.7745967f, 0.0f,
	-0.8611363f, 0.8611363f, -0.33998105f, 0.33998105f,
	-0.90617985f, 0.90617985f, -0.5384693f, 0.5384693f, 0.0f,
	-0.9324695f, 0.9324695f, -0.6612094f, 0.6612094f, -0.2386192f, 0.2386192f,
	-0.9491079f, 0.9491079f, -0.7415312f, 0.7415312f, -0.40584517f, 0.40584517f, 0.0f,
};

float SlSplineInterpolation::GaussLegendreIntegrator::sm_fWeights[27] =
{
	1.0f, 1.0f,
	0.5555556f, 0.5555556f, 0.8888889f,
	0.34785485f, 0.34785485f, 0.65214515f, 0.65214515f,
	0.23692688f, 0.23692688f, 0.47862867f, 0.47862867f, 0.5688889f,
	0.17132449f, 0.17132449f, 0.36076158f, 0.36076158f, 0.46791393f, 0.46791393f,
	0.12948497f, 0.12948497f, 0.2797054f, 0.2797054f, 0.38183004f, 0.38183004f, 0.41795918f,
};

SlSimdMath::SlVector4 SlSplineInterpolation::HermiteInterp4(const SlSimdMath::SlVector4& from, const SlSimdMath::SlVector4& to,
	const SlSimdMath::SlVector4& fromTangent, const SlSimdMath::SlVector4& toTangent, const SlSimdMath::SlVector4& fraction)
{
	using namespace SlSimdMath;
	const SlVec f(fraction);
	const SlVec s = SplatX(f);
	const SlVec s2 = SplatX(f * f);
	const SlVec h = ConstantAt(kHermiteCube) * s2 * s + ConstantAt(kHermiteSquare) * s2 + ConstantAt(kHermiteLinear) * s
		+ ConstantAt(kHermiteConstant);
	return SplatX(h) * SlVec(from) + SplatY(h) * SlVec(fromTangent) + SplatZ(h) * SlVec(to) + SplatW(h) * SlVec(toTangent);
}

SlSimdMath::SlVector4 SlSplineInterpolation::KBInterp4(const SlSimdMath::SlVector4& p0, const SlSimdMath::SlVector4& p1,
	const SlSimdMath::SlVector4& p2, const SlSimdMath::SlVector4& p3, const SlSimdMath::SlVector4& fraction,
	const SlSimdMath::SlVector4& tension, const SlSimdMath::SlVector4& bias, const SlSimdMath::SlVector4& continuity)
{
	SlSimdMath::SlVector4 outgoing;
	SlSimdMath::SlVector4 incoming;
	CalculateTangents4(p0, p1, p2, p3, tension, bias, continuity, outgoing, incoming);
	return HermiteInterp4(p1, p2, outgoing, incoming, fraction);
}

SlSimdMath::SlVector4 SlSplineInterpolation::HermiteDerivativeInterp4(const SlSimdMath::SlVector4& p0, const SlSimdMath::SlVector4& p1, const SlSimdMath::SlVector4& t0,
	const SlSimdMath::SlVector4& t1, const SlSimdMath::SlVector4& position)
{
	using namespace SlSimdMath;
	const SlVec s = SplatX(SlVec(position));
	const SlVec basis = SlVec(kBasisSquared) * s * s + SlVec(kBasisLinear) * s + SlVec(kBasisConstant);
	return SplatX(basis) * SlVec(p0) + SplatX(SplatY(basis)) * SlVec(t0) + SplatX(SplatZ(basis)) * SlVec(p1) + SplatX(SplatW(basis)) * SlVec(t1);
}

void SlSplineInterpolation::CalculateTangents4(const SlSimdMath::SlVector4& p0, const SlSimdMath::SlVector4& p1, const SlSimdMath::SlVector4& p2,
	const SlSimdMath::SlVector4& p3, const SlSimdMath::SlVector4& tension, const SlSimdMath::SlVector4& bias,
	const SlSimdMath::SlVector4& continuity, SlSimdMath::SlVector4& outgoing, SlSimdMath::SlVector4& incoming)
{
	using namespace SlSimdMath;
	const SlVec one(g_SlVector4_One);
	const SlVec oneMinusTension = one - SplatX(SlVec(tension));
	const SlVec c = SplatX(SlVec(continuity));
	const SlVec oneMinusContinuity = one - c;
	const SlVec onePlusContinuity = c + one;
	const SlVec b = SplatX(SlVec(bias));
	const SlVec onePlusBias = b + one;
	const SlVec oneMinusBias = one - b;
	const SlVec into = SlVec(p1) - SlVec(p0);
	const SlVec across = SlVec(p2) - SlVec(p1);
	const SlVec beyond = SlVec(p3) - SlVec(p2);
	const SlVec rising = onePlusContinuity * oneMinusTension;
	const SlVec falling = oneMinusContinuity * oneMinusTension;
	// each tangent is built up in place
	SlVec out = rising * onePlusBias;
	out.Store(outgoing);
	out = out * SlVec(cHalf) * into;
	out.Store(outgoing);
	(falling * oneMinusBias * SlVec(cHalf) * across + out).Store(outgoing);
	SlVec in = rising * oneMinusBias;
	in.Store(incoming);
	in = in * SlVec(cHalf) * across;
	in.Store(incoming);
	(falling * onePlusBias * SlVec(cHalf) * beyond + in).Store(incoming);
}

SlSimdMath::SlVector4 SlSplineInterpolation::CatmullRomInterp4(const SlSimdMath::SlVector4& p0, const SlSimdMath::SlVector4& p1,
	const SlSimdMath::SlVector4& p2, const SlSimdMath::SlVector4& p3, const SlSimdMath::SlVector4& fraction)
{
	const SlSimdMath::SlVector4 tension = SlSimdMath::SimdFloat(0.0f);
	const SlSimdMath::SlVector4 bias = SlSimdMath::SimdFloat(0.0f);
	const SlSimdMath::SlVector4 continuity = SlSimdMath::SimdFloat(0.0f);
	return KBInterp4(p0, p1, p2, p3, fraction, tension, bias, continuity);
}

float SlSplineInterpolation::IntegrateHermiteSpeed(float from, float to, HermiteSpeed speed, unsigned int order)
{
	using namespace SlSimdMath;
	const unsigned int run = order == 2 ? 0 : (order - 1) * order / 2 - 1;
	const float* axis = &GaussLegendreIntegrator::sm_fAxes[run];
	const float* weight = &GaussLegendreIntegrator::sm_fWeights[run];
	const float halfRange = (from == -to) ? 1.0f : (to - from) * 0.5f;
	const float middle = (from + to) * 0.5f;
	float total = 0.0f;
	if (order != 0)
	{
		const SlVec start(speed.p0);
		const SlVec end(speed.p1);
		const SlVec startTangent(speed.t0);
		const SlVec endTangent(speed.t1);
		do
		{
			const float position = *axis * halfRange + middle;
			const SlVec s = SlVec::Splat(position);
			const SlVec basis = SlVec(kBasisSquared) * s * s + SlVec(kBasisLinear) * s + SlVec(kBasisConstant);
			const SlVec velocity = SplatX(basis) * start + SplatX(SplatY(basis)) * startTangent + SplatX(SplatZ(basis)) * end + SplatX(SplatW(basis)) * endTangent;
			total = *weight * Sqrt(LengthSq3(velocity)).X() + total;
			++axis;
			++weight;
			--order;
		} while (order != 0);
	}
	return halfRange * total;
}

float SlSplineInterpolation::HermiteArcLength(const SlSimdMath::SlVector4& p0, const SlSimdMath::SlVector4& p1, const SlSimdMath::SlVector4& t0,
	const SlSimdMath::SlVector4& t1, float from, float to)
{
	float length;
	if (from == to)
	{
		length = 0.0f;
	}
	else
	{
		const HermiteSpeed speed = { p0, p1, t0, t1 };
		length = IntegrateHermiteSpeed(from, to, speed, 5);
	}
	return length;
}

// Newton's method: the parameter past "from" at which the arc from there reaches the distance, or
// 0 when ten steps do not settle.
float SlSplineInterpolation::HermiteFindArcParameter(const SlSimdMath::SlVector4& p0, const SlSimdMath::SlVector4& p1, const SlSimdMath::SlVector4& t0,
	const SlSimdMath::SlVector4& t1, float distance, float from)
{
	using namespace SlSimdMath;
	float position = (from + 1.0f) * 0.5f;
	const double lowest = from + 0.0001f;
	const double highest = 1.0 - 0.0001f;
	const SlVec start(p0);
	const SlVec end(p1);
	const SlVec startTangent(t0);
	const SlVec endTangent(t1);
	for (unsigned int step = 0; step < 10; ++step)
	{
		const float length = HermiteArcLength(p0, p1, t0, t1, from, position);
		const SlVec s = SlVec::Splat(position);
		const SlVec basis = SlVec(kBasisSquared) * s * s + SlVec(kBasisLinear) * s + SlVec(kBasisConstant);
		const SlVec velocity = SplatX(basis) * start + SplatX(SplatY(basis)) * startTangent + SplatX(SplatZ(basis)) * end + SplatX(SplatW(basis)) * endTangent;
		const float next = position - (length - distance) / Sqrt(LengthSq3(velocity)).X();
		const float change = fabs(next - position);
		if (next < lowest)
		{
			position = static_cast<float>(lowest);
		}
		else if (next > highest)
		{
			position = static_cast<float>(highest);
		}
		else
		{
			position = next;
		}
		if (change < 0.0001f)
		{
			return position;
		}
	}
	return 0.0f;
}
