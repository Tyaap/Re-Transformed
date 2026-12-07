#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Race_GameTypeRace.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/Frontend/cASNProfile.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/Frontend/cProgressUnlockHelpers.h"
#include "Libraries/Race/Source/RacingGame/eFrontEndMode.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class RacePosition
{
public:
	int m_racerIndex;
	float m_sortValue;      // here: distance along the track
};

namespace
{
	const int kAllRacers = -1;                          // Succeeded argument
}

Race_GameTypeRace::Race_GameTypeRace()
{
	m_addFinishers = 1;
}

void Race_GameTypeRace::UpdateCurrentPositions(RacePosition* positions)
{
	if (positions == 0)
	{
		return;
	}

	const int numRacers = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < numRacers; i++)
	{
		// the racer is not tested for null here.
		Racer* const racer = RaceHandler::GetCar(i);
		float distance = racer->m_pRacerStats->GetCurrentTrackDistance(1);
		if (racer->m_statusController.m_activeStatusMask & ::status_Ghost)
		{
			distance = 1.0f;
		}
		positions[i].m_racerIndex = i;
		positions[i].m_sortValue = distance;
	}

	Race_GameTypeBase::UpdateCurrentPositions(positions);

	// flag the racer that is now last
	Racer* const lastRacer = RaceHandler::GetCar(positions[numRacers - 1].m_racerIndex);
	if (lastRacer != 0)
	{
		lastRacer->m_pRacerStats->m_isLast = 1;
	}
}

unsigned int Race_GameTypeRace::Succeeded(int racerIndex)
{
	unsigned int succeeded = 0;

	unsigned int goalArgument = 0;
	if (g_ASNProfile != 0)
	{
		goalArgument = g_ASNProfile->m_difficulty;
	}

	// one racer, or all of them for -1
	for (int i = (racerIndex != kAllRacers) ? racerIndex : 0;
		i < ((racerIndex != kAllRacers) ? racerIndex + 1 : RaceHandler::m_iNumActiveRacers);
		i++)
	{
		// the racer is not tested for null here.
		const int control = RaceHandler::GetCar(i)->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI)
		{
			if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_WorldTour)
			{
				succeeded |= RaceHandler::GetFinalPositionForRacer(i) <
					cProgressUnlockHelpers::GetWorldTourPrimaryGoalValue(goalArgument);
			}
			else
			{
				succeeded |= RaceHandler::GetFinalPositionForRacer(i) < 1;
			}
		}
	}
	return succeeded;
}

// Every racer still in the race (not out, finished or a spectator) has an empty step.
void Race_GameTypeRace::ModeUpdate(float)
{
	const int numRacers = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < numRacers; ++i)
	{
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace)
		{
			Racer* const racer = RaceHandler::m_ppCar[i];
			if (racer != 0)
			{
				const int control = racer->m_control;
				if (control != EControlType_AI && control != EControlType_RemoteAI &&
					control != EControlType_Remote)
				{
					racer->UpdatePlaneWrongWay();
				}
			}
		}
	}
}

int Race_GameTypeRace::GetJumboMapMode()
{
	return 1;
}

// 0x0071DE30 (folded on PC with the other empty Race_GameTypeBase-derived destructors: the class has nothing
// of its own to free)
Race_GameTypeRace::~Race_GameTypeRace()
{
}
