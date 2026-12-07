// The semi-empirical friction: the curve's forces, scaled down when the slip ratio and slip angle,
// each normalised by the setup's peak (the ratio through its share of the remaining grip, the
// angle through its tangent), combine past one.
#include "CarTyreFriction.h"
#include "SlPhysics/Common/Car/SlCarSetup.h"

#include <math.h>
#include "SlMaths/Common/SlMathsConstants.h"

namespace
{
	const double kMaxSlipAngle = 1.5607964f;   // a right angle less 0.01 (as a float)
}

CarTyreFrictionSemiEmperical::~CarTyreFrictionSemiEmperical()
{
}

void CarTyreFrictionSemiEmperical::Calculate(const CarTyreModelInputParams& params)
{
	params.m_pCurve->Update(params.m_slipRatio, params.m_slipAngle, params.m_camber, params.m_load);
	m_forwardForce = params.m_pCurve->m_forwardForce;
	const float sideForce = params.m_pCurve->m_sideForce;
	m_sideForce = sideForce;
	const float peakSlipRatio = (m_pSetup->m_mFSemiEmpericalPeakSlipRatio < 0.0f ? 0.0f : (m_pSetup->m_mFSemiEmpericalPeakSlipRatio > 0.99f ? 0.99f : m_pSetup->m_mFSemiEmpericalPeakSlipRatio));
	// clamped in double: the product is never stored as a float
	const double peakSlipAngleRad = m_pSetup->m_mFSemiEmpericalPeakSlipAngleDegs * static_cast<double>(kDegreesToRadians);
	const float peakSlipAngle = static_cast<float>(0.0 > peakSlipAngleRad ? 0.0
		: (kMaxSlipAngle < peakSlipAngleRad ? kMaxSlipAngle : peakSlipAngleRad));
	const float tanPeakSlipAngle = tanf(peakSlipAngle);
	const float slipRatio = ((fabsf(params.m_slipRatio)) < 0.0f ? 0.0f : ((fabsf(params.m_slipRatio)) > 0.99f ? 0.99f : (fabsf(params.m_slipRatio))));
	const float share = peakSlipRatio * (1.0f - slipRatio);
	float normalisedRatio = 0.0f;
	if (share != 0.0f)
	{
		const float ratio = (1.0f - peakSlipRatio) * slipRatio / share;
		normalisedRatio = (ratio < 0.0f ? 0.0f : (ratio > 1.0f ? 1.0f : ratio));
	}
	// the slip angle is limited to the (clamped) peak slip angle, not to kMaxSlipAngle
	const float slipAngle = ((fabsf(params.m_slipAngle)) < 0.0f ? 0.0f : ((fabsf(params.m_slipAngle)) > peakSlipAngle ? peakSlipAngle : (fabsf(params.m_slipAngle))));
	float normalisedAngle = 0.0f;
	if (tanPeakSlipAngle != 0.0f)
	{
		const float angle = fabsf(tanf(slipAngle) / tanPeakSlipAngle);
		normalisedAngle = (angle < 0.0f ? 0.0f : (angle > 1.0f ? 1.0f : angle));
	}
	const float combined = sqrtf(normalisedRatio * normalisedRatio + normalisedAngle * normalisedAngle);
	if (!(combined > 1.0f))
	{
		return;
	}
	m_sideForce = normalisedAngle / combined * sideForce;
	m_forwardForce = normalisedRatio / combined * m_forwardForce;
}

void CarTyreFrictionSemiEmperical::UpdateSetup()
{
}
