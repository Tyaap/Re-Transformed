// Virtual functions of this class that are empty (ServiceBase has no virtual functions of its own).
// Identifiers that are not from the matched symbols are
// descriptive guesses: m_maxCharge, m_charge, m_rechargeDelay, m_pServiceObject, kInitialCharge,
// GameDatabase::m_pRacerParams (a stand-in declaration for the
// matched symbol GameDatabase::m_pRacerParams) and the parameter names. The field meanings come only
// from UpdateService: the first counts down, and once it is below zero the second grows at a rate taken from
// the racer params until it reaches the third.
#include "SlMemory/Common/SlMemory.h"
#include "GameDatabase.h"
#include "RacerAirShield.h"
#include "RacerParams.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class Message;

namespace
{
	// Value the constructor stores in both m_maxCharge and m_charge.
	const float kInitialCharge = 100.0f;
}

void RacerAirShield::UpdateService(float dt)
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
