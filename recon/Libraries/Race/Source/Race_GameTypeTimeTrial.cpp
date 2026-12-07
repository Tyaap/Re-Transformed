#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Race_GameTypeTimeTrial.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/RacingGame/RacePosition.h"
#include "Libraries/Race/Source/RacingGame/eRaceModeEvent.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

void Race_GameTypeTimeTrial::UpdateCurrentPositions(RacePosition* positions)
{
	const int numRacers = RaceHandler::m_iNumActiveRacers;
	if (positions == 0)
	{
		return;
	}
	for (int i = 0; i < numRacers; ++i)
	{
		const float key = RaceHandler::GetCar(i)->m_pRacerStats->m_bestLapTime;
		positions[i].m_racer = i;
		positions[i].m_key = key;
	}
	Race_GameTypeBase::UpdateCurrentPositions(positions);
}

void Race_GameTypeTimeTrial::UpdateGameOverCheck()
{
	const Racer* racer = 0;
	if (RaceHandler::m_ppCar != 0 && RaceHandler::m_iNumCarsInRace > 0)
	{
		racer = RaceHandler::m_ppCar[0];
	}
	if (racer->m_pRacerStats->m_currentLap >= RaceHandler::m_iNumLaps)
	{
		SendNetMessage_RaceModeEvent(0, ::eRaceModeEvent_GameWon, 0, 0);
	}
}