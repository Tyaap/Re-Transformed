#pragma once
// Hand-written. Where the race is (RaceHandler::m_eRaceSituation): 0 until the race is set up
// (RaceHandler::Reset), 1 while the pre-game sequence plays (GameState_ShowPreGameSequence), 2 on the grid
// (GameState_ShowGrid::OnEnter), 3 during the countdown (GameState_ShowCountdown), 4 once the race runs
// (RaceHandler::StartRace) and 5 after it (RaceHandler::StopRace). The enumerator names follow those setters;
// the original names are not in either binary.
enum eRaceSituation
{
	eRaceSituation_None = 0,
	eRaceSituation_PreGame = 1,
	eRaceSituation_Grid = 2,
	eRaceSituation_Countdown = 3,
	eRaceSituation_Racing = 4,
	eRaceSituation_Finished = 5,
};
