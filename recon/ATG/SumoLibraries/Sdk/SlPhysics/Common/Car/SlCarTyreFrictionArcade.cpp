// The arcade friction: the curve's forces at the input's slips and load, as they are.
#include "CarTyreFriction.h"

CarTyreFrictionArcade::~CarTyreFrictionArcade()
{
}

void CarTyreFrictionArcade::Calculate(const CarTyreModelInputParams& params)
{
	params.m_pCurve->Update(params.m_slipRatio, params.m_slipAngle, params.m_camber, params.m_load);
	m_forwardForce = params.m_pCurve->m_forwardForce;
	m_sideForce = params.m_pCurve->m_sideForce;
}

void CarTyreFrictionArcade::UpdateSetup()
{
}
