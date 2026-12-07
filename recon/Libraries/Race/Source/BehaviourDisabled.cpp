#include "BehaviourDisabled.h"
#include "Libraries/Race/Source/Racer.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// 0x00AA26E0

namespace
{
	const float kMovingForwardsDot = 0.1f;
}

BehaviourDisabled::BehaviourDisabled()
{
	BehaviourBase::Reset();
}

// 0x00830FB0: forwards to BehaviourBase::OnEnter (0x0088D6D0)
void BehaviourDisabled::OnEnter()
{
	this->::BehaviourBase::OnEnter();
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

// 0x0083A100 folded on PC with BehaviourAIBoatBase::OnUpdate
void BehaviourDisabled::OnUpdate()
{
	this->::BehaviourBase::OnUpdate();
}

BehaviourDisabled::~BehaviourDisabled()
{
	BehaviourBase::Reset();
}
