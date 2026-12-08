#pragma once
// What RaceHandler::m_pRaceHandler points at, 4 bytes made by RaceHandler::OnCreate (RaceHandlerObject_Construct): the
// race state machine. Its current state is the countdown while the race state is 8 and the results while it is the
// results state. Guessed: the struct and member names.
#include "RaceHandler.h"
#include "Libraries/Race/Source/StateMachine.h"

struct RaceHandlerObject
{
	RaceHandlerObject();  // 0x006A8AB0

	StateMachine* m_stateMachine; // +0x0
};
