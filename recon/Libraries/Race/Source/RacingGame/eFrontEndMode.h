#pragma once
// Types.h: include (the field cFrontEndManager::m_mode stays int)
// Hand-written. The front end's mode (cFrontEndManager +0xE4), the game's mode as the menus chose it; GetGameMode maps it to
// eGameMode (1 -> SingleRace, 2 -> WorldTour, 3 -> GrandPrix, 4 -> TimeAttack, 5 -> Online, 6 -> PartyPlay). Guessed names.
enum eFrontEndMode
{
	eFrontEndMode_None = 0,
	eFrontEndMode_SingleRace = 1,
	eFrontEndMode_WorldTour = 2,
	eFrontEndMode_GrandPrix = 3,
	eFrontEndMode_TimeAttack = 4,
	eFrontEndMode_Online = 5,
	eFrontEndMode_PartyPlay = 6,
	// Seen only in RaceAppFrontEnd's battle game type check. Guessed: the names (unknown modes).
	eFrontEndMode_Unknown7 = 7,
	eFrontEndMode_Unknown8 = 8,
	eFrontEndMode_Unknown9 = 9
};
