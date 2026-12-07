#pragma once
// Hand-written. The race mode events every game type shares (Race_GameTypeBase::SendNetMessage_RaceModeEvent /
// OnNetMessage_RaceModeEvent; the event parameters stay int, as in the Wii U symbols). The modes give the other
// bits their own meanings (file-local enums; Mode1 .. Mode7 name the bits only, for the code that handles them all). Known: the values (Race_GameTypeBase::OnNetMessage_RaceModeEvent,
// NetMessage_RaceModeEvent: bits 1 .. 0x400 travel as an index, 0x400 is told apart). Guessed: the names.
enum eRaceModeEvent
{
	eRaceModeEvent_GameWon = 0x1,
	eRaceModeEvent_Mode1 = 0x2,
	eRaceModeEvent_Mode2 = 0x4,
	eRaceModeEvent_Mode3 = 0x8,
	eRaceModeEvent_Mode4 = 0x10,
	eRaceModeEvent_Mode5 = 0x20,
	eRaceModeEvent_Mode6 = 0x40,
	eRaceModeEvent_Mode7 = 0x80,
	eRaceModeEvent_Eliminated = 0x100,
	eRaceModeEvent_GhostTouch = 0x200,
	eRaceModeEvent_Finish = 0x400,
	eRaceModeEvent_Finished = 0x800
};
