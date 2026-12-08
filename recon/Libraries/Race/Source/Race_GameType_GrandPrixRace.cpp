// The Grand Prix race behaves as a normal race.
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "Race_GameType_GrandPrixRace.h"
#include "Race_GameTypeRace.h"
#include "VehicleAudioTweaks.h"

class RacePosition;

void Race_GameTypeGrandPrixRace::UpdateCurrentPositions(RacePosition* positions)
{
	Race_GameTypeRace::UpdateCurrentPositions(positions);
}

int Race_GameTypeGrandPrixRace::EnableGameNodes(unsigned int value)
{
	return Race_GameTypeBase::EnableGameNodes(value);
}

void Race_GameTypeGrandPrixRace::Reset()
{
}

// 0x0077AE30
void Race_GameTypeGrandPrixRace::LoadedInit()
{
	Race_GameTypeBase::LoadedInit();
}

// 0x0078FAD0
void Race_GameTypeGrandPrixRace::Init()
{
	Reset();
}

// 0x007A9BC0
void Race_GameTypeGrandPrixRace::OnNetMessage_RaceModeEvent(int racer, int event, int value, int extra)
{
	Race_GameTypeBase::OnNetMessage_RaceModeEvent(racer, event, value, extra);
}

void Race_GameTypeGrandPrixRace::ModeUpdate(float deltaTime)
{
	Race_GameTypeRace::ModeUpdate(deltaTime);
}

Race_GameTypeGrandPrixRace::Race_GameTypeGrandPrixRace()
{
}
