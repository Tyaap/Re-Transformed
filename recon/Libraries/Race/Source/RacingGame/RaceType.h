#pragma once
// Hand-written. The kind of event being played (RaceHandler::m_eRaceType, set by RaceHandler::PreLoadCreateGameWorld
// from the game mode): 1 for the races with a field and positions (race, grand prix, battle race), 2 for free
// roam, 3 for the challenge modes (hot lap, time trial, boost/drift challenges, knockout, versus, pursuit,
// overtake, ring race, ...) and 4 for the arena modes (battle arena, capture the chao, conga, jet set tag, item
// collect, target smash, ...: no positions, markers, tutorials or hand of god respots). 0 before a game type is
// created. The enumerator names follow those modes; the original names are not in either binary.
enum eRaceType
{
	eRaceType_None = 0,
	eRaceType_Race = 1,
	eRaceType_Free = 2,
	eRaceType_Challenge = 3,
	eRaceType_Arena = 4,
};
