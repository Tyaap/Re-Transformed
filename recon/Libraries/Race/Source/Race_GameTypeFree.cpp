// Race_GameTypeFree: the free mode (no laps; the places are the distances along the track).
// The Race_GameTypeBase defaults among RaceHandler's code are inline in Race_GameTypeBase.h.
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Race_GameTypeFree.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/RacingGame/RacePosition.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// the places are the racers' distances along the track
void Race_GameTypeFree::UpdateCurrentPositions(RacePosition* positions)
{
	if (positions != 0)
	{
		const int count = RaceHandler::m_iNumActiveRacers;
		for (int i = 0; i < count; ++i)
		{
			positions[i].m_key = RaceHandler::GetCar(i)->m_pRacerStats->GetCurrentTrackDistance(1);
			positions[i].m_racer = i;
		}
		Race_GameTypeBase::UpdateCurrentPositions(positions);
	}
}

int Race_GameTypeFree::GetJumboMapMode()
{
	return 1;
}

// 0x00764160 folded into Race_GameTypeRace::ModeUpdate on PC (identical code)
void Race_GameTypeFree::ModeUpdate(float)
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
