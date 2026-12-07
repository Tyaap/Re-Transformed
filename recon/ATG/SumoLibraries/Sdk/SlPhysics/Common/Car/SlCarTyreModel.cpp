#include "CarTyreFriction.h"
#include "CarTyreModel.h"
#include "SlPhysics/Common/Car/SlCarSetup.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"

CarTyreModel::~CarTyreModel()
{
	SlPhysicsAllocator::Destruct(m_pFriction);
	SlPhysicsAllocator::Destruct(m_pCurve);
}

void CarTyreModel::OnCreate(CarTyreSetup& setup)
{
	SlPhysicsAllocator::Destruct(m_pFriction);
	SlPhysicsAllocator::Destruct(m_pCurve);
	switch (setup.m_mUTyreFrictionType)
	{
	case CarTyreSetup::kTyreFriction_Arcade:
		m_pFriction = SlPhysicsAllocator::Construct<CarTyreFrictionArcade>();
		break;
	case CarTyreSetup::kTyreFriction_SemiEmperical:
		m_pFriction = SlPhysicsAllocator::Construct<CarTyreFrictionSemiEmperical>();
		break;
	default:
		m_pFriction = SlPhysicsAllocator::Construct<CarTyreFrictionBrush>();
		break;
	}
	m_pCurve = SlPhysicsAllocator::Construct<CarTyreCurveSimple>();
	m_pFriction->OnCreate(setup);
	m_pCurve->OnCreate(setup);
}

// the curve's peaks for the slip and the load, then the friction model's forces (none unloaded)
void CarTyreModel::Calculate()
{
	if (m_input.m_load <= 0.0f)
	{
		m_forwardForce = 0.0f;
		m_sideForce = 0.0f;
		m_aligningTorque = 0.0f;
		m_peakForwardForce = 0.0f;
		m_peakSideForce = 0.0f;
		return;
	}
	m_pCurve->Update(m_input.m_slipRatio, m_input.m_slipAngle, m_input.m_camber, m_input.m_load);
	CarTyreCurveBase* const curve = m_pCurve;
	m_peakForwardForce = curve->m_peakForwardForce;
	m_input.m_pCurve = curve;
	m_peakSideForce = curve->m_peakSideForce;
	m_pFriction->Calculate(m_input);
	const CarTyreFrictionBase* const friction = m_pFriction;
	m_forwardForce = friction->m_forwardForce;
	m_sideForce = friction->m_sideForce;
	m_aligningTorque = friction->m_aligningTorque;
}
