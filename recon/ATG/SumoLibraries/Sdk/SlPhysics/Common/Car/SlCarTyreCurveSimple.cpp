// The simple curve: the tyre setup's slip ratio and slip angle curves (of the slips' sizes, signed
// like them) times the load, and the same at the peak slips; no aligning torque.
#include "CarTyreFriction.h"
#include "SlPhysics/Common/Car/SlCarSetup.h"

#include <math.h>

CarTyreCurveSimple::~CarTyreCurveSimple()
{
}

void CarTyreCurveSimple::OnCreate(CarTyreSetup& setup)
{
	m_pSetup = &setup;
}

void CarTyreCurveSimple::Update(float slipRatio, float slipAngle, float camber, float load)
{
	float sign = slipRatio < 0.0f ? -1.0f : 1.0f;
	CarTyreSetup* const setup = m_pSetup;
	m_forwardForce = setup->m_slipRatioCurve.GetValue(fabsf(slipRatio)) * sign * load;
	sign = slipAngle < 0.0f ? -1.0f : 1.0f;
	m_sideForce = setup->m_slipAngleCurve.GetValue(fabsf(slipAngle)) * sign * load;
	sign = slipRatio < 0.0f ? -1.0f : 1.0f;
	m_peakForwardForce = setup->m_slipRatioCurve.GetValue(fabsf(m_peakSlipRatio)) * sign * load;
	sign = slipAngle < 0.0f ? -1.0f : 1.0f;
	m_peakSideForce = setup->m_slipAngleCurve.GetValue(fabsf(m_peakSlipAngle)) * sign * load;
	m_aligningTorque = 0.0f;
}
