#include "BehaviourDisabled.h"
#include "Racer.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "VehicleAudioTweaks.h"

namespace
{
	const float kMovingForwardsDot = 0.1f;
}

BehaviourDisabled::BehaviourDisabled()
{
	BehaviourBase::Reset();
}

void BehaviourDisabled::OnEnter()
{
	BehaviourBase::OnEnter();
}

void BehaviourDisabled::UpdateControls()
{
	if (m_pRacer == 0)
	{
		return;
	}

	m_pRacer->HandleInputAccel(0.0f);
	m_pRacer->HandleInputSteer(0.0f, 0);
	m_pRacer->HandleInputPitch(0.0f);
	m_pRacer->HandleInputDrift(0.0f);
	m_pRacer->HandleInputReverse(0.0f);
	m_pRacer->HandleInputHandBrake(0.0f);
	m_pRacer->HandleInputClutch(0.0f);
	m_pRacer->HandleInputGear(0);
	m_pRacer->HandleInputFlightStick(0.0f, 0.0f);
	m_pRacer->HandleInputBrake(0.0f);

	const SlSimdMath::SlVector4* const heading = m_pRacer->GetPhysHeading();
	const SlSimdMath::SlVector4 velocity = m_pRacer->GetLinVelocity();
	const float forwardSpeed = SlSimdMath::Dot3(SlSimdMath::SlVec(*heading), SlSimdMath::SlVec(velocity)).X();

	if (forwardSpeed > kMovingForwardsDot)
	{
		m_pRacer->HandleInputBrake(1.0f);
	}
	else
	{
		m_pRacer->SetLinVelocity(g_SlVector4_Zero);
	}
}

void BehaviourDisabled::OnUpdate()
{
	BehaviourBase::OnUpdate();
}

BehaviourDisabled::~BehaviourDisabled()
{
	BehaviourBase::Reset();
}
