#pragma once

// GameModeInformation.cpp: small queries about the current game (free functions)
int GetGameMode();                    // 0x007641C0  (its values: eGameMode)
int GetEventType();                   // 0x00764220  (its values: eEventType)
int IsFinalRoundComplete();           // 0x007643B0
unsigned int IsWorldTourPassed();     // 0x007643C0

// Hand-written. The game mode GetGameMode maps the front end's mode to (cFrontEndManager +0xE4: 1 -> 3, 2 -> 0, 3 -> 5,
// 4 -> 4, 5 -> 1, 6 -> 2, else 6). Evidence: RacerView shows the GP points in mode 5, cPartyPlayChooseNetType selects front
// end mode 6 (-> 2), cCareerMenu's world tour / grand prix / time attack / single race entries. Guessed names.
enum eGameMode
{
	eGameMode_WorldTour = 0,
	eGameMode_Online = 1,
	eGameMode_PartyPlay = 2,
	eGameMode_SingleRace = 3,
	eGameMode_TimeAttack = 4,
	eGameMode_GrandPrix = 5,
	eGameMode_None = 6
};

// Hand-written. The event type bits GetEventType (GameModeInformation.cpp) maps the current event's name hash to, named
// after the event names (several names share a bit: BattleArena/BattleRace, monkeyball/BillyHatcher, HotLapWT/TimeTrial/
// HotLap). 0 = none of these. Guessed type and enumerator names.
enum eEventType
{
	eEventType_None = 0,
	eEventType_SingleRace = 0x1,
	eEventType_Battle = 0x2,
	eEventType_Knockout = 0x4,
	eEventType_RingRace = 0x8,
	eEventType_CaptureTheChao = 0x10,
	eEventType_CrazyConga = 0x20,
	eEventType_Versus = 0x40,
	eEventType_Overtake = 0x80,
	eEventType_Swag = 0x100,
	eEventType_DriftChallenge = 0x200,
	eEventType_BoostChallenge = 0x400,
	eEventType_Pursuit = 0x800,
	eEventType_SkiesOfArcadia = 0x1000,
	eEventType_JetSetTag = 0x2000,
	eEventType_BillyHatcher = 0x4000,
	eEventType_Shinobi = 0x8000,
	eEventType_WiiUPursuit = 0x10000,
	eEventType_HotLap = 0x20000,
	eEventType_GoldenAxe = 0x40000,
	eEventType_BoostRace = 0x80000
};
