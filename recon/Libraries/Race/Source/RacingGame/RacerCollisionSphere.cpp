#include "RaceHandler.h"
#include "Race_GameTypeBase.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerCollisionSphere.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include <string.h>
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

void RacerCollisionSphere::UpdateService(float deltaTime)
{
	if (m_pRacer == 0 || m_bEnabled == 0)
	{
		return;
	}

	Race_GameTypeBase* const gameType = RaceHandler::m_pGameType;
	Race_GameTypeBase* const secondaryType = RaceHandler::m_pGameSecondaryType;

	if (gameType == 0 || gameType->GetInterestedInVehicularCollision() == 0)
	{
		if (secondaryType == 0 || secondaryType->GetInterestedInVehicularCollision() == 0)
		{
			return;
		}
	}

	if (Network_IsNetworkGame() && !Network_AmIHost())
	{
		return;
	}

	const SlSimdMath::SlVector4 position = m_pRacer->GetPhysPosition();

	const unsigned int numRacers = RaceHandler::m_iNumActiveRacers;
	for (unsigned int i = 0; i < numRacers; ++i)
	{
		if (i == static_cast<unsigned int>(m_pRacer->m_index) || RaceHandler::m_ppCar == 0 ||
			static_cast<int>(i) < 0 || static_cast<int>(i) >= RaceHandler::m_iNumCarsInRace)
		{
			continue;
		}
		Racer* const other = RaceHandler::m_ppCar[i];
		if (other == 0)
		{
			continue;
		}

		const float distance = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(other->GetPhysPosition()) - SlSimdMath::SlVec(position))).X();

		if ((m_pRacer->m_statusController.m_activeStatusMask & ::status_Immune) == 0 && (other->m_statusController.m_activeStatusMask & ::status_Immune) == 0)
		{
			if (distance <= m_fRadius && m_bTouching[i] == 0)
			{
				m_bTouching[i] = 1;
				if (secondaryType == 0)
				{
					gameType->ProcessVehicleTovehicleCollision(m_pRacer, other);
				}
				else
				{
					secondaryType->ProcessVehicleTovehicleCollision(m_pRacer, 0);
				}
			}
			else if (m_fRadius < distance && m_bTouching[i] != 0)
			{
				m_bTouching[i] = 0;
			}
		}
		else
		{
			m_bTouching[i] = 0;
			if (distance <= m_fRadius)
			{
				m_pRacer->SetKeepMinimalImmunity();
				other->SetKeepMinimalImmunity();
			}
		}
	}
}

void RacerCollisionSphere::SetServiceObject(void* serviceObject)
{
	m_pRacer = static_cast<Racer*>(serviceObject);
}

void RacerCollisionSphere::Enable(float radius)
{
	if (m_bEnabled == 0)
	{
		m_fRadius = radius;
		m_bEnabled = 1;
		for (int i = 0; i < 10; ++i)
		{
			m_bTouching[i] = 0;
		}
	}
}

void RacerCollisionSphere::Disable()
{
	if (m_bEnabled != 0)
	{
		m_bEnabled = 0;
	}
}

// The constructor: no service node or racer, not enabled, a radius of 3, nobody touching.

RacerCollisionSphere::RacerCollisionSphere()
{
	m_pRacer = 0;
	m_bEnabled = 0;
	m_pServiceNode = static_cast<SeNodeBase*>(0);
	m_fRadius = 3.0f;
	memset(m_bTouching, 0, sizeof(m_bTouching));
	m_unknown1C = 0;
}

void RacerCollisionSphere::InitialiseService()
{
}

RacerCollisionSphere::~RacerCollisionSphere()
{
}
