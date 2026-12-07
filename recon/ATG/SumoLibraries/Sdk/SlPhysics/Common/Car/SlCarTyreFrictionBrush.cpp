// The brush model: the slip (the slip ratio's size, as a negative ratio) and the slip angle, and
// the slips of the contact patch's sliding (scaled by the ground's to the tread's speed), are
// normalised against the curve's peaks. Below the peak the curve's forces at the slips are faded
// by a cubic blend of the normalised slip; the forces at the sliding slips are scaled and shared
// between the two directions by the angle of the combined force. Both, signed like the slip ratio
// and the slip angle, add up.
#include "CarTyreFriction.h"

#include <math.h>

namespace
{
	const float kMaxPeakSlipRatio = 0.99f;
}

CarTyreFrictionBrush::~CarTyreFrictionBrush()
{
}

void CarTyreFrictionBrush::UpdateSetup()
{
	m_peakSlipRatio = 0.0f;
	m_peakSlipAngle = 0.0f;
	m_tanPeakSlipAngle = 0.0f;
}

// the slip ratio over its share of the peak's and the slip angle's tangent over the peak's (both
// scaled by the remaining grip, none where that is zero), combined
float CarTyreFrictionBrush::CalculateNormalisedSlip(float slipRatio, float slipAngle)
{
	float normalisedRatio = 0.0f;
	const float share = m_peakSlipRatio * (1.0f - slipRatio);
	if (share != 0.0f)
	{
		normalisedRatio = (1.0f - m_peakSlipRatio) * slipRatio / share;
	}
	float normalisedAngle = 0.0f;
	const float tanPeakSlipAngle = (1.0f - slipRatio) * m_tanPeakSlipAngle;
	if (tanPeakSlipAngle != 0.0f)
	{
		normalisedAngle = tanf(slipAngle) / tanPeakSlipAngle;
	}
	const float ratioSquared = normalisedRatio * normalisedRatio;
	const float angleSquared = normalisedAngle * normalisedAngle;
	return sqrtf(ratioSquared + angleSquared);
}

