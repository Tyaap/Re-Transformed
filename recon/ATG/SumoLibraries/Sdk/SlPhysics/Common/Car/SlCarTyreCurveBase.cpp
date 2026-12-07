// UpdateSetup finds the curve's peaks: forty samples at a load of 1000, the slip ratio in steps of
// 0.05 and the slip angle in steps of 4.5 degrees, keeping the slips of the largest forces (0.1
// when none is positive), and their inverses (1 for a zero peak).
#include "CarTyreFriction.h"

CarTyreCurveBase::~CarTyreCurveBase()
{
}

void CarTyreCurveBase::UpdateSetup()
{
	m_peakSlipRatio = 0.1f;
	m_peakSlipAngle = 0.1f;
	float bestForwardForce = 0.0f;
	float bestSideForce = 0.0f;
	float slipAngle = 0.0f;
	float slipRatio = 0.0f;
	for (int i = 40; i != 0; --i)
	{
		Update(slipRatio, slipAngle, 0.0f, 1000.0f);
		if (m_forwardForce > bestForwardForce)
		{
			bestForwardForce = m_forwardForce;
			m_peakSlipRatio = slipRatio;
		}
		if (m_sideForce > bestSideForce)
		{
			bestSideForce = m_sideForce;
			m_peakSlipAngle = slipAngle;
		}
		slipAngle += 0.07853982f;
		slipRatio += 0.05f;
	}
	m_inversePeakSlipRatio = m_peakSlipRatio == 0.0f ? 1.0f : 1.0f / m_peakSlipRatio;
	m_inversePeakSlipAngle = m_peakSlipAngle != 0.0f ? 1.0f / m_peakSlipAngle : 1.0f;
}
