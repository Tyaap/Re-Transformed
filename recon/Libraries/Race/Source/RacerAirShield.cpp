// Virtual functions of this class that are empty. The fields are used only by UpdateService: the first counts down, and
// once it is below zero the second grows at a rate taken from the racer params until it reaches the third.
#include "SlMemory/Common/SlMemory.h"
#include "GameDatabase.h"
#include "RacerAirShield.h"
#include "RacerParams.h"
#include "VehicleAudioTweaks.h"
#include "SeCore/Common/SeTickRate.h"

class Message;

namespace
{
	// Value the constructor stores in both m_maxCharge and m_charge.
	const float kInitialCharge = 100.0f;
}

// Not in the original: a physics step (Racer_StepServices)
void RacerAirShield::StepService(float dt)
{
	if (!SeTickRate::StepServiceOn(SeTickRate::kStepService_AirShield))
	{
		return;
	}
	m_stepped = 1;
	if (m_pServiceObject != 0)
	{
		++SeTickRate::g_statServiceSteps[SeTickRate::kStepService_AirShield];
	}
	AdvanceService(dt);
}

void RacerAirShield::UpdateService(float dt)
{
	if (m_stepped != 0)
	{
		m_stepped = 0;
		return;
	}
	if (m_pServiceObject != 0)
	{
		++SeTickRate::g_statServiceTicks[SeTickRate::kStepService_AirShield];
	}
	AdvanceService(dt);
}

// the original's UpdateService
void RacerAirShield::AdvanceService(float dt)
{
	m_rechargeDelay -= dt;

	if (m_rechargeDelay < 0.0f)
	{
		const float rechargeRate = GameDatabase::m_pRacerParams->m_airShield.m_regenPointsPerSec;

		m_charge += dt * rechargeRate;
		if (m_charge > m_maxCharge)
		{
			m_charge = m_maxCharge;
		}
	}
}

void RacerAirShield::SetServiceObject(void* serviceObject)
{
	m_pServiceObject = serviceObject;
}

RacerAirShield::RacerAirShield()
{
	m_stepped = 0;
	m_maxCharge = kInitialCharge;
	m_charge = kInitialCharge;
	m_rechargeDelay = 0.0f;
}

RacerAirShield::~RacerAirShield()
{
}

void RacerAirShield::OnMsg(Message*)
{
}

void RacerAirShield::InitialiseService()
{
}

void RacerAirShield::PreUpdateService(float)
{
}

void RacerAirShield::PostUpdateService(float)
{
}

void RacerAirShield::UpdateServicePreIntegrate(float)
{
}

void RacerAirShield::UpdateServicePostIntegrate(float)
{
}

void RacerAirShield::SynchronisedUpdateService()
{
}

void RacerAirShield::Render()
{
}

void RacerAirShield::OnGameStop()
{
}