void CarTyreFrictionBrush::Calculate(const CarTyreModelInputParams& params)
{
	m_params = params;
	if (params.m_load == 0.0f)
	{
		m_forwardForce = 0.0f;
		m_sideForce = 0.0f;
		return;
	}
	const float slip = -fabsf(params.m_slipRatio);
	const float slipAngle = params.m_slipAngle;
	CarTyreCurveBase* const curve = params.m_pCurve;
	m_peakSlipRatio = curve->m_peakSlipRatio;
	m_peakSlipAngle = curve->m_peakSlipAngle;
	m_tanPeakSlipAngle = tanf(m_peakSlipAngle);
	if (static_cast<double>(m_peakSlipRatio) > kMaxPeakSlipRatio)
	{
		m_peakSlipRatio = kMaxPeakSlipRatio;
	}
	const float tanAngle = tanf(slipAngle);
	const float sinAngle = sinf(slipAngle);
	const float cosAngle = cosf(slipAngle);
	const float tanAngleSquared = tanAngle * tanAngle;

	// the fade of the forces at the slips below the peak
	const float normalised = CalculateNormalisedSlip(slip, slipAngle);
	float ratioFade = 0.0f;
	float angleFade = 0.0f;
	const float effectiveAngle = atanf(tanAngle / (1.0f - slip));
	if (normalised < 1.0f)
	{
		const float normalisedRatio = CalculateNormalisedSlip(slip, 0.0f);
		const float normalisedAngle = CalculateNormalisedSlip(0.0f, effectiveAngle);
		const float below = 1.0f - normalised;
		const float belowSquared = below * below;
		const float fade = belowSquared * 3.0f;
		ratioFade = fade / (normalisedRatio * normalisedRatio - normalisedRatio * 3.0f + 3.0f);
		angleFade = fade / (normalisedAngle * normalisedAngle - normalisedAngle * 3.0f + 3.0f);
	}

	// the slips of the contact patch's sliding
	float forwardSpeed = params.m_forwardSpeed;
	float wheelSpeed = params.m_wheelSpeed;
	if (forwardSpeed == 0.0f)
	{
		forwardSpeed = 1e-05f;
	}
	if (wheelSpeed <= 1e-05f)
	{
		wheelSpeed = 1e-05f;
	}
	const float slipAlong = cosAngle * slip;
	const float slide = sqrtf(slipAlong * slipAlong + sinAngle * sinAngle) * (forwardSpeed / wheelSpeed);
	const float slideRatio = slide * (slip < 0.0f ? -1.0f : 1.0f);
	float slideSine = slide * (slipAngle < 0.0f ? -1.0f : 1.0f);
	slideSine = (slideSine < -1.0f ? -1.0f : (slideSine > 1.0f ? 1.0f : slideSine));
	const float slideAngle = asinf(slideSine);
	const float normalisedSlideRatio = CalculateNormalisedSlip(slideRatio, 0.0f);
	const float normalisedSlideAngle = CalculateNormalisedSlip(0.0f, slideAngle);
	const float slideRatioBlend = normalisedSlideRatio * normalisedSlideRatio - normalisedSlideRatio * 3.0f + 3.0f;
	const float slideAngleBlend = normalisedSlideAngle * normalisedSlideAngle - normalisedSlideAngle * 3.0f + 3.0f;

	// how far the peak reaches in the slip's direction
	const float slipDirection = atan2f(sinAngle, slipAlong);
	const float peakShare = 1.0f - m_peakSlipRatio;
	const float peakDirection = atan2f(fabsf(cosf(m_peakSlipAngle) * sinAngle * m_peakSlipRatio),
		fabsf(sinf(m_peakSlipAngle) * slipAlong) * peakShare);
	float peakRatio = 1.0f;
	if (peakShare != 0.0f)
	{
		peakRatio = m_peakSlipRatio / peakShare;
	}
	const float reach = fabsf(cosf(slipDirection)) * m_tanPeakSlipAngle * cosf(peakDirection) +
		fabsf(sinf(slipDirection)) * peakRatio * sinf(peakDirection);

	// the scales of the forces at the sliding slips
	float ratioScale = 1.0f;
	float angleScale = 1.0f;
	if (normalised < 1.0f)
	{
		const float blend = 3.0f - (normalised + normalised);
		if (normalisedSlideRatio < 1.0f)
		{
			const float tanPeak = m_tanPeakSlipAngle;
			const float below = 1.0f - slip;
			const float denominator = tanPeak * tanPeak * slideRatioBlend * (below * below) * (forwardSpeed * forwardSpeed);
			const float tread = sqrtf(tanAngleSquared + 1.0f) * wheelSpeed;
			const float sliding = tread - sqrtf(slip * slip + tanAngleSquared) * forwardSpeed * (slip < 0.0f ? -1.0f : 1.0f);
			ratioScale = reach * reach * normalisedSlideRatio * blend * (sliding * sliding);
			if (denominator != 0.0f)
			{
				ratioScale = ratioScale / denominator;
			}
		}
		else
		{
			ratioScale = normalised * normalised * blend;
		}
		if (normalisedSlideAngle < 1.0f)
		{
			const float speedShare = forwardSpeed * (1.0f - slip) * m_peakSlipRatio;
			const float denominator = speedShare * speedShare * slideAngleBlend;
			const float spread = (wheelSpeed * wheelSpeed * (tanAngleSquared + 1.0f)) -
				(slip * slip + tanAngleSquared) * (forwardSpeed * forwardSpeed);
			angleScale = peakShare * peakShare * (reach * reach) * spread * (blend * normalisedSlideAngle);
			if (denominator != 0.0f)
			{
				angleScale = angleScale / denominator;
			}
		}
		else
		{
			angleScale = blend * (normalised * normalised);
		}
	}
	else
	{
		if (normalisedSlideRatio < 1.0f)
		{
			const float blended = normalisedSlideRatio * slideRatioBlend;
			if (blended != 0.0f)
			{
				ratioScale = 1.0f / blended;
			}
		}
		if (normalisedSlideAngle < 1.0f)
		{
			const float blended = normalisedSlideAngle * slideAngleBlend;
			if (blended != 0.0f)
			{
				angleScale = 1.0f / blended;
			}
		}
	}

	// the scaled forces at the sliding slips share out by the angle of their combination
	curve->Update(slideRatio, slideAngle, params.m_camber, params.m_load);
	const float shareAngle = atan2f(fabsf(-curve->m_forwardForce * (ratioScale * tanAngle)),
		fabsf(-curve->m_sideForce * (angleScale * slip)));
	const float ratioShare = fabsf(cosf(shareAngle)) * ratioScale;
	const float angleShare = fabsf(sinf(shareAngle)) * angleScale;

	// the faded forces at the slips, plus the shared forces at the sliding slips
	curve->Update(slip, effectiveAngle, params.m_camber, params.m_load);
	const float fadedForward = fabsf(curve->m_forwardForce * ratioFade) * (params.m_slipRatio < 0.0f ? -1.0f : 1.0f);
	const float fadedSide = fabsf(curve->m_sideForce * angleFade) * (params.m_slipAngle < 0.0f ? -1.0f : 1.0f);
	curve->Update(slideRatio, slideAngle, params.m_camber, params.m_load);
	const float slidingForward = fabsf(curve->m_forwardForce * ratioShare) * (params.m_slipRatio < 0.0f ? -1.0f : 1.0f);
	const float slidingSide = fabsf(curve->m_sideForce * angleShare) * (params.m_slipAngle < 0.0f ? -1.0f : 1.0f);
	m_forwardForce = slidingForward + fadedForward;
	m_sideForce = slidingSide + fadedSide;
}
