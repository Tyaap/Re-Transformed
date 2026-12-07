// The Grand Prix race behaves as a normal race: ModeUpdate calls Race_GameTypeRace's body
// and the constructor only sets this class's vtable after the track base class.
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "Libraries/Race/Source/Race_GameType_GrandPrixRace.h"
#include "Race_GameTypeRace.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class RacePosition;

// 0x007A9BA0: forwards to Race_GameTypeRace::UpdateCurrentPositions (0x00763FE0)
void Race_GameTypeGrandPrixRace::UpdateCurrentPositions(RacePosition* positions)
{
	this->::Race_GameTypeRace::UpdateCurrentPositions(positions);
}

// 0x007A9BB0: forwards to Race_GameTypeBase::EnableGameNodes (0x0071FAC0)
int Race_GameTypeGrandPrixRace::EnableGameNodes(unsigned int value)
{
	return this->::Race_GameTypeBase::EnableGameNodes(value);
}

void Race_GameTypeGrandPrixRace::Reset()
{
}

// 0x0077AE30 folded on PC with Race_GameTypeAllStarsMechanic::LoadedInit
void Race_GameTypeGrandPrixRace::LoadedInit()
{
	this->::Race_GameTypeBase::LoadedInit();
}

// 0x0078FAD0 folded on PC with Race_GameTypeCheckpointChallenge::Init
void Race_GameTypeGrandPrixRace::Init()
{
	Reset();
}

// 0x007A9BC0 folded on PC with Race_GameTypeDeRez::OnNetMessage_RaceModeEvent
void Race_GameTypeGrandPrixRace::OnNetMessage_RaceModeEvent(int racer, int event, int value, int extra)
{
	this->::Race_GameTypeBase::OnNetMessage_RaceModeEvent(racer, event, value, extra);
}

void Race_GameTypeGrandPrixRace::ModeUpdate(float deltaTime)
{
	Race_GameTypeRace::ModeUpdate(deltaTime);
}

Race_GameTypeGrandPrixRace::Race_GameTypeGrandPrixRace()
{
}
